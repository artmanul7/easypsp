// SPDX-License-Identifier: GPL-2.0-or-later
// Native port of DashboardMod and DuoUi, mkaflowski/PPSSPP-Duo.
struct DashboardCell {
	int x, y, w, h, key;
	const char *label;
	bool contains(int px,int py) const { return px >= x && px < x+w && py >= y && py < y+h; }
};
constexpr DashboardCell dashboardCells[] = {
    {12,86,140,94,VIRTKEY_PAUSE_NO_MENU,"PAUSE"},
    {12,190,140,94,VIRTKEY_FASTFORWARD,"FAST FWD"},
    {12,294,140,94,VIRTKEY_MUTE_TOGGLE,"MUTE"},
    {488,86,140,94,VIRTKEY_SAVE_STATE,"SAVE"},
    {488,190,70,94,VIRTKEY_PREVIOUS_SLOT,""},
    {558,190,70,94,VIRTKEY_NEXT_SLOT,""},
    {488,294,140,94,VIRTKEY_LOAD_STATE,"LOAD"},
    {164,308,151,80,VIRTKEY_SPEED_TOGGLE,"ALT SPEED"},
    {325,308,151,80,VIRTKEY_REWIND,"REWIND"},
    {12,401,302,65,VIRTKEY_PAUSE,"MENU"},
    {326,401,302,65,VIRTKEY_SCREENSHOT,"SCREENSHOT"},
};
struct Dashboard {
	bool playing=false, paused=false, fast=false, warning=false, rescanSlots=true;
	int pressed=0;
	std::string subtitle, speed, clock, slot, date, battery, fps, notice;
	bool charging=false;
	double until=0;
	int confirm=0, confirmSlot=-1;
	std::shared_ptr<SlotAction> request;
	void ClearNotice() {
		confirm=0;
		confirmSlot=-1;
		notice.clear();
		until=0;
	}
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

namespace dash {
#include "EasypspClassicArt.h"
using namespace easypsp_classic;
using Frame = std::array<unsigned,640*480>;
static Frame baseLayer, canvas;
static Palette p;
static unsigned pressedInk;
static void box(int x,int y,int w,int h,unsigned c){
 if(x<0||y<0||x+w>640||y+h>480)return;
 for(int j=y;j<y+h;j++)std::fill_n(canvas.data()+j*640+x,w,c|0xff000000);
}
static unsigned blendRgb(unsigned base,unsigned fill,float t){
 unsigned rgb=0;
 for(int shift:{0,8,16})
  rgb|=unsigned((base>>shift&255)*(1-t)+(fill>>shift&255)*t+.5f)<<shift;
 return rgb;
}
static void roundedFill(int x,int y,int w,int h,int radius,unsigned color,bool highlight=false){
 for(int j=0;j<h;j++)for(int i=0;i<w;i++){
  int dx=std::max(0,radius-1-std::min(i,w-1-i));
  int dy=std::max(0,radius-1-std::min(j,h-1-j));
  float coverage=(dx&&dy)?std::clamp(radius-.5f-std::sqrt(float(dx*dx+dy*dy)),0.f,1.f):1.f;
  if(coverage<=0)continue;
  auto &v=canvas[(y+j)*640+x+i];
  auto rgb=v&0xffffff;
  unsigned fill=highlight && (rgb==p[6]||rgb==p[7])?pressedInk:color;
  v=0xff000000|(coverage==1?fill:blendRgb(rgb,fill,coverage));
 }
}
static void insetButton(int x,int y,int w,int h){
 roundedFill(x+7,y+7,w-14,h-14,10,p[7],true);
}
static void text(int x,int y,const std::string& value,int size,unsigned ink){
 x-=(6*(int)value.size()-1)*size/2;
 y-=7*size/2;
 for(unsigned char c:value){
  auto g=glyph(c);
  for(int i=0;i<5;i++)for(int j=0;j<7;j++)
   if(g[i]&(1<<j))box(x+i*size,y+j*size,size,size,ink);
  x+=6*size;
 }
}

static void Draw(Canvas &ui, const Dashboard &d, std::string_view title) {
    const auto &theme = CurrentPalette();
    if (p != theme) {
        p = theme;
        pressedInk = contrast(p[7]);
        auto dst = baseLayer.begin();
        for (auto run : kDashboardRuns)
            dst = std::fill_n(dst, run & 4095, p[run >> 12] | 0xff000000);
    }
    canvas = baseLayer;
    const bool nativeTitle = title.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 :.%/-") != std::string_view::npos;
    if (!nativeTitle) {
        std::string name(title.substr(0,22));
        if (title.size()>22) name.replace(19,3,"...");
        for (char &c : name) c = std::toupper((unsigned char)c);
        int scale = name.size()<=15 ? 3 : 2;
        if (!name.empty()) text(79+(int(name.size())*6-1)*scale/2,40,name,scale,p[6]);
    }
    if (d.paused) text(404,40,"PAUSED",2,p[7]);
    else if (d.playing) {
        text(404,34,d.fps,2,p[7]);
        text(404,51,d.speed,1,p[6]);
    }
    text(501,40,d.clock,2,p[6]);
    text(d.charging?576:582,39,d.battery,1,p[6]);
    if (d.battery!="--") {
        box(560,46,44,2,p[3]);
        box(560,46,44*atoi(d.battery.c_str())/100,2,p[7]);
    }
    if (d.charging) {
        for(int i=0;i<6;i++) box(596-i,33+i,4+i,1,p[7]);
        for(int i=0;i<6;i++) box(594,39+i,8-i,1,p[7]);
    }
    if (d.notice.empty()) {
        text(320,107,d.playing?d.subtitle:"SELECT A GAME",2,p[7]);
    } else {
        roundedFill(207,94,226,26,8,p[7]);
        text(320,107,d.notice,2,pressedInk);
    }
    if (!d.icon) {
        for(int y=0;y<21;++y) for(int x=0;x<48;++x)
            if(kManul[y*48+x]=='#') box(176+x*6,121+y*6,6,6,p[6]);
        text(320,267,"EASYPSP",2,p[6]);
    }
    if (d.paused) {
        box(66,98,33,36,p[2]);
        for(int y=-11;y<=11;y++) box(75,117+y,18-abs(y)*3/2,1,p[6]);
    }
    for (const auto &cell : dashboardCells) {
        bool active = cell.key==d.pressed || cell.key==d.confirm;
        std::string caption = cell.label;
        if (cell.key==VIRTKEY_PAUSE_NO_MENU && d.paused) { caption="RESUME"; active=true; }
        if (cell.key==VIRTKEY_FASTFORWARD && d.fast) active=true;
        if (cell.key==VIRTKEY_MUTE_TOGGLE && !g_Config.bEnableSound) { caption="UNMUTE"; active=true; }
        if (cell.key==VIRTKEY_SPEED_TOGGLE && d.playing && PSP_CoreParameter().fpsLimit!=FPSLimit::NORMAL) active=true;
        if (cell.key==d.confirm) caption="TAP AGAIN";
        if (cell.w==140) text(cell.x+70,cell.y+66,caption,2,p[6]);
        if (active && d.playing) insetButton(cell.x,cell.y,cell.w,cell.h);
    }
    text(558,234,d.playing?d.slot:"SLOT -",2,p[6]);
    if(d.playing) text(558,258,d.date,d.date=="EMPTY"?2:1,p[5]);
    SurfacePtr layer(SDL_CreateSurfaceFrom(640,480,SDL_PIXELFORMAT_XRGB8888,canvas.data(),640*4),SDL_DestroySurface);
    if (layer) ui.DashboardLayer(layer.get());
    if (nativeTitle) ui.DrawText(Font(19,true),title,79,27,269,Rgb(p[6]),0);
    if(d.icon) {
        float factor=std::min(288.f/d.icon->w,160.f/d.icon->h);
        int w=std::max(1,int(d.icon->w*factor)), h=std::max(1,int(d.icon->h*factor));
        ui.Blit(d.icon.get(),{0,0,d.icon->w,d.icon->h},320-w/2,204-h/2,w,h);
    }
}
} // namespace dash

void PaintDashboard(Canvas &ui,std::string_view title,std::string_view,std::string_view) {
    dash::Draw(ui,dashboard,title);
}
