// SPDX-License-Identifier: GPL-2.0-or-later
// Native layouts adapted from mkaflowski/PPSSPP-Duo.

void Text(Canvas &ui, std::string_view text, int x, int y, int width, int size, Color color, int alignment = 0) {
	ui.DrawText(Font(size), text, x, y, width, color, alignment);
}

void Bar(Canvas &ui, int x, int y, int w, int h, float value, Color track, Color fill) {
	ui.Rounded(x, y, w, h, h / 3, track);
	ui.Rounded(x, y, int(w * std::clamp(value, 0.0f, 1.0f)), h, h / 3, fill);
}

void Value(Canvas &ui, std::string_view label, std::string_view value, int x, int y, int w, Color tint) {
	Text(ui, label, x, y, w, 18, tint);
	Text(ui, value, x, y + 23, w, 30, bright);
}

std::string_view MetricText(const PanelData &data, std::string_view label) {
	for (const auto &row : data.metrics) if (row.label == label) return row.value;
	return "—";
}

void Route(Canvas &ui, const std::vector<Point> &course, const std::vector<Point> &rivals,
	int x, int y, int w, int h, Color line, Color marker, bool markPlayer) {
	if (course.size() < 2) return;
	float minX = course.front().first, maxX = minX, minY = course.front().second, maxY = minY;
	for (auto [px, py] : course) {
		minX = std::min(minX, px);
		maxX = std::max(maxX, px);
		minY = std::min(minY, py);
		maxY = std::max(maxY, py);
	}
	const float scale = std::min(w / std::max(1.0f, maxX - minX), h / std::max(1.0f, maxY - minY));
	const auto project = [&](Point p) {
		return std::pair<int, int>{int(x + w * 0.5f + (p.first - (minX + maxX) * 0.5f) * scale),
			int(y + h * 0.5f - (p.second - (minY + maxY) * 0.5f) * scale)};
	};
	auto [lastX, lastY] = project(course.front());
	for (const Point &point : course) {
		const auto [px, py] = project(point);
		ui.Line(lastX, lastY, px, py, line, 3);
		lastX = px;
		lastY = py;
	}
	for (const Point &p : rivals) {
		const auto [px, py] = project(p);
		if (px >= x && px <= x + w && py >= y && py <= y + h) ui.Circle(px, py, 4, marker);
	}
	if (markPlayer) ui.Circle(lastX, lastY, 6, bright);
}

#include "EasypspRaceView.h"

#include "EasypspDrumView.h"

#include "EasypspCityView.h"

// Layout, cell bevels and typography follow LuminesMod.LuminesView.onDraw.
bool PaintLumines(Canvas &ui, const PanelData &data) {
	constexpr Color bg{13,17,23}, surface{28,36,48}, ink{230,237,243}, dim{139,152,165};
	ui.Rect(0,0,640,480,bg);
	auto label = [&](std::string_view value,int x,int baseline,int width,int size,Color color,int align) {
		ui.DrawText(Font(size,true),value,x,baseline-int(std::round(size*0.94)),width,color,align);
	};
	if (data.blocks[0] == 0) {
		const bool waiting = data.hint.find("Regional") != std::string::npos;
		label(waiting ? "Waiting for a game… (this version may not be supported)" :
			"Start a game to see the next blocks",0,240,640,18,dim,1);
		return true;
	}
	constexpr float colWidth=640*0.46f, margin=32, center=(colWidth+margin)/2;
	constexpr float unit=(480-2*margin-24)/(1.0f+0.8f+0.65f+0.5f);
	constexpr float sizes[]={1.0f,0.8f,0.65f};
	float y=margin;
	label("NEXT",0,int(y+15),int(2*center),15,dim,1);
	y+=24;
	for (int block=0;block<3;++block) {
		const float size=unit*sizes[block],cell=size/2,gap=std::max(2.0f,cell*0.06f);
		for (int i=0;i<4;++i) {
			const bool light=data.blocks[block*4+i]==1;
			const float x=center-cell+(i%2)*cell, top=y+(i/2)*cell;
			auto tile=[&](float inset,float radius,Color color) {
				const int left=std::lround(x+inset), upper=std::lround(top+inset);
				ui.Rounded(left,upper,std::lround(x+cell-inset)-left,std::lround(top+cell-inset)-upper,std::lround(radius),color);
			};
			tile(gap,cell*0.14f,light ? Color{233,238,242} : Color{242,147,58});
			tile(gap+cell*0.22f,cell*0.084f,light ? Color{201,208,214} : Color{217,118,42});
		}
		y+=size+unit*0.25f;
	}
	struct Stat { const char *label,*metric; int size; };
	constexpr Stat stats[]={{"Score","Score",34},{"High score","Best",20},{"Deleted","Squares",26},{"Time","Time",26}};
	constexpr int left=int(colWidth+margin), width=640-32-left;
	int top=(480-(48+4*28+34+20+26+26))/2;
	for (int i=0;i<4;++i) {
		const auto &stat=stats[i];
		std::string value(MetricText(data,stat.metric));
		if (i<2 && value.find_first_not_of("0123456789")==std::string::npos)
			for (int pos=int(value.size())-3;pos>0;pos-=3) value.insert(pos,",");
		const int baseline = top + 20 + stat.size;
		label(stat.label,left,baseline,width,14,dim,0);
		label(value,left,baseline,width,stat.size,ink,2);
		top+=28+stat.size;
	}
	label(StringFromFormat("Board %u%% full",data.boardFill),left,top+20,width,14,dim,0);
	ui.Rounded(left,top+30,width,18,9,surface);
	ui.Rounded(left,top+30,std::lround(width*data.boardFill/100.0),18,9,
		data.boardFill<50 ? Color{76,195,138} : data.boardFill<75 ? Color{227,163,59} : Color{224,72,72});
	return true;
}

#include "EasypspRpgViews.h"
#include "EasypspInstrumentViews.h"

#include "EasypspCardViews.h"

#include "EasypspDashboard.h"

void Paint(SDL_Surface *surface, const PanelData &data, Game game, std::string_view title, std::string_view edition, std::string_view fps) {
	Canvas ui(surface);
	bool active = true;
	switch (game) {
	case Game::Dashboard: PaintDashboard(ui, title, edition, fps); break;
	case Game::Wipeout: active = PaintRace(ui, data); break;
	case Game::Patapon: case Game::Patapon2: active = PaintDrums(ui, data, game); break;
	case Game::GTA: active = PaintCity(ui, data); break;
	case Game::Lumines: active = PaintLumines(ui, data); break;
	case Game::GT: GtPanel(ui,data); break;
	case Game::Jeanne: active = JeannePanel(ui, data); break;
	case Game::Persona: active = PersonaCards(ui, data); break;
	case Game::Persona3: Analyze(ui,data); break;
	case Game::MGA: MgaPanel(ui,data); break;
	case Game::TagForce: TagPanel(ui,data); break;
	}
	if (!active) {
		ui.Rounded(16, 362, 608, 102, 8, background);
		Text(ui, title, 32, 375, 578, 21, bright);
		Text(ui, edition, 32, 405, 578, 17, muted);
		Text(ui, data.hint, 32, 431, 578, 16, muted);
	}
}
