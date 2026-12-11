// SPDX-License-Identifier: GPL-2.0-or-later
// Native adaptation of PPSSPP-Duo's PataponArt. Artwork is read from the mounted game.
#include <zlib.h>

class DrumArt {
	using Bytes = std::vector<uint8_t>;
	static constexpr size_t limit = 48 * 1024 * 1024;
	struct Entry { uint32_t offset=0, size=0; };
	static Entry Find(const Bytes &bytes,std::string_view wanted) {
		if (bytes.size()<40 || memcmp(bytes.data(),"BND\0",4)) return {};
		const size_t names=Word(bytes.data(),16), end=std::min<size_t>(bytes.size(),Word(bytes.data(),20));
		std::vector<std::string> folders;
		size_t match=0;
		for (size_t pos=names; pos && pos+7<=end;) {
			const size_t length=bytes[pos+2];
			if (length<8) break;
			const auto *name=reinterpret_cast<const char*>(bytes.data()+pos+7);
			std::string part(name,strnlen(name,std::min(length,end-pos)-7));
			int depth=std::abs(static_cast<int8_t>(bytes[pos]));
			while (folders.size()>size_t(std::max(0,depth-1))) folders.pop_back();
			std::string full;
			for (const auto &folder : folders) full+=folder;
			if (full+part==wanted) { match=pos; break; }
			if (!part.empty() && part.back()=='/') folders.push_back(part);
			pos+=length;
		}
		if (!match) return {};
		const size_t count=std::min<size_t>(Word(bytes.data(),36),(bytes.size()-40)/16);
		for (size_t i=0;i<count;++i) {
			auto *row=bytes.data()+40+16*i;
			if (Word(row,4)==match) return {Word(row,8),Word(row,12)};
		}
		return {};
	}
	static bool Inflate(Bytes &data) {
		if (data.size()<2 || data[0]!=31 || data[1]!=139) return true;
		z_stream stream{};
		stream.next_in=data.data(); stream.avail_in=data.size();
		if (inflateInit2(&stream,31)!=Z_OK) return false;
		Bytes result;
		int rc=Z_OK;
		while (rc==Z_OK && result.size()<limit) {
			size_t start=result.size();
			result.resize(start+65536);
			stream.next_out=result.data()+start; stream.avail_out=65536;
			rc=inflate(&stream,Z_NO_FLUSH);
			result.resize(start+65536-stream.avail_out);
		}
		inflateEnd(&stream);
		if (rc!=Z_STREAM_END) return false;
		data.swap(result);
		return true;
	}
public:
	SurfacePtr atlas{nullptr,SDL_DestroySurface};
	std::array<SDL_Rect,4> regions{};
	template<class Reader> void Load(bool sequel,Reader read) {
		auto header=read(0,32768);
		if (header.size()<40) return;
		auto end=Word(header.data(),20);
		if (end>limit) return;
		if (end>header.size()) header=read(0,end);
		const char *p1[]={"loadinggroup/systemdata.bnd","loadinggroupcmn.bnd","texturelist.bnd","system.texls","int_font00.gxt"};
		const char *p2[]={"loadinggroup/gamedata.bnd","loadinggroupcmn.bndz","modellist.bnd","game.mdll","int_font00.gxt"};
		const auto chain=sequel?p2:p1;
		const auto first=Find(header,chain[0]);
		if (!first.size || first.size>limit) return;
		Bytes cur=read(first.offset,first.size);
		if (cur.size()!=first.size) return;
		for (int i=1;i<5;++i) {
			if (!Inflate(cur)) return;
			auto e=Find(cur,chain[i]);
			if (!e.size || e.offset>cur.size() || e.size>cur.size()-e.offset) return;
			cur=Bytes(cur.begin()+e.offset,cur.begin()+e.offset+e.size);
		}
		if (Inflate(cur)) Decode(cur);
	}
	void Decode(const Bytes &bytes) {
		if (bytes.size()<128 || memcmp(bytes.data(),"XXG.01.0",8)) return;
		const size_t pixSize=Word(bytes.data(),0x44);
		if (pixSize>bytes.size()-128) return;
		std::array<uint32_t,256> cmd{};
		std::array<bool,256> seen{};
		bool started=false;
		for (size_t o=(128+pixSize)&~size_t(3);o+4<=bytes.size();o+=4) {
			auto word=Word(bytes.data(),o),op=word>>24;
			if (!started) started=op==0xc2 && o+8<=bytes.size() && bytes[o+7]==0xc3;
			if (!started) continue;
			if (op==11) break;
			if (!seen[op]) { cmd[op]=word&0xffffff; seen[op]=true; }
		}
		int format=cmd[0xc3]&15, stride=cmd[0xa8]&2047;
		if ((format!=4 && format!=5) || !stride) return;
		const int rowBytes=format==4 ? stride/2 : stride;
		if (!rowBytes) return;
		const int w=std::min(stride,1<<(seen[0xb8] ? cmd[0xb8]&15 : 8)), h=pixSize/rowBytes;
		const size_t pixels=cmd[0xa0], pal=cmd[0xb0]|((cmd[0xb1]&0xf0000)<<8);
		const int pf=cmd[0xc5]&3, colors=std::min(cmd[0xc4]*8,256u);
		if (w<2 || h<2 || w>1024 || h>1024 || pixels>bytes.size() || pixSize>bytes.size()-pixels ||
			pal>bytes.size() || size_t(colors*(pf==3?4:2))>bytes.size()-pal) return;
		SurfacePtr decoded(SDL_CreateSurface(w,h,SDL_PIXELFORMAT_ARGB8888),SDL_DestroySurface);
		if (!decoded) return;
		std::array<uint32_t,256> palette{};
		for (int i=0;i<colors;++i) {
			const auto *p=bytes.data()+pal+i*(pf==3?4:2);
			const unsigned v=Half(p);
			unsigned r,g,b,a;
			if (pf==3) {r=p[0];g=p[1];b=p[2];a=p[3];}
			else if (pf==2) {r=(v&15)*17;g=((v>>4)&15)*17;b=((v>>8)&15)*17;a=(v>>12)*17;}
			else {r=(v&31)*255/31;g=pf ? ((v>>5)&31)*255/31 : ((v>>5)&63)*255/63;
				b=((v>>(pf?10:11))&31)*255/31;a=pf?(v>>15)*255:255;}
			palette[i]=(a<<24)|(r<<16)|(g<<8)|b;
		}
		for (int y=0;y<h;++y) for (int x=0;x<w;++x) {
			int bx=format==4?x/2:x, off=y*rowBytes+bx;
			if (cmd[0xc2]&1) off=((y/8)*(rowBytes/16)+bx/16)*128+(y%8)*16+bx%16;
			if (size_t(off)>=pixSize) return;
			const int val=bytes[pixels+off], idx=format==5?val:((x&1)?val>>4:val&15);
			static_cast<uint32_t*>(decoded->pixels)[y*(decoded->pitch/4)+x]=palette[idx];
		}
		auto opaque=[&](int x,int y){return (static_cast<uint32_t*>(decoded->pixels)[y*(decoded->pitch/4)+x]>>24)>16;};
		for (int half=0;half<2;++half) {
			const int x0=half*w/2,x1=(half+1)*w/2;
			int previous=-1, gap=0, split=h/2;
			for (int y=0;y<h;++y) {
				int x=x0; while (x<x1 && !opaque(x,y)) ++x;
				if (x==x1) continue;
				if (previous>=0 && y-previous-1>gap) {gap=y-previous-1;split=previous+1+gap/2;}
				previous=y;
			}
			for (int row=0;row<2;++row) {
				int l=x1,r=x0-1,t=h,b=-1;
				for (int y=row?split:0;y<(row?h:split);++y) for(int x=x0;x<x1;++x) if(opaque(x,y)){
					l=std::min(l,x);r=std::max(r,x);t=std::min(t,y);b=std::max(b,y);
				}
				if (r<l || b<t) return;
				regions[half+row*2]={l,t,r-l+1,b-t+1};
			}
		}
		SDL_SetSurfaceBlendMode(decoded.get(),SDL_BLENDMODE_BLEND);
		atlas=std::move(decoded);
	}
};
