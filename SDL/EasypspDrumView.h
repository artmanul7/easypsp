// SPDX-License-Identifier: GPL-2.0-or-later
// PataponMod.DrumView layout from PPSSPP-Duo. Both models use the same dp coordinate space.
constexpr std::array<Point,4> drumCenters{{{333.4f,285.8f},{562.6f,285.8f},{448,169.1f},{448,402.5f}}};
constexpr float drumRadius=364.0f/5.4f;
constexpr Color symbolColors[]={{229,138,216},{242,99,126},{63,211,165},{127,168,245}};
constexpr Color artColors[]={{229,38,46},{79,166,222},{65,185,122},{244,194,27}};
constexpr Color drumBackground{13,17,23},drumSurface{28,36,48},drumText{230,237,243};
constexpr Color drumDim{139,152,165},drumPressed{44,58,77},drumDisabled{74,85,96};

static int DrumStyleButtonLeft() {
	int textWidth = 0, textHeight = 0;
	auto *font = Font(13, true);
	const char *label = s.useDrumArt ? "Classic" : "Game look";
	if (font && s.height && TTF_GetStringSize(font, label, 0, &textWidth, &textHeight))
		return 628 - 24 - std::lround(textWidth * 480.0 / s.height);
	return s.useDrumArt ? 561 : 542;
}

static void DrumSymbol(Canvas &ui,int drum,float x,float y,float r,Color color,Color under) {
	const int stroke=std::max(1,int(std::lround(r*0.26f)));
	auto line=[&](float ax,float ay,float bx,float by){
		ui.Line(int(x+ax*r)-stroke/2,int(y+ay*r)-stroke/2,int(x+bx*r)-stroke/2,int(y+by*r)-stroke/2,color,stroke);
	};
	switch(drum){
	case 0: line(-.75,-.75,.75,-.75); line(.75,-.75,.75,.75); line(.75,.75,-.75,.75);line(-.75,.75,-.75,-.75);break;
	case 1: ui.RaceDot(x,y,r*.9f+stroke/2.f,color);ui.RaceDot(x,y,r*.9f-stroke/2.f,under);break;
	case 2: line(0,-1,.95,.65);line(.95,.65,-.95,.65);line(-.95,.65,0,-1);break;
	default:line(-.8,-.8,.8,.8);line(-.8,.8,.8,-.8);break;
	}
}

bool PaintDrums(Canvas &ui,const PanelData &data,Game game) {
	const auto &beats=data.rhythm;
	const bool art=s.drumArt.atlas && s.useDrumArt;
	ui.Rect(0,0,640,480,drumBackground);
	const float rowH=(460-7*5)/8.f;
	for (int i=0;i<8;++i) {
		const auto song=DrumSong(i,game==Game::Patapon2);
		int top=std::lround(10+i*(rowH+5)), cy=std::lround(top+rowH/2);
		const bool played=i==beats.song;
		int matched=DrumPrefix(song,beats.sequence)?int(beats.sequence.size()):0;
		Color tile=played?Color{61,155,233}:matched?drumPressed:drumSurface;
		ui.Rounded(10,top,246,std::lround(rowH),10,tile);
		ui.DrawText(Font(19,true),song.name,26,cy-11,120,matched||played?drumText:drumDim);
		float radius=246*.5f/13.5f;
		float x=256-rowH*.3f-radius;
		for (int j=song.length-1;j>=0;--j,x-=radius*2.7f) {
			int drum=song.hits[j];
			DrumSymbol(ui,drum,x,cy,radius,j<matched||played?symbolColors[drum]:drumDisabled,tile);
		}
	}
	ui.Rounded(266,10,364,82,12,drumSurface);
	if(beats.song>=0) {
		std::string name=DrumSong(beats.song,game==Game::Patapon2).name;
		std::transform(name.begin(),name.end(),name.begin(),[](unsigned char c){return std::toupper(c);});
		ui.DrawText(Font(41,true),name+"!",266,27,364,{76,195,138},1);
	} else {
		const auto &trail=beats.missed.empty()?beats.sequence:beats.missed;
		for(int j=0;j<5;++j){
			float x=266+72.8f*(j+.5f);
			if(size_t(j)<trail.size()) DrumSymbol(ui,trail[j],x,51,18,beats.missed.empty()?symbolColors[trail[j]]:Color{227,163,59},drumSurface);
			else ui.RaceDot(x,51,4.5f,drumPressed);
		}
	}
	constexpr const char *names[]={"PATA","PON","CHAKA","DON"};
	for(int i=0;i<4;++i){
		auto [x,y]=drumCenters[i];
		bool lit=beats.flash[i];
		Color tile=lit?(art?artColors[i]:symbolColors[i]):drumSurface;
		ui.RaceDot(x,y,drumRadius,tile);
		if(art){
			const auto &r=s.drumArt.regions[i];
			float scale=2*drumRadius*(lit?.98f:.90f)/std::max(r.w,r.h);
			ui.Blit(s.drumArt.atlas.get(),r,int(x-r.w*scale/2),int(y-r.h*scale/2),int(r.w*scale),int(r.h*scale));
		}else{
			DrumSymbol(ui,i,x,y-drumRadius*.18f,drumRadius*.3f,lit?drumBackground:symbolColors[i],tile);
			ui.DrawText(Font(16,true),names[i],int(x)-60,int(y+drumRadius*.52f)-16,120,lit?drumBackground:drumText,1);
		}
	}
	if(s.drumArt.atlas){
		int left = DrumStyleButtonLeft();
		ui.Rounded(left,432,628-left,36,14,drumSurface);
		ui.DrawText(Font(13,true),art?"Classic":"Game look",left,442,628-left,drumText,1);
	}
	return true;
}
