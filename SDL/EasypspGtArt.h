// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from PPSSPP-Duo's GtVolume, GtArt and Txs3.
// GT.VOL layout documented by Nenkai (GTPSPVolTools).
struct GtAssets {
    using Bytes=std::vector<uint8_t>;
    struct Entry {uint32_t at,stored,size;bool compressed;};
    std::map<std::string,Entry> files;
    std::map<std::string,SurfacePtr> textures;
    bool opened=false;
    static constexpr const char *path="disc0:/PSP_GAME/USRDIR/GT.VOL";
    static constexpr uint8_t box[]={
		0x00, 0x06, 0x86, 0x57, 0x97, 0x69, 0x6C, 0xB5, 0xBD, 0xD6, 0xBE, 0x34, 0xC2, 0x35, 0xCE, 0xFA,
		0x0E, 0x7E, 0x2F, 0xD0, 0x9A, 0x8E, 0xB4, 0x82, 0x25, 0x58, 0x1F, 0x6D, 0x90, 0xF5, 0x8B, 0xA5,
		0xE5, 0x96, 0x56, 0xFF, 0x3B, 0x2B, 0x6B, 0xAE, 0x98, 0x32, 0x2D, 0x60, 0x45, 0xFE, 0x81, 0xA7,
		0xEC, 0x1B, 0xDA, 0xC9, 0xDC, 0x3C, 0x52, 0xF9, 0x7B, 0x04, 0x63, 0xC6, 0xDB, 0xCA, 0x1C, 0x3D,
		0xD1, 0x7A, 0xFD, 0x6F, 0xF1, 0xCD, 0x9C, 0x4D, 0x78, 0x74, 0x0D, 0x40, 0x51, 0x8D, 0x64, 0x5C,
		0xCB, 0x49, 0xF8, 0x39, 0x24, 0x30, 0x3A, 0xE2, 0x22, 0x61, 0xA4, 0x89, 0x09, 0x65, 0xAD, 0x1D,
		0xEF, 0x4E, 0xC8, 0xB8, 0x10, 0xA2, 0xDF, 0x0F, 0xFB, 0x66, 0x54, 0xA6, 0x1E, 0x11, 0x73, 0x62,
		0x13, 0x21, 0x46, 0xB9, 0x33, 0x9D, 0x88, 0xB2, 0xE3, 0x37, 0x0C, 0x4F, 0x84, 0x3E, 0xF0, 0x16,
		0x70, 0x36, 0xDE, 0x8A, 0x1A, 0xEE, 0x28, 0xBC, 0x9F, 0x05, 0x80, 0x67, 0x4A, 0x7C, 0xE0, 0x53,
		0x2E, 0xE7, 0xA3, 0x6A, 0xFC, 0x03, 0x41, 0x6E, 0xD8, 0x14, 0x38, 0xBB, 0xF6, 0xEB, 0x19, 0xAC,
		0x48, 0xD4, 0x27, 0x44, 0xC4, 0x08, 0x95, 0x07, 0x43, 0xD5, 0x18, 0x26, 0xF4, 0x20, 0x75, 0x77,
		0xC0, 0xA1, 0x99, 0x0B, 0xC3, 0x85, 0xE1, 0xBA, 0x4C, 0xB3, 0x9B, 0x47, 0x23, 0xAF, 0x8C, 0x72,
		0x68, 0xA8, 0xCC, 0xC7, 0xAB, 0x5F, 0x5D, 0x93, 0x3F, 0x5E, 0x87, 0x9E, 0xCF, 0xD7, 0xB0, 0x4B,
		0x76, 0xD9, 0x71, 0x31, 0xB6, 0x7D, 0x50, 0x0A, 0x5B, 0xE8, 0x83, 0x2A, 0xB7, 0x7F, 0xDD, 0x59,
		0xC5, 0x79, 0x5A, 0xF7, 0xA9, 0xE9, 0xD2, 0xED, 0xE6, 0xBF, 0xF3, 0xB1, 0x29, 0x01, 0x12, 0xAA,
		0x91, 0x92, 0xF2, 0x15, 0xE4, 0xD3, 0x17, 0x42, 0x02, 0xA0, 0x8F, 0xC1, 0x2C, 0x94, 0x55, 0xEA};
    template<class Reader> void Open(Reader read){
        if(opened)return;
        opened=true;
        Bytes header=read(path,0,64);
        if(header.size()!=64 || Word(header.data())!=0x71d319f3)return;
        for(auto &b:header)b=box[b];
        uint64_t tocOff=(1ull+Word(header.data(),16))*2048;
        uint64_t data=tocOff+uint64_t(Word(header.data(),20))*2048;
        unsigned folders=Word(header.data(),24),size=Word(header.data(),28);
        if(tocOff>INT32_MAX || data>INT32_MAX || folders>65535 || size>8*1024*1024 || (folders+1)*2>size)return;
        Bytes toc=read(path,tocOff,size);
        if(toc.size()!=size)return;
        for(auto &b:toc)b=box[b];
        std::vector<bool> visited(folders+1);
        auto folder=[&](auto &self,unsigned id,const std::string &parent,int depth)->void{
            if(id>folders || depth>32 || visited[id])return;
            visited[id]=true;
            size_t at=Half(toc.data(),id*2)*64u;
            if(at+2>size)return;
            unsigned bits=Half(toc.data(),at),count=(bits>>1)&2047;
            size_t pos=at+(12*count+7)/8;
            auto var=[&]()->uint32_t{
                uint64_t value=0;
                for(int n=0;n<5 && pos<size;++n){
                    unsigned b=toc[pos++];value+=b&127;
                    if(value>INT32_MAX)break;
                    if(!(b&128))return unsigned(value);
                    value=(value+1)<<7;
                }
                pos=size;return 0;
            };
            std::vector<std::pair<unsigned,std::string>> next;
            for(unsigned i=0;i<count && pos<size;++i){
                unsigned flags=toc[pos++],n=var();
                if(n>255 || n>size-pos)return;
                std::string name(reinterpret_cast<const char*>(toc.data()+pos),n);pos+=n;
                auto full=parent.empty()?name:parent+"/"+name;
                if((bits&1) || (flags&1)){
                    if(pos>=size)return;
                    next.emplace_back(((bits&1?flags:flags>>2)<<8)|toc[pos++],bits&1?parent:full);
                }else{
                    uint64_t off=data+64ull*var();unsigned stored=var(),expanded=flags&2?var():stored;
                    if(off+stored<=INT32_MAX && expanded<=16*1024*1024 && stored<=16*1024*1024)
                        files.emplace(std::move(full),Entry{unsigned(off),stored,expanded,bool(flags&2)});
                }
            }
            if((bits&1) && !next.empty() && next.back().first+1<count)next.emplace_back(next.back().first+1,parent);
            for(const auto &[idx,child]:next)self(self,idx,child,depth+1);
        };
        folder(folder,0,"",0);
    }
    template<class Reader> Bytes File(const std::string &name,Reader read) const {
        auto iter=files.find(name);if(iter==files.end())return {};
        const auto &e=iter->second;auto bytes=read(path,e.at,e.stored);
        if(bytes.size()!=e.stored)return {};
        for(unsigned i=0;i<bytes.size();++i)bytes[i]^=box[(i+e.at)&255];
        if(!e.compressed)return bytes;
        if(bytes.size()<8 || Word(bytes.data())!=0xfff7eec5)return {};
        z_stream z{};Bytes out(e.size);
        z.next_in=bytes.data()+8;z.avail_in=bytes.size()-8;z.next_out=out.data();z.avail_out=out.size();
        if(inflateInit2(&z,-15)!=Z_OK)return {};
        auto status=inflate(&z,Z_FINISH);inflateEnd(&z);
        return status==Z_STREAM_END && z.total_out==e.size?std::move(out):Bytes{};
    }
    static uint32_t Dxt(const uint8_t *b,unsigned fmt,unsigned x,unsigned y){
        unsigned c0=Half(b,4),c1=Half(b,6),idx=b[y]>>(2*x)&3;
        auto channel=[&](unsigned shift,unsigned mask){
            unsigned a=((c0>>shift)&mask)*255/mask,d=((c1>>shift)&mask)*255/mask;
            if(idx<2)return idx?d:a;
            if(fmt==8 && c0<=c1)return idx==2?(a+d)/2:0u;
            return idx==2?(2*a+d)/3:(a+2*d)/3;
        };
        unsigned alpha=(fmt==8 && c0<=c1 && idx==3)?0:255;
        if(fmt==9)alpha=(Half(b,8+2*y)>>(4*x)&15)*17;
        if(fmt==10){
            unsigned a=b[14],d=b[15];
            uint64_t bits=Word(b,8)|(uint64_t(Half(b,12))<<32);
            unsigned k=(bits>>(3*(4*y+x)))&7;
            if(k<2)alpha=k?d:a;
            else if(a>d)alpha=((8-k)*a+(k-1)*d)/7;
            else if(k<6)alpha=((6-k)*a+(k-1)*d)/5;
            else alpha=k==6?0:255;
        }
        return (alpha<<24)|(channel(11,31)<<16)|(channel(5,63)<<8)|channel(0,31);
    }
    static std::map<std::string,SurfacePtr> Decode(const Bytes &v){
        std::map<std::string,SurfacePtr> result;
        for(size_t base=0;base+64<=v.size();base+=4){
            if(memcmp(v.data()+base,"3SXT",4))continue;
            const auto *p=v.data();unsigned reloc=Word(p,base+8);
            auto addr=[&](size_t o)->uint64_t{return uint64_t(Word(p,o))+base-reloc;};
            uint64_t tt=addr(base+24),bt=addr(base+28),ct=addr(base+44);
            unsigned count=Half(p,base+20),colors=Half(p,base+38);
            if(tt>v.size() || bt>v.size() || count>(v.size()-tt)/152)continue;
            for(unsigned i=0;i<count;++i){
                uint64_t t=tt+152*i,b=bt+32ull*Half(p,t+142);
                if(b+32>v.size())continue;
                uint64_t offset=addr(b),nameOff=addr(t+148);
                unsigned fmt=p[b+9],size=Word(p,b+4),w=Half(p,b+12),h=Half(p,b+14);
                if(!w || !h || w>2048 || h>2048 || offset>v.size() || size>v.size()-offset || (fmt>5 && (fmt<8 || fmt>10)))continue;
                std::string name;
                if(Word(p,t+148) && nameOff<v.size())name.assign(reinterpret_cast<const char*>(p+nameOff),strnlen(reinterpret_cast<const char*>(p+nameOff),std::min<size_t>(255,v.size()-nameOff)));
                if(result.count(name))continue;
                std::array<uint32_t,256> palette{};
                if(fmt==4 || fmt==5){
                    unsigned id=Half(p,t+138);if(id>=colors || ct>v.size() || ct+12ull*id+12>v.size())continue;
                    size_t c=ct+12*id;auto pal=addr(c+4);unsigned type=p[c+1],n=Half(p,c+2),stride=type==3?4:2;
                    if(type>3 || !n || n>256 || pal>v.size() || n*stride>v.size()-pal)continue;
                    for(unsigned j=0;j<n;++j)palette[j]=PspColor(type,p+pal+stride*j);
                }
                unsigned pw=1;while(pw<w)pw*=2;
                unsigned pitch=std::max(16u,fmt==4?pw/2:pw*(fmt==5?1:fmt==3?4:2));
                bool swizzle=Word(p,t+32)&1;
                unsigned block=fmt==8?8:16,bw=size/block/((h+3)/4);
                if(fmt>=8 && bw<(w+3)/4)continue;
                SurfacePtr image(SDL_CreateSurface(w,h,SDL_PIXELFORMAT_ARGB8888),SDL_DestroySurface);if(!image)continue;
                for(unsigned y=0;y<h;++y){
                    auto *row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(image->pixels)+image->pitch*y);
                    for(unsigned x=0;x<w;++x){
                        if(fmt>=8){row[x]=Dxt(p+offset+block*(y/4*bw+x/4),fmt,x%4,y%4);continue;}
                        unsigned stride=fmt==3?4:fmt<3?2:1, col=fmt==4?x/2:x*stride;
                        size_t pos=swizzle?((y/8)*pitch*8+(col/16)*128+(y%8)*16+col%16):y*pitch+col;
                        if(pos+stride>size){row[x]=0;continue;}
                        const auto *px=p+offset+pos;
                        row[x]=fmt==4?palette[(*px>>(4*(x%2)))&15]:fmt==5?palette[*px]:PspColor(fmt,px);
                    }
                }
                result.emplace(std::move(name),std::move(image));
            }
        }
        return result;
    }
    template<class Reader> void Load(Reader read){
        if(opened)return;
        Open(read);
        textures=Decode(File("projects/gt5m/race/GB/OnboardMeterRoot.gpb",read));
    }
    std::vector<std::string> maps;
    size_t nextMap=0;
    std::map<std::string,std::string> trackNames;
    std::string carName,trackName;
    PortraitSprite car,logo,photo;
    template<class Reader> void Picture(const std::string &name,Reader read,PortraitSprite &sprite){
        auto decoded=Decode(File(name,read));
        sprite={};
        if(!decoded.empty())sprite.Assign(std::move(decoded.begin()->second),2048);
    }
    static std::vector<std::string> Tokens(const std::string &name){
        std::vector<std::string> tokens;std::string word;
        for(unsigned char c:name){
            if(c==39)continue;
            if(c<128 && std::isalnum(c))word+=char(std::tolower(c));
            else if(!word.empty()){tokens.push_back(word);word.clear();}
        }
        if(!word.empty())tokens.push_back(word);
        return tokens;
    }
    static float Coverage(const std::vector<std::string>&a,const std::vector<std::string>&b){
        unsigned total=0,hit=0;
        for(const auto &x:a){
            total+=x.size();
            for(const auto &y:b){
                if(x==y || (x.size()>=2 && y.size()>=2 && (x.find(y)==0 || y.find(x)==0))){hit+=x.size();break;}
            }
        }
        return total?float(hit)/total:0;
    }
    template<class Reader> void Update(const PanelData &p,Reader read){
        if(!opened){
            Load(read);
            for(const auto &[name,e]:files)if(name.find("piece_gt5m/course_map_race/")==0 && name.size()>8 && name.substr(name.size()-8)=="_ps2.bin")maps.push_back(name);
        }
        if(carName!=p.carName){
            carName=p.carName;car={};std::string match;float best=.35f;
            auto tokens=Tokens(carName);
            for(const auto &[name,e]:files){
                if(name.find("car/thumbnail_L/") || name.size()<=19 || name.substr(name.size()-3)!=".00")continue;
                auto label=Tokens(name.substr(16,name.size()-19));
                if(label.empty() || std::find(tokens.begin(),tokens.end(),label.back())==tokens.end())continue;
                float score=Coverage(label,tokens)*std::sqrt(Coverage(tokens,label));
                if(score>best){best=score;match=name;}
            }
            if(!match.empty())Picture(match,read,car);
        }
        if(p.trackKey.empty())return;
        if(!trackNames.count(p.trackKey) && nextMap<maps.size()){
            const auto &name=maps[nextMap++];auto v=File(name,read);
            if(v.size()>=36)trackNames[std::string(reinterpret_cast<const char*>(v.data()+16),20)]=name;
        }
        auto it=trackNames.find(p.trackKey);
        std::string course=it==trackNames.end()?"":it->second;
        if(course==trackName)return;
        trackName=course;logo={};photo={};
        if(course.empty())return;
        auto base=course.substr(course.rfind('/')+1);base.resize(base.size()-8);
        if(base.find("r_")==0)base.erase(0,2);
        for(bool pic:{false,true}){
            std::string part=base;
            while(!part.empty()){
                std::string name=(pic?"piece_gt5m/course_image/":"piece_gt5m/course_logo_S/")+part+".img";
                if(files.count(name)){Picture(name,read,pic?photo:logo);break;}
                auto cut=part.rfind('_');if(cut==std::string::npos)break;part.resize(cut);
            }
        }
    }
    SDL_Surface *Find(const char *name) const {
        auto it=textures.find(name);return it==textures.end()?nullptr:it->second.get();
    }
};
