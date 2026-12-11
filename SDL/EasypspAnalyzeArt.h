// SPDX-License-Identifier: GPL-2.0-or-later
// Native reading of Persona3Art's CRI @UTF tables, CRILAYLA streams and TMX sprites.
struct AnalyzeArt{
	using Bytes=std::vector<uint8_t>;
	struct Utf{
		const Bytes &v;
		struct Column{unsigned type;size_t offset;bool perRow;};
		std::map<std::string,Column> columns;
		size_t strings=0,rowsAt=0,stride=0,rows=0;
		uint64_t be(size_t at,unsigned n)const{
			if(at>v.size() || n>v.size()-at)return 0;
			uint64_t result=0;for(unsigned i=0;i<n;++i)result=(result<<8)|v[at+i];return result;
		}
		std::string str(size_t pos)const{
			if(pos>=v.size())return {};
			auto *p=reinterpret_cast<const char*>(v.data()+pos);
			return std::string(p,strnlen(p,std::min<size_t>(256,v.size()-pos)));
		}
		explicit Utf(const Bytes &src):v(src){
			if(v.size()<48 || memcmp(v.data()+16,"@UTF",4))return;
			rowsAt=24+be(24,4);strings=24+be(28,4);stride=be(42,2);size_t count=be(40,2);
			size_t at=48,inRow=0;
			constexpr unsigned sizes[]={1,1,2,2,4,4,8,8,4,0,4,8};
			for(size_t i=0;i<count;++i){
				if(at+5>v.size())return;
				unsigned flags=v[at++],type=flags&15;
				std::string key=str(strings+be(at,4));at+=4;
				if(type>=std::size(sizes)||!sizes[type])return;
				unsigned storage=flags&0xf0;
				if(storage==0x30){columns[key]={type,at,false};at+=sizes[type];}
				if(storage==0x50){columns[key]={type,inRow,true};inRow+=sizes[type];}
			}
			if(rowsAt<=v.size() && stride && inRow<=stride)rows=std::min<uint64_t>(be(44,4),(v.size()-rowsAt)/stride);
		}
		uint64_t Get(size_t row,const char *name)const{
			auto it=columns.find(name);if(it==columns.end() || row>=rows)return 0;auto &c=it->second;
			unsigned n=c.type<=1?1:c.type<=3?2:c.type==6 || c.type==7?8:4;
			return be(c.offset+(c.perRow?rowsAt+row*stride:0),n);
		}
		std::string String(size_t row,const char *key)const{return str(strings+Get(row,key));}
	};
	static Bytes Expand(Bytes v){
		if(v.size()<16 || memcmp(v.data(),"CRILAYLA",8))return v;
		unsigned size=Word(v.data(),8),header=Word(v.data(),12);
		if(size>16*1024*1024 || uint64_t(header)+272>v.size())return {};
		Bytes out(size+256);memcpy(out.data(),v.data()+16+header,256);
		size_t bit=0;
		auto bits=[&](unsigned n){unsigned result=0;while(n-- && bit<size_t(header)*8){
			result=result*2+((v[15+header-bit/8]>>(7-bit%8))&1);++bit;}return result;};
		for(size_t pos=out.size();pos>256;){
			if(bit+1>header*8u)return {};
			if(!bits(1)){if(bit+8>header*8u)return {};out[--pos]=bits(8);continue;}
			if(bit+13>header*8u)return {};
			unsigned distance=bits(13)+3,length=3;
			if(distance>out.size()-pos)return {};
			for(unsigned n:{2u,3u,5u,8u}){
				unsigned add;
				do{
					if(bit+n>header*8u)return {};
					add=bits(n);length+=add;
					if(length>size+256)return {};
				}while(n==8 && add==255);
				if(add!=(1u<<n)-1)break;
			}
			while(length-- && pos>256){--pos;out[pos]=out[pos+distance];}
		}
		return out;
	}
	std::map<std::string,SurfacePtr> textures;
	bool tried=false;
	static SurfacePtr Texture(const uint8_t *d,size_t size,unsigned which){
		SurfacePtr s(nullptr,SDL_DestroySurface);if(size<32 || Word(d,8)!=0x30525053 || which>=Half(d,20))return s;
		size_t i=uint64_t(Word(d,24))+which*8+4;
		if(i+4>size)return s;
		size_t t=Word(d,i);if(t+64>size || Word(d,t+8)!=0x30584d54)return s;
		unsigned w=Half(d,t+18),h=Half(d,t+20),fmt=d[t+22],colors=fmt==19?256:16;
		size_t at=t+64+4*colors;
		if(!w || !h || w>1024 || h>1024 || (fmt!=19 && fmt!=20) || at+(fmt==19?w*h:(w*h+1)/2)>size)return s;
		s.reset(SDL_CreateSurface(w,h,SDL_PIXELFORMAT_ARGB8888));if(!s)return s;
		std::array<uint32_t,256> pal{};
		for(unsigned i=0;i<colors;++i){
			unsigned j=colors==16?i:(i&0xe7)|((i&8)<<1)|((i&16)>>1);
			auto p=d+t+64+4*j;pal[i]=(std::min(255u,unsigned(p[3])*2)<<24)|(p[0]<<16)|(p[1]<<8)|p[2];
		}
		for(unsigned y=0;y<h;++y){auto row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(s->pixels)+y*s->pitch);
			for(unsigned x=0;x<w;++x){unsigned k=y*w+x;row[x]=pal[fmt==19?d[at+k]:(d[at+k/2]>>(4*(k%2)))&15];}}
		return s;
	}
	void Pack(const uint8_t *d,size_t size,bool faces){
		if(size<4)return;
		size_t at=4;
		for(unsigned n=Word(d);n && at+36<=size;--n){
			std::string name(reinterpret_cast<const char*>(d+at),strnlen(reinterpret_cast<const char*>(d+at),32));
			unsigned sz=Word(d,at+32);at+=36;if(sz>size-at)break;
			if((faces && name.size()==12 && name.substr(0,6)=="b_face" && name.substr(8)==".spr") || (!faces && name=="c_main_01.spr")){
				for(unsigned i=0;i<2;++i){
					auto s=Texture(d+at,sz,i);if(!s)continue;
					std::string key=faces?name.substr(6,2)+(i?"-outline":"-face"):i?"labels":"icons";
					if(key=="icons" || (faces && i)){
						uint32_t tint=faces?0x86dafb:0x393939;
						for(int y=0;y<s->h;++y){
							auto row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(s->pixels)+y*s->pitch);
							for(int x=0;x<s->w;++x)row[x]=(row[x]&0xff000000)|tint;
						}
					}
					textures.emplace(key,std::move(s));
				}
			}
			at=(at+sz+3)&~size_t(3);
		}
	}
	template<class Reader> void Load(Reader read){
		if(tried)return;tried=true;const char *cpk="disc0:/PSP_GAME/USRDIR/umd0.cpk";
		auto header=read(cpk,0,4096);Utf c(header);uint64_t tocOff=c.Get(0,"TocOffset"),tocSize=c.Get(0,"TocSize");
		if(!tocOff || tocOff>INT32_MAX || !tocSize || tocSize>1048576)return;
		auto content=c.Get(0,"ContentOffset");
		const uint64_t base=content?std::min(tocOff,content):tocOff;
		auto toc=read(cpk,tocOff,tocSize);Utf t(toc);
		for(size_t i=0;i<t.rows;++i){
			auto name=t.String(i,"FileName"),dir=t.String(i,"DirName");bool faces=dir=="data/battle/panel" && name=="btlpanel.bin";
			if(!faces && !(dir=="data" && name=="init_free.bin"))continue;
			auto rel=t.Get(i,"FileOffset"),len=t.Get(i,"FileSize");
			if(rel>INT32_MAX-base || !len || len>4*1024*1024)continue;
			Bytes raw;
            raw.reserve(len);
            while(raw.size()<len){
                size_t amount=std::min<uint64_t>(512*1024,len-raw.size());
                auto fragment=read(cpk,base+rel+raw.size(),amount);
                if(fragment.size()!=amount)break;
                raw.insert(raw.end(),fragment.begin(),fragment.end());
            }
            if(raw.size()!=len)continue;
            auto packed=Expand(std::move(raw));
			if(faces){Pack(packed.data(),packed.size(),true);continue;}
			for(size_t pos=0;pos+256<=packed.size();){
				auto *p=packed.data()+pos;unsigned sz=Word(p,252);if(sz>packed.size()-pos-256)break;
				if(strnlen(reinterpret_cast<const char*>(p),252)==13 && !memcmp(p,"init/camp.bin",13)){Pack(p+256,sz,false);break;}
				pos=(pos+256+sz+63)&~size_t(63);
			}
		}
	}
	SDL_Surface *Find(const std::string &key)const{auto it=textures.find(key);return it==textures.end()?nullptr:it->second.get();}
};
