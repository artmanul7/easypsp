// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "Common/UI/EasypspClassic.h"
#include <cstdio>
#include <sys/stat.h>

// BananaOS owns the mixer. Its volume command also updates this notification
// for the speaker, wired audio and Bluetooth. Never change the mixer here.
class EasypspVolume {
public:
	bool Poll(double now, const char *path = "/run/banana/osd") {
		if (now >= next_) {
			next_ = now + 0.06;
			struct stat st{};
			const bool exists = stat(path, &st) == 0 && S_ISREG(st.st_mode);
			if (exists && (st.st_mtim.tv_sec != stamp_.tv_sec || st.st_mtim.tv_nsec != stamp_.tv_nsec || st.st_ino != inode_)) {
				std::ifstream in(path);
				std::string kind;
				int value;
				if (in >> kind >> value) {
					stamp_ = st.st_mtim;
					inode_ = st.st_ino;
					if (ready_ && kind == "volume" && value >= 0 && value <= 100) {
						level_ = value;
						until_ = now + 1.6;
					}
				}
			}
			ready_ = true;
		}
		return now < until_;
	}
	int Level() const { return level_; }
	// Logical pixels, scaled for the current EasyPSP UI. The glyphs and
	// palette are shared with Dashboard and the keyboard.
	template<class Rect>
	void Paint(int width, int height, const easypsp_classic::Palette &p, Rect rect) const {
		const int scale = std::max(1, std::min(width / 162, height / 200));
		const int x0 = (width - 142 * scale) / 2;
		const int y0 = 7 * scale;
		auto box = [&](int x, int y, int w, int h, unsigned c) {
			if (w > 0 && h > 0) rect(x0+x*scale,y0+y*scale,w*scale,h*scale,c);
		};
		auto card = [&](int i, int y, unsigned c) {
			box(2+i, i+y, 138-2*i, 21-2*i, c);
			box(i, 2+i+y, 142-2*i, 17-2*i, c);
			box(1+i, 1+i+y, 140-2*i, 19-2*i, c);
		};
		card(0,1,p[9]); card(0,0,p[5]); card(1,0,p[2]);
		box(6,9,3,4,p[6]);
		for (int i=0;i<4;i++) box(9+i,8-i,1,6+2*i,p[6]);
		if (level_) {
			box(15,9,1,4,p[7]);
			box(17,7,1,1,p[7]); box(18,8,1,6,p[7]); box(17,14,1,1,p[7]);
		} else {
			for (int i=0;i<5;i++) {box(15+i,9+i,1,1,p[7]);box(19-i,9+i,1,1,p[7]);}
		}
		box(24,7,84,8,p[5]); box(25,8,82,6,p[0]);
		box(25,8,(82*level_+50)/100,6,p[7]);
		char str[8]; snprintf(str,sizeof(str),"%3d%%",level_);
		for(int j=0;j<4;j++) {
			auto glyph=easypsp_classic::glyph(str[j]);
			for(int x=0;x<5;x++) for(int y=0;y<7;y++)
				if(glyph[x] & (1<<y)) box(113+j*6+x,7+y,1,1,p[6]);
		}
	}
private:
	bool ready_=false;
	int level_=0;
	double until_=0, next_=0;
	timespec stamp_{};
	ino_t inode_=0;
};
