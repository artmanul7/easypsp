// SPDX-License-Identifier: GPL-2.0-or-later
static PanelTouch secondaryTouch;
static DashboardGesture dashboardGesture;
static bool holdFast=false;
static bool dashboardVisible=false,drumsVisible=false,cityVisible=false;
static bool jeanneVisible=false,gtVisible=false,mgaVisible=false,gtMapPressed=false,gtStylePressed=false;
static std::array<unsigned,10> drumFingers{};
static unsigned HeldDrums() {
	unsigned mask=0;for(auto finger:drumFingers)mask|=finger;
	return mask;
}
static constexpr unsigned drumKeys[]={CTRL_SQUARE,CTRL_CIRCLE,CTRL_TRIANGLE,CTRL_CROSS};
static bool styleHeld=false;
static void DrumTap(int slot,bool down,int x,int y) {
	const bool style = s.drumArt.atlas && x>=DrumStyleButtonLeft() && x<628 && y>=432 && y<468;
	if (slot==0 && style && !down && styleHeld) s.useDrumArt=!s.useDrumArt;
	if (slot==0) styleHeld=down && style;
	unsigned key=0;float best=drumRadius*1.4f;
	if (down && !style) for(int i=0;i<4;++i){
		float dist=std::hypot(x-drumCenters[i].first,y-drumCenters[i].second);
		if (dist<best){key=drumKeys[i];best=dist;}
	}
	unsigned old=HeldDrums();
	drumFingers[slot]=key;
	unsigned current=HeldDrums();
	if (old & ~current) g_controlMapper.PSPKey(DEVICE_ID_TOUCH,old & ~current,KeyInputFlags::UP);
	if (current & ~old) g_controlMapper.PSPKey(DEVICE_ID_TOUCH,current & ~old,KeyInputFlags::DOWN);
}
static void StopDashboardInput() {
	unsigned mask=HeldDrums();
	if(mask)g_controlMapper.PSPKey(DEVICE_ID_TOUCH,mask,KeyInputFlags::UP);
	drumFingers={};styleHeld=false;drumsVisible=false;cityVisible=false;mapCamera.down={};mapCamera.button=-1;
	if (holdFast) g_controlMapper.PSPKey(DEVICE_ID_TOUCH,VIRTKEY_FASTFORWARD,KeyInputFlags::UP);
	jeanneVisible=false;jeanneScroll.side=-1;gtVisible=false;gtMapPressed=false;gtStylePressed=false;
	mgaVisible=false;mgaSelection.Release();mgaSelection.down=false;mgaSelection.target=-1;
	holdFast=false;
	dashboardGesture.Reset();
	dashboard.pressed=0;
	dashboardVisible=false;
	secondaryTouch.Close();
}
static void DashboardTap(bool down,int x,int y) {
	const int key=dashboardGesture.Update(down,x,y,dashboard.playing);
	dashboard.pressed=dashboardGesture.pressed;
	if (key) {
		if(key==VIRTKEY_FASTFORWARD){
			holdFast=!holdFast;
			g_controlMapper.PSPKey(DEVICE_ID_TOUCH,key,holdFast ? KeyInputFlags::DOWN : KeyInputFlags::UP);
		} else {
			g_controlMapper.PSPKey(DEVICE_ID_TOUCH,key,KeyInputFlags::DOWN);
			g_controlMapper.PSPKey(DEVICE_ID_TOUCH,key,KeyInputFlags::UP);
		}
		if(key==VIRTKEY_SAVE_STATE){ dashboard.nextSlot=time_now_d()+1; dashboard.rescanSlots=true; }
	}
}
static void UpdateDashboard(bool game,const std::string &id,float fps,float vps,double now) {
	auto &d=dashboard;
	d.playing=game;
	const bool menuPaused = game && GetUIState() == UISTATE_PAUSEMENU && !ShouldRunBehind();
	d.paused = game && (menuPaused || coreState == CORE_STEPPING_CPU);
	if(now>=d.nextClock){
		d.nextClock=now+5;
		auto t=std::time(nullptr); struct tm local{}; localtime_r(&t,&local);
		char clock[16]{}; strftime(clock,sizeof(clock),"%H:%M",&local);
		d.clock=clock;
		for(const char *battery : {"battery","rk817-battery","rk818-battery","BAT0"}) {
			std::string base="/sys/class/power_supply/"+std::string(battery)+"/";
			int percent;
			if(std::ifstream(base+"capacity")>>percent && percent>=0 && percent<=100){
				d.clock+=StringFromFormat("  %d%%",percent);
				std::string status;std::ifstream(base+"status")>>status;
				if(status=="Charging")d.clock+=" +";
				break;
			}
		}
	}
	if(!game)return;
	int speed=std::isfinite(vps) ? std::lround(vps*100.0f/59.94f) : 0;
	d.warning=speed<97;
	d.speed=StringFromFormat("%.0f FPS В· %d%%",std::isfinite(fps)?fps:0,speed);
	d.subtitle=id+(id.empty()?"":" В· ")+std::to_string(int((now-d.started)/60))+" min";
	if(menuPaused)d.subtitle+=" В· Paused";
	else if(Core_IsStepping())d.subtitle+=" В· Frozen";
	d.fast=holdFast || PSP_CoreParameter().fastForward;
	const int slot=SaveState::GetCurrentSlot();
	if(slot!=d.cachedSlot || now>=d.nextSlot){
		d.cachedSlot=slot; d.nextSlot=now+4;
		const std::string prefix=SaveState::GetGamePrefix(g_paramSFO);
		if (d.rescanSlots) {
			SaveState::Rescan(prefix);
			d.rescanSlots=false;
		}
		d.slot=StringFromFormat("Slot %d",slot+1);
		d.date=SaveState::HasSaveInSlot(prefix,slot) ? SaveState::GetSlotDateAsString(prefix,slot) : "empty";
	}
	if(d.iconInfo && d.iconInfo->icon.dataLoaded){
		std::string bytes;
		{std::lock_guard<std::mutex> lock(d.iconInfo->lock);bytes=d.iconInfo->icon.data;}
		d.iconInfo.reset();
		unsigned char *rgba=nullptr; int width=0,height=0;
		if(pngLoadPtr(reinterpret_cast<const unsigned char*>(bytes.data()),bytes.size(),&width,&height,&rgba,1024,1024)==1){
			auto *tmp=SDL_CreateSurfaceFrom(width,height,SDL_PIXELFORMAT_RGBA32,rgba,width*4);
			if(tmp){d.icon.reset(SDL_DuplicateSurface(tmp));SDL_DestroySurface(tmp);}
			free(rgba);
		}
	}
}
