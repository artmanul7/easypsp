// SPDX-License-Identifier: GPL-2.0-or-later
// Native port of DashboardMod and DuoUi, mkaflowski/PPSSPP-Duo.
struct DashboardCell {
	int x, y, w, h, key;
	const char *label;
	bool contains(int px,int py) const { return px >= x && px < x+w && py >= y && py < y+h; }
};
constexpr DashboardCell dashboardCells[] = {
	{17,115,172,109,VIRTKEY_SAVE_STATE,"Save state"},{199,115,172,109,VIRTKEY_LOAD_STATE,"Load state"},
	{381,115,52,109,VIRTKEY_PREVIOUS_SLOT,""},{570,115,52,109,VIRTKEY_NEXT_SLOT,""},
	{17,234,195,109,VIRTKEY_FASTFORWARD,"Fast forward"},{222,234,195,109,VIRTKEY_SPEED_TOGGLE,"Alt. speed"},
	{427,234,195,109,VIRTKEY_REWIND,"Rewind"},{17,353,144,110,VIRTKEY_PAUSE,"Menu"},
	{171,353,144,110,VIRTKEY_PAUSE_NO_MENU,"Pause"},{325,353,144,110,VIRTKEY_SCREENSHOT,"Screenshot"},
	{479,353,144,110,VIRTKEY_MUTE_TOGGLE,"Mute"}
};
struct Dashboard {
	bool playing=false, paused=false, fast=false, warning=false, rescanSlots=true;
	int pressed=0;
	std::string title,subtitle,speed,clock,slot,date;
	SurfacePtr icon{nullptr,SDL_DestroySurface};
	std::shared_ptr<GameInfo> iconInfo;
	double started=0, nextSlot=0, nextClock=0;
	int cachedSlot=-1;
};
static Dashboard dashboard;

// A tap starts and ends in the same cell. Sliding off cancels the gesture.
class DashboardGesture {
public:
	int Update(bool down, int x, int y, bool enabled) {
		int hit = 0;
		if (enabled)
			for (const auto &cell : dashboardCells)
				if (cell.contains(x,y)) { hit=cell.key; break; }
		if (down) {
			if (!held_) pressed=hit;
			else if (hit!=pressed) pressed=0;
			held_=true;
			return 0;
		}
		const int activated=held_ && hit==pressed ? hit : 0;
		Reset();
		return activated;
	}
	void Reset() { pressed=0; held_=false; }
	int pressed=0;
private:
	bool held_=false;
};
static constexpr Color dashBackground{13,17,23}, dashSurface{28,36,48}, dashDisabled{21,27,35},
	dashText{230,237,243}, dashDim{139,152,165}, dashDisabledText{74,85,96};

void PaintDashboard(Canvas &ui,std::string_view title,std::string_view edition,std::string_view fps) {
	const auto &d=dashboard;
	ui.Rect(0,0,640,480,dashBackground);
	ui.Rounded(12,12,616,88,14,dashSurface);
	int tx=34;
	if (d.icon) {
		const float scale=std::min(122.0f/d.icon->w,68.0f/d.icon->h);
		const int w=int(d.icon->w*scale), h=int(d.icon->h*scale);
		ui.Blit(d.icon.get(),{0,0,d.icon->w,d.icon->h},22+(122-w)/2,22+(68-h)/2,w,h);
		tx+=122;
	}
	ui.DrawText(Font(19,true), d.playing ? title : "No game running",tx,35,448-tx,dashText);
	Text(ui,d.playing ? d.subtitle : "Pick a game on the main screen",tx,62,448-tx,14,dashDim);
	ui.DrawText(Font(22,true),d.speed,447,32,161,d.warning ? Color{227,163,59} : Color{76,195,138},2);
	Text(ui,d.clock,453,61,155,14,dashDim,2);
	const Color base=d.playing ? dashSurface : dashDisabled;
	const Color ink=d.playing ? dashText : dashDisabledText;
	ui.Rounded(381,115,241,109,14,base);
	for (const auto &c : dashboardCells) {
		bool arrow=c.key==VIRTKEY_PREVIOUS_SLOT || c.key==VIRTKEY_NEXT_SLOT;
		Color box=c.key==d.pressed ? Color{44,58,77} : c.key==VIRTKEY_FASTFORWARD && d.fast ? Color{61,155,233} : base;
		if (!arrow || c.key==d.pressed) ui.Rounded(c.x,c.y,c.w,c.h,14,box);
		if (arrow) {
			float x=c.x+c.w/2, y=c.y+c.h/2, sign=c.key==VIRTKEY_NEXT_SLOT ? 1 : -1;
			ui.Polygon({{x+sign*6,y},{x-sign*5,y-6},{x-sign*5,y+6}},ink);
		} else {
			const char *label = c.key == VIRTKEY_PAUSE_NO_MENU && d.paused ? "Resume" : c.label;
			ui.DrawText(Font(18,true),label,c.x,c.y+(c.h-22)/2,c.w,ink,1);
		}
	}
	Text(ui,d.slot,433,150,137,15,ink,1);
	Text(ui,d.date,433,171,137,15,ink,1);
}
