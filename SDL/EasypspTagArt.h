// SPDX-License-Identifier: GPL-2.0-or-later
// Card database, HUD atlas and miniature DXT1 artwork from TagForceMod.
struct DuelCard {
	std::string name,text;
	unsigned kind=0,level=0,attribute=0,race=0;
	SurfacePtr picture{nullptr,SDL_DestroySurface};
};
struct TagArt {
	using Bytes=std::vector<uint8_t>;
	using Range=std::pair<unsigned,unsigned>;
	std::map<std::string,Range> tables,hudIndex;
	Bytes prop;
	std::map<unsigned,DuelCard> cards;
	std::map<unsigned,unsigned> index;
	std::map<unsigned,SurfacePtr> hud;
	unsigned nextHud=0;
	bool opened=false;
	static constexpr const char *info="disc0:/PSP_GAME/USRDIR/duelsys/cardinfo_eng.ehp",*cip="disc0:/PSP_GAME/USRDIR/card/cardh_e.cip",*skin="disc0:/PSP_GAME/USRDIR/duel/basic_be.ehp";
	static std::map<std::string,Range> Entries(const Bytes &v){
		std::map<std::string,Range> entries;
		if(v.size()<24)return entries;
		unsigned count=std::min<unsigned>(Word(v.data(),12),(v.size()-16)/8);
		for(unsigned i=0;i<count;++i){
			unsigned name=Word(v.data(),16+8*i),offset=Word(v.data(),20+8*i);
			if(name>=v.size())continue;
			const char *str=reinterpret_cast<const char*>(v.data()+name);
			size_t len=strnlen(str,v.size()-name);
			if(len>128 || name+len+5>v.size())continue;
			unsigned size=Word(v.data(),name+len+1);
			if(uint64_t(offset)+size<=UINT32_MAX)entries.emplace(std::string(str,len),Range{offset,size});
		}
		return entries;
	}
	static std::string Utf16(const Bytes &v){
		std::string out;
		for(size_t i=0;i+1<v.size();i+=2){
			unsigned c=Half(v.data(),i);if(!c)break;if(c==13)continue;
			if(c<128)out+=char(c);
			else if(c<2048){out+=char(192|(c>>6));out+=char(128|(c&63));}
			else{out+=char(224|(c>>12));out+=char(128|(c>>6&63));out+=char(128|(c&63));}
		}
		return out;
	}
	static SurfacePtr Picture(Bytes bytes){
		SurfacePtr image(nullptr,SDL_DestroySurface);if(bytes.size()!=4096)return image;
		bytes.resize(4224);image.reset(SDL_CreateSurface(78,78,SDL_PIXELFORMAT_ARGB8888));if(!image)return image;
		for(int y=0;y<78;++y){
			auto *row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(image->pixels)+image->pitch*y);
			for(int x=0;x<78;++x){
				int ax=y<60?x:80+(x%48),ay=y<60?y:y-60+(x>=48?20:0);
				auto block=bytes.data()+128+8*(ay/4*32+ax/4);
				int a=Half(block,4),b=Half(block,6),idx=block[ay%4]>>(2*(ax%4))&3;
				auto channel=[&](unsigned shift,unsigned mask){
					int c=((a>>shift)&mask)*255/mask,d=((b>>shift)&mask)*255/mask;
					if(idx<2)return idx?d:c;
					if(a<=b)return idx==2?(c+d)/2:0;
					return idx==2?(2*c+d)/3:(c+2*d)/3;
				};
				row[x]=0xff000000|(channel(11,31)<<16)|(channel(5,63)<<8)|channel(0,31);
			}
		}
		return image;
	}
	template<class Reader> void Update(unsigned id,Reader read){
		if(!opened){
			opened=true;tables=Entries(read(info,0,512));hudIndex=Entries(read(skin,0,8192));
			auto p=tables["CARD_Prop.bin"];
			if(p.second && p.second<=0x40000)prop=read(info,p.first,p.second);
			for(size_t i=1;i*8+8<=prop.size();++i)index.emplace(Half(prop.data(),8*i)&8191,unsigned(i));
		}
		if(id && !cards.count(id)){
			if(cards.size()>=32)cards.erase(cards.begin());
			auto &c=cards[id];auto it=index.find(id);
			if(it==index.end()){c.name=StringFromFormat("#%u",id);return;}
			unsigned in=it->second;auto p=prop.data()+8*in;
			c.attribute=p[4]>>4;
			unsigned k=p[4]&15;c.kind=c.attribute==8?4:c.attribute==9?5:k==0?0:k==2?2:k==4?3:1;
			c.level=p[5]&15;c.race=((p[6]&15)<<1)|(p[5]>>7);
			auto table=tables["CARD_Indx_E.bin"];
			if(in*8+8<=table.second){
				auto offsets=read(info,table.first+in*8,8);
				if(offsets.size()==8){
					auto string=[&](const char *name,int pos,unsigned cap){
						auto r=tables[name];unsigned off=Word(offsets.data(),pos);
						return off<r.second?Utf16(read(info,r.first+off,std::min(cap,r.second-off))):std::string{};
					};
					c.name=string("CARD_Name_E.bin",0,160);c.text=string("CARD_Desc_E.bin",4,2048);
				}
			}
			auto v=read(cip,0x30+(in-1)*8,8);unsigned sector=v.size()>=4?Word(v.data()):0;
			if(sector&0x80000000){v=read(cip,sector&0x7fffffff,4);sector=v.size()==4?(Word(v.data())&0x7fffffff):0;}
			if(sector && sector<UINT32_MAX/2048)c.picture=Picture(read(cip,sector*2048,4096));
		}
		const char *names[]={"card_frame_all.gim","card_icon01.gim","lp_pnl_a01.gim","lp_pnl_nmb01_a.gim","phase_icon01.gim","score-top100001.gim","score-top100002.gim","card_spec_bg.gim"};
		if(nextHud<8){
			unsigned n=nextHud++;auto r=hudIndex[names[n]];
			if(r.second && r.second<=1048576){auto b=read(skin,r.first,r.second);
                auto texture=DecodeGim(b.data(),b.size());
                if(n==6 && texture)SDL_FlipSurface(texture.get(),SDL_FLIP_HORIZONTAL);
                hud.emplace(n,std::move(texture));}
		}
	}
    std::map<unsigned,SurfacePtr> frames;
    SDL_Surface *Frame(unsigned kind){
        auto *source=Texture(0);
        if(!source || source->w<108 || source->h<106)return nullptr;
        auto found=frames.find(kind);if(found!=frames.end())return found->second.get();
        static constexpr unsigned tint[]={0,0xd9772e,0x9a6bc9,0x5d86d6,0x2fa88f,0xc0508f};
        if(kind>=std::size(tint))kind=0;
        SurfacePtr frame(SDL_CreateSurface(108,154,SDL_PIXELFORMAT_ARGB8888),SDL_DestroySurface);if(!frame)return nullptr;
        for(int y=0;y<154;++y){
            auto *dst=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(frame->pixels)+y*frame->pitch);
            for(int x=0;x<108;++x){
                int sx=x,sy=y;
                if(y>=112)sy=y-112+64;
                else if(y>=34){
                    if(x>=14 && x<92){dst[x]=0;continue;}
                    sx=77-(y-34);sy=x<14?34+x:48+x-92;
                }
                auto line=reinterpret_cast<const uint32_t*>(static_cast<uint8_t*>(source->pixels)+sy*source->pitch);
                unsigned c=line[sx];
                if(kind){
                    float gray=(.30f*((c>>16)&255)+.59f*((c>>8)&255)+.11f*(c&255))*1.45f/255;
                    auto ch=[&](int bit){return std::min(255u,unsigned(gray*((tint[kind]>>bit)&255)));};
                    c=(c&0xff000000)|(ch(16)<<16)|(ch(8)<<8)|ch(0);
                }
                dst[x]=c;
            }
        }
        auto it=frames.emplace(kind,std::move(frame)).first;return it->second.get();
    }
	SDL_Surface *Texture(unsigned n)const{auto it=hud.find(n);return it==hud.end()?nullptr:it->second.get();}
};
