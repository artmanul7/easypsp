// SPDX-License-Identifier: GPL-2.0-or-later
// Geometry and colours from WipeoutPureMod.RaceView, duo-v0.13.0.
// The logical viewport is 640 x 480. Canvas scales it uniformly on RG DS Plus.
constexpr Color raceBg{7,17,31}, racePanel{13,28,48}, raceWhite{242,246,248};
constexpr Color raceRed{179,18,14}, raceDim{93,112,136};

std::string RaceTime(float t) {
	if (!(t >= 0 && double(t * 10) <= std::numeric_limits<int>::max())) return "-:--.-";
	const int tenths = int(t * 10);
	return StringFromFormat("%d:%02d.%d", tenths / 600, tenths / 10 % 60, tenths % 10);
}

float RaceLabel(Canvas &ui, std::string_view value, float x, float y, float height, Color tint, bool right = false) {
	auto &font = s.raceFont;
	if (!font.atlas || !font.line) {
		auto *face = Font(int(std::round(height * 1.1f)));
		int px = 0, py = 0;
		if (face) TTF_GetStringSize(face, value.data(), value.size(), &px, &py);
		float width = px * 480.0f / s.height;
		ui.DrawText(face, value, int(right ? x - width : x), int(y), int(std::ceil(width)) + 2, tint);
		return right ? x - width : x + width;
	}
	const float scale = height / font.line;
	float width = 0;
	for (char c : value) width += font.Get(c).advance * scale;
	float left = right ? x - width : x;
	SDL_SetSurfaceColorMod(font.atlas.get(), tint.r, tint.g, tint.b);
	for (char c : value) {
		const auto &g = font.Get(c);
		if (g.src.w && g.src.h)
			ui.BlitGlyph(font.atlas.get(), g.src, left + g.offset * scale, y, g.src.w * scale, g.src.h * scale);
		left += g.advance * scale;
	}
	return right ? x - width : left;
}

void RaceMap(Canvas &ui, const RaceData &race) {
	constexpr int l = 334, r = 614, t = 254, b = 454, arm = 18;
	ui.Rect(l,t,r-l,b-t,racePanel);
	for (int x : {l,r}) for (int y : {t,b}) {
		ui.Line(x,y,x+(x==l ? arm : -arm),y,gold,2);
		ui.Line(x,y,x,y+(y==t ? arm : -arm),gold,2);
	}
	RaceLabel(ui,"TRACK",l+12,t+10,12,gold);
	const auto &map = s.game.raceMap;
	if (map.points.size() < 20) {
		Text(ui,"The track map draws itself as the",l+8,332,r-l-16,15,raceDim,1);
		Text(ui,"ships race",l+8,354,r-l-16,15,raceDim,1);
		return;
	}
	const float scale = std::min((r-l-60)/std::max(1.0f,map.maxX-map.minX),(b-t-60)/std::max(1.0f,map.maxZ-map.minZ));
	const float ox = (l+r)*0.5f-(map.minX+map.maxX)*0.5f*scale;
	const float oz = (t+b)*0.5f-(map.minZ+map.maxZ)*0.5f*scale;
	const float dot = std::max(3.0f, 2.7f * scale);
	for (auto [x,z] : map.points) ui.RaceDot(ox+x*scale,oz+z*scale,dot,{223,246,252},128.0f/255);
	for (auto [x,z] : race.rivals) ui.RaceDot(ox+x*scale,oz+z*scale,6,gold);
	const float x = ox+race.player.first*scale, z = oz+race.player.second*scale;
	ui.RaceDot(x,z,11,raceWhite); ui.RaceDot(x,z,8,raceRed);
}

bool PaintRace(Canvas &ui, const PanelData &data) {
	ui.Rect(0,0,640,480,raceBg);
	if (!data.race) {
		Text(ui,"Start a race to see the telemetry",0,226,640,18,raceDim,1);
		return true;
	}
	const auto &race = *data.race;
	RaceLabel(ui,"POS",26,26,15,gold);
	RaceLabel(ui,"LAP",306,26,15,gold,true);
	float end = RaceLabel(ui,std::to_string(race.position),26,49,64,raceWhite);
	end = RaceLabel(ui,"/",end+2,77.8f,35.2f,gold);
	RaceLabel(ui,std::to_string(race.ships),end+2,77.8f,35.2f,raceWhite);
	RaceLabel(ui,std::to_string(race.lap),306,49,64,raceWhite,true);
	RaceLabel(ui,"CURRENT",26,165,15,gold);
	RaceLabel(ui,RaceTime(race.time),26,186,40,raceWhite);

	constexpr float l=334,r=614,barTop=120,low=133.5f,bottom=150;
	constexpr float step=l+(r-l)*0.62f;
	RaceLabel(ui,std::to_string(int(race.speed)),r,26,82,raceWhite,true);
	std::initializer_list<Point> shape{{l+5.4f,low},{step,low},{step+13.5f,barTop},{r,barTop},{r,bottom},{l+5.4f,bottom},{l,bottom-5.4f},{l,low+5.4f}};
	ui.Polygon(shape,racePanel);
	ui.BeginClip(l,low,(r-l)*std::clamp(race.speed/race.topSpeed,0.0f,1.0f),bottom-low);
	ui.Polygon(shape,raceRed);
	ui.EndClip();
	Point prev=*(shape.end()-1);
	for (auto p : shape) { ui.Line(prev.first,prev.second,p.first,p.second,gold,2); prev=p; }
	const float kmhWidth=s.raceFont.atlas ? (s.raceFont.Get('K').advance+s.raceFont.Get('M').advance+s.raceFont.Get('/').advance+s.raceFont.Get('H').advance)*12.0f/s.raceFont.line : 36;
	ui.Rect(int(r-kmhWidth-10),154,int(kmhWidth+10),18,racePanel);
	RaceLabel(ui,"KM/H",r-5,157,12,raceWhite,true);
	const float energy=std::clamp(race.shield/100,0.0f,1.0f);
	std::initializer_list<Point> shield{{l,186},{488,186},{502.3f,193.7f},{r,193.7f},{r,208},{l,208}};
	ui.Polygon(shield,racePanel);
	ui.BeginClip(l,186,(r-l)*energy,22);
	ui.Polygon(shield,energy>0.5f ? Color{223,246,252} : energy>0.25f ? Color{240,162,28} : Color{224,48,42});
	ui.EndClip();
	RaceLabel(ui,"ENERGY",l,214,12,gold);
	RaceLabel(ui,std::to_string(int(std::round(100*energy))),r,214,12,raceWhite,true);
	int row=0;
	for (auto [name,t] : {std::pair{"LAP",race.lapTime},{"LAST",race.lastLap},{"BEST",race.bestLap}}) {
		const float y=254+row*200/3.0f;
		RaceLabel(ui,name,26,y,15,gold);
		RaceLabel(ui,RaceTime(t),26,y+21,34,t<0 ? raceDim : row==2 ? gold : raceWhite);
		++row;
	}
	RaceMap(ui,race);
	return true;
}
