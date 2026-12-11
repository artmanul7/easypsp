// SPDX-License-Identifier: GPL-2.0-or-later
// Native reader for the Metal Gear Ac!d QAR/TXP illustrations and English card text.
struct MgaLibrary {
	using Bytes=std::vector<uint8_t>;
	std::array<Bytes,5> packs;
	std::map<unsigned,SurfacePtr> pictures;
	std::vector<std::string> strings;
	bool loaded=false;
	static constexpr const char *types[]={"ch","it","sp","ac","wp"};
	static Bytes Unpack(const Bytes &src){
		if(src.size()<8)return {};
		unsigned len=Word(src.data());if(!len || len>16*1024*1024)return {};
		Bytes result(len);uLongf actual=len;
		if(uncompress(result.data(),&actual,src.data()+4,src.size()-4)!=Z_OK || actual!=len)return {};
		return result;
	}
	void Texts(const Bytes &v){
		static constexpr char key[]="SOCOM\n\0FAMAS\n";
		auto it=std::search(v.begin(),v.end(),key,key+sizeof(key));if(it==v.end())return;
		size_t pos=it-v.begin();
		for(size_t end=pos&~size_t(3);end>=4 && pos-end<131072;end-=4){
			size_t start=end;while(start>=4 && v[start-1]==0x80)start-=4;
			unsigned count=(end-start)/4;
			if(count<=510+251 || (Word(v.data(),start+32)&0xffffff)!=pos-end)continue;
			for(unsigned n=0;n<count;++n){
				size_t at=end+(Word(v.data(),start+4*n)&0xffffff);
				std::string str;
				if(at<v.size()){
					auto p=reinterpret_cast<const char*>(v.data()+at);
					str.assign(p,strnlen(p,std::min<size_t>(4096,v.size()-at)));
					while(!str.empty() && (str.back()=='\n' || str.back()=='\r'))str.pop_back();
				}
				strings.push_back(std::move(str));
			}
			break;
		}
	}
	void Archive(const Bytes &v){
		static constexpr char key[]="resident.qar";
		auto it=std::search(v.begin(),v.end(),key,key+sizeof(key));if(it==v.end())return;
		size_t start=((it-v.begin())+sizeof(key)+3)&~size_t(3);
		if(start+16>v.size())return;
		unsigned len=Word(v.data(),start);if(len<12 || len>v.size()-start-16)return;
		const uint8_t *q=v.data()+start+16;
		for(unsigned at=(len-8)&~3u;at>=4;at-=4){
			unsigned n=Word(q,at);if(!n || n>4096 || 4+n*8>=len-at)continue;
			uint64_t total=0;for(unsigned i=0;i<n;++i)total+=(uint64_t(Word(q,at+8+8*i))+127)&~uint64_t(127);
			if(std::abs(double(total)-at)>=1024)continue;
			size_t names=at+4+n*8,off=0;
			for(unsigned i=0;i<n && names<len;++i){
				auto str=reinterpret_cast<const char*>(q+names);
				size_t l=strnlen(str,len-names);unsigned size=Word(q,at+8+8*i);
				if(l==len-names || off>at || size>at-off)return;
				for(unsigned t=0;t<5;++t)if(std::string_view(str,l)==StringFromFormat("cd_illust%s.txp",types[t]))
					packs[t].assign(q+off,q+off+size);
				off+=(uint64_t(size)+127)&~uint64_t(127);names+=l+1;
			}
			break;
		}
	}
	template<class Reader> void Load(Reader read){
		if(loaded)return;
		loaded=true;
		Texts(Unpack(read("disc0:/PSP_GAME/USRDIR/stage/com/_zar",0,1024*1024)));
		Archive(Unpack(read("disc0:/PSP_GAME/USRDIR/stage/init/_zar",0,8*1024*1024)));
	}
	std::string GetText(unsigned i)const{return i<strings.size()?strings[i]:"";}
	SDL_Surface *Picture(const CardData &c){
		if(c.type<0 || c.type>=5)return nullptr;
		unsigned key=(unsigned(c.type)<<16)|(unsigned(c.art)&65535);
		if(auto it=pictures.find(key);it!=pictures.end())return it->second.get();
		auto it=pictures.emplace(key,SurfacePtr(nullptr,SDL_DestroySurface)).first;
		auto &v=packs[c.type];if(v.size()<28)return nullptr;
		auto name=StringFromFormat("cd_%s%03d_alp_ovl",types[c.type],std::max(1,c.art));
		unsigned hash=0;for(char x:name)hash=(((hash>>19)|(hash<<5))+unsigned(x))&0xffffff;
		unsigned count=Word(v.data(),12),table=Word(v.data(),16),tex=UINT32_MAX;
		if(table>v.size() || count>(v.size()-table)/48)return nullptr;
		for(unsigned i=0;i<count;++i)if(Word(v.data(),table+48*i)==hash){
			tex=(Word(v.data(),table+48*i+16)-32)/16;break;
		}
		if(tex>=Word(v.data(),4) || tex>=(v.size()-28)/16)return nullptr;
		const auto *e=v.data()+28+tex*16;
		unsigned w=e[0],h=e[2],fmt=Half(e,4),px=Word(e,8),clut=Word(e,12);
		if(!w || !h || (fmt!=4 && fmt!=5) || px>v.size() || clut<4 || clut>v.size())return nullptr;
		unsigned pitch=fmt==4?(w+1)/2:w;
		Bytes raw(pitch*((h+7)/8)*8);
		if(Half(e,6)&2){
			uLongf out=raw.size();
			if(clut<px || uncompress(raw.data(),&out,v.data()+px,clut-px)!=Z_OK)return nullptr;
		}else memcpy(raw.data(),v.data()+px,std::min(raw.size(),v.size()-px));
		auto &s=it->second;s.reset(SDL_CreateSurface(w,h,SDL_PIXELFORMAT_ARGB8888));
		if(!s)return nullptr;
		for(unsigned y=0;y<h;++y){
			auto *row=reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(s->pixels)+s->pitch*y);
			for(unsigned x=0;x<w;++x){
				unsigned col=fmt==4?x/2:x,idx=(y/8)*((pitch+15)/16)*128+(col/16)*128+(y%8)*16+col%16;
				unsigned cidx=idx<raw.size()?raw[idx]:0;if(fmt==4)cidx=(cidx>>(x%2*4))&15;
				size_t p=clut-4+4*cidx;row[x]=p+4<=v.size()?(uint32_t(v[p+3])<<24)|(v[p]<<16)|(v[p+1]<<8)|v[p+2]:0;
			}
		}
		return s.get();
	}
};
