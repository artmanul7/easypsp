// SPDX-License-Identifier: GPL-2.0-or-later
// PSP GIM texture decoder, based on PPSSPP-Duo's GimImage.
#pragma once
struct GimPlane {
	unsigned format=0, order=0, width=0, height=0, pitch=0, data=0, end=0;
};
static uint32_t PspColor(unsigned format,const uint8_t *p){
		if(format==3) return (uint32_t(p[3])<<24)|(p[0]<<16)|(p[1]<<8)|p[2];
		unsigned v=Half(p);
		if(format==2) return ((v>>12)*17u<<24)|((v&15)*17<<16)|(((v>>4)&15)*17<<8)|(((v>>8)&15)*17);
		unsigned r=(v&31)*255/31;
		if(format==1) return ((v>>15)*255u<<24)|(r<<16)|(((v>>5)&31)*255/31<<8)|(((v>>10)&31)*255/31);
		return 0xff000000|(r<<16)|(((v>>5)&63)*255/63<<8)|(((v>>11)&31)*255/31);
}
static SurfacePtr DecodeGim(const uint8_t *bytes,size_t size) {
	SurfacePtr result(nullptr,SDL_DestroySurface);
	if (size<48 || size>16*1024*1024 || memcmp(bytes,"MIG",3)) return result;
	std::array<GimPlane,2> planes{};
	auto blocks=[&](auto &self,size_t p,size_t end,int depth)->bool {
		while (end-p>=16 && depth<4) {
			unsigned kind=Half(bytes,p),length=Word(bytes,p+4),start=Word(bytes,p+12);
			if (!length && !kind) break; // sector padding after the root block
			if (length<16 || length>end-p || start>length) return false;
			if (kind==2 || kind==3) {
				if (start<16 || !self(self,p+start,p+length,depth+1)) return false;
			} else if ((kind==4 || kind==5) && !planes[kind-4].data) {
				if (length-start<32) return false;
				const uint8_t *h=bytes+p+start;
				unsigned offset=Word(h,28),align=std::max<unsigned>(1,Half(h,14));
				if (offset>length-start) return false;
				GimPlane &v=planes[kind-4];
				v.format=Half(h,4);v.order=Half(h,6);v.width=Half(h,8);v.height=Half(h,10);
				if(v.format>5 || v.order>1 || !v.width || !v.height || v.width>1024 || v.height>1024) return false;
				constexpr unsigned bits[]={16,16,16,32,4,8};
				if(Half(h,12)!=bits[v.format]) return false;
				v.pitch=(((v.width*bits[v.format]+7)/8 + align-1)/align)*align;
				v.data=unsigned(p+start+offset);v.end=unsigned(p+length);
				if (v.pitch > (v.end-v.data)/v.height) return false;
			}
			p+=length;
		}
		return true;
	};
	if (!blocks(blocks,16,size,0) || !planes[0].data) return result;
	const auto &im=planes[0],&pal=planes[1];

	std::array<uint32_t,256> palette{};
	if(im.format>=4) {
		if(!pal.data || pal.format>3) return result;
		unsigned stride=pal.format==3?4:2;
		for(unsigned i=0;i<std::min<unsigned>(pal.width,im.format==4?16:256);++i)
			palette[i]=PspColor(pal.format,bytes+pal.data+stride*i);
	}
	result.reset(SDL_CreateSurface(im.width,im.height,SDL_PIXELFORMAT_ARGB8888));
	if(!result) return result;
	unsigned stride=im.format==3?4:im.format<3?2:1;
	for(unsigned y=0;y<im.height;++y){
		auto *row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(result->pixels)+y*result->pitch);
		for(unsigned x=0;x<im.width;++x){
			unsigned col=im.format==4?x/2:x*stride;
			size_t pos=im.order ? (y/8)*size_t(im.pitch)*8+(col/16)*128+(y%8)*16+col%16 : y*im.pitch+col;
			if(pos+stride>im.end-im.data) {result.reset();return result;}
			const uint8_t *p=bytes+im.data+pos;
			row[x]=im.format==4?palette[(*p>>(4*(x%2)))&15]:im.format==5?palette[*p]:PspColor(im.format,p);
		}
	}
	return result;
}
struct PortraitSprite {
	SurfacePtr image{nullptr,SDL_DestroySurface};
	SDL_Rect bounds{};
    SurfacePtr gray{nullptr,SDL_DestroySurface};
    SDL_Surface *Gray(){
        if(gray || !image)return gray.get();
        gray.reset(SDL_DuplicateSurface(image.get()));if(!gray)return nullptr;
        for(int y=0;y<gray->h;++y){
            auto *row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(gray->pixels)+gray->pitch*y);
            for(int x=0;x<gray->w;++x){
                uint32_t c=row[x],l=(77*((c>>16)&255)+150*((c>>8)&255)+29*(c&255))>>8;
                row[x]=(c&0xff000000)|(l*0x010101);
            }
        }
        SDL_SetSurfaceAlphaMod(gray.get(),150);return gray.get();
    }
	void Assign(SurfacePtr surface,int maxWidth=1024){
		image=std::move(surface);gray.reset();bounds={};
		if(!image)return;
		int left=image->w,top=image->h,right=-1,bottom=-1;
		for(int y=0;y<image->h;++y){
			const auto *row=reinterpret_cast<const uint32_t*>(static_cast<uint8_t*>(image->pixels)+y*image->pitch);
			for(int x=0;x<std::min(maxWidth,image->w);++x)if(row[x]>>24){
				left=std::min(left,x);right=std::max(right,x);top=std::min(top,y);bottom=std::max(bottom,y);
			}
		}
		if(right>=left)bounds={left,top,right-left+1,bottom-top+1};
	}
};
// Persona dungeon geometry, indexed north, east, south, west.
struct DungeonTiles {
    std::array<uint8_t,576> walls{},doors{};
};
static std::vector<DungeonTiles> DecodeDungeon(const std::vector<uint8_t> &v){
    if(v.size()<16)return {};
    unsigned count=Word(v.data());
    if(count<3 || count>64 || 4+4*count>v.size())return {};
    size_t off=(4+4*count+15)&~15u,types=0,typeBytes=0;
    std::vector<DungeonTiles> floors;
    for(unsigned section=0;section<count;++section){
        unsigned len=Word(v.data(),4+4*section);
        if(off>v.size() || len>v.size()-off)return {};
        if(section==1){types=off;typeBytes=len;}
        else if(len==0x4ac && types){
            auto &floor=floors.emplace_back();
            auto tile=[&](int x,int y)->unsigned {
                return x<0 || y<0 || x>=24 || y>=24?0:Half(v.data(),off+0x28+2*(24*y+x));
            };
            auto material=[&](unsigned id)->const uint8_t*{
                size_t at=0x14+12*(id?id-1:0);
                return id && at+8<=typeBytes?v.data()+types+at:nullptr;
            };
            constexpr int dx[]={0,1,0,-1},dy[]={-1,0,1,0},piece[]={4,6,5,7};
            for(int y=0;y<24;++y)for(int x=0;x<24;++x){
                unsigned id=tile(x,y);if(!id)continue;
                int k=24*y+x;auto m=material(id);
                bool room[4]={};int nearby=0;
                for(int dir=0;dir<4;++dir){
                    auto other=tile(x+dx[dir],y+dy[dir]);
                    if(!other)floor.walls[k]|=1<<dir;
                    auto edge=material(other);
                    room[dir]=edge && !Word(edge,4);
                    nearby+=room[dir];
                }
                if(!m)continue;
                unsigned side=m[2]>>4,kind=m[3]&15;
                if(!(m[3]&192) && (kind==4 || kind==5) && side){
                    floor.doors[k]=(side&1)|((side&2)<<2)|((side&4)>>1)|((side&8)>>1);
                }else for(int dir=0;dir<4;++dir){
                    if(m[piece[dir]] && !(nearby>=2 && room[dir]))floor.walls[k]|=1<<dir;
                }
            }
        }
        off+=len;
    }
    return floors;
}
struct RpgTextures {
    int dungeonId=-1;
    std::vector<DungeonTiles> floors;
	std::map<unsigned,PortraitSprite> sprites;
	SurfacePtr labels{nullptr,SDL_DestroySurface},window{nullptr,SDL_DestroySurface};
	std::vector<uint8_t> demonIndex;
	bool loaded=false;
	template<class Reader> void Update(Game game,const PanelData &panel,Reader read){
		auto decode=[&](const std::string &path,unsigned limit){
			auto v=read(path.c_str(),0,limit);return DecodeGim(v.data(),v.size());
		};
		if(!loaded && game==Game::Jeanne){
			labels=decode("disc0:/PSP_GAME/USRDIR/DATA/GUI/MENU04.GIM",131072);
			window=decode("disc0:/PSP_GAME/USRDIR/DATA/GUI/MENU01.GIM",131072);
		}
		constexpr const char *demons="disc0:/PSP_GAME/USRDIR/pack/DVLAN.BIN";
		if(!loaded && game==Game::Persona){
			auto v=read("disc0:/PSP_GAME/USRDIR/pack/ch_menu.bin",0,131072);
			unsigned n=v.size()>=4?Word(v.data()):0;
			constexpr unsigned id[]={1,2,5,4,3,6,7,8,9};
			if(n>=9 && n<=256 && v.size()>=4+n*4){
				size_t pos=(4+n*4+15)&~size_t(15);
				for(unsigned i=0;i<9;++i){
					unsigned length=Word(v.data(),4+i*4);
					if(pos>v.size() || length>v.size()-pos)break;
					sprites[id[i]].Assign(DecodeGim(v.data()+pos,length));pos+=length;
				}
			}
			demonIndex=read(demons,0,4096);
		}
		loaded=true;
		for(const UnitData &u:panel.units){
			unsigned key=u.portrait+(u.enemy && game==Game::Persona?65536:0);
			if(sprites.count(key))continue;
			auto &sprite=sprites[key];
			if(game==Game::Jeanne){
				for(unsigned id:{u.portrait,u.character}){
					auto bust=decode(StringFromFormat("disc0:/PSP_GAME/USRDIR/DATA/FACE/AF%03u_00.GIM",id),32768);
					if(bust){sprite.Assign(std::move(bust),96);break;}
					auto face=decode(StringFromFormat("disc0:/PSP_GAME/USRDIR/DATA/FACE/MFACE%03u.GIM",id),16384);
					if(face){sprite.Assign(std::move(face));break;}
				}
			}else if(u.enemy && game==Game::Persona){
				size_t e=8+16*u.portrait;
				if(e+8>demonIndex.size())continue;
				unsigned start=Word(demonIndex.data(),e),end=Word(demonIndex.data(),e+4);
				if(start>=4096 && end>start && end-start<=1048576){
					auto v=read(demons,start,end-start);sprite.Assign(DecodeGim(v.data(),v.size()));
				}
			}
		}
	}
};
