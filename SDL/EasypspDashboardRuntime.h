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
static bool styleHeld=false,changeDrumStyle=false;
static void DrumTap(int slot,bool down,int x,int y) {
	const bool style = s.drumArt.atlas && x>=DrumStyleButtonLeft() && x<628 && y>=432 && y<468;
	if (slot==0 && style && !down && styleHeld) changeDrumStyle=!changeDrumStyle;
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
static void SetDashboardFast(bool active) {
	if (active == holdFast) return;
	holdFast = active;
	g_controlMapper.PSPKey(DEVICE_ID_TOUCH, VIRTKEY_FASTFORWARD,
		active ? KeyInputFlags::DOWN : KeyInputFlags::UP);
}
static void StopDashboardInput() {
	unsigned mask=HeldDrums();
	if(mask)g_controlMapper.PSPKey(DEVICE_ID_TOUCH,mask,KeyInputFlags::UP);
	drumFingers={};styleHeld=false;changeDrumStyle=false;drumsVisible=false;cityVisible=false;mapCamera.down={};mapCamera.button=-1;
	SetDashboardFast(false);
	jeanneVisible=false;jeanneScroll.side=-1;gtVisible=false;gtMapPressed=false;gtStylePressed=false;
	mgaVisible=false;mgaSelection.Release();mgaSelection.down=false;mgaSelection.target=-1;
	dashboardGesture.Reset();
	dashboard.pressed=0;
	dashboardVisible=false;
	dashboard.ClearNotice();
	dashboard.request.reset();
	secondaryTouch.Close();
}
static bool PrepareSlotAction(int key) {
	auto &d = dashboard;
	if (d.request && (d.request->result == SlotAction::Result::Pending || d.request->result == SlotAction::Result::Queued)) return false;
	d.request.reset();
	const int slot = SaveState::GetCurrentSlot();
	const bool saving = key == VIRTKEY_SAVE_STATE;
	const auto prefix = SaveState::GetGamePrefix(g_paramSFO);
	const double now = time_now_d();
	const std::string number = std::to_string(slot+1);
	SaveState::Rescan(prefix);
	const bool occupied = SaveState::HasSaveInSlot(prefix,slot);
	if (!occupied && !saving) {
		d.ClearNotice();
		d.notice = "SLOT " + number + " EMPTY";
		d.until = now + 2.4;
		return false;
	}
	if (occupied && (d.confirm!=key || d.confirmSlot!=slot || now>=d.until)) {
		d.confirm = key;
		d.confirmSlot = slot;
		d.notice = (saving ? "REPLACE SLOT " : "LOAD SLOT ") + number;
		d.until = now + 2.4;
		return false;
	}
	d.ClearNotice();
	d.request = std::make_shared<SlotAction>();
	d.request->slot = slot;
	d.request->saving = saving;
	panelRequest = d.request;
	return true;
}

static void PollSlotAction(double now) {
	auto &d = dashboard;
	if (now>=d.until || (d.confirm && d.confirmSlot!=SaveState::GetCurrentSlot())) d.ClearNotice();
	if (!d.request) return;
	const auto result = d.request->result.load();
	if (result==SlotAction::Result::Pending || result==SlotAction::Result::Queued) return;
	if (d.request->slot == SaveState::GetCurrentSlot()) {
		std::string action = d.request->saving ? "SAVE" : "LOAD";
		if (result==SlotAction::Result::Done)
			d.notice = "SLOT "+std::to_string(d.request->slot+1)+" "+(d.request->saving ? "SAVED" : "LOADED");
		else d.notice = action + (result==SlotAction::Result::Blocked ? " BLOCKED" : " FAILED");
		d.until = now+2.4;
	}
	d.request.reset();
	d.nextSlot=0;
	d.rescanSlots=true;
}

static void DashboardTap(bool down,int x,int y) {
	const int key=dashboardGesture.Update(down,x,y,dashboard.playing);
	dashboard.pressed=dashboardGesture.pressed;
	if (key==VIRTKEY_SAVE_STATE || key==VIRTKEY_LOAD_STATE) {
		if (!PrepareSlotAction(key)) return;
	} else if (key) {
		dashboard.ClearNotice();
	}
	if (key == VIRTKEY_REWIND && g_Config.iRewindSnapshotInterval <= 0) {
		dashboard.notice = "SETTINGS > GENERAL";
		dashboard.until = time_now_d() + 4.0;
		g_OSD.Show(OSDType::MESSAGE_INFO,
			"To enable Rewind, set a snapshot interval in\nSettings > General > Rewind Snapshot Interval.",
			4.0, "norewind");
		return;
	}
	const bool allowFast = GetUIState() == UISTATE_INGAME && !Core_IsStepping();
	if (g_Config.iEasypspFastFwd == 1) {
		SetDashboardFast(allowFast && dashboard.pressed == VIRTKEY_FASTFORWARD);
	} else if (key == VIRTKEY_FASTFORWARD) {
		SetDashboardFast(allowFast && !holdFast);
	}
	if (key && key != VIRTKEY_FASTFORWARD) {
		g_controlMapper.PSPKey(DEVICE_ID_TOUCH, key, KeyInputFlags::DOWN);
		g_controlMapper.PSPKey(DEVICE_ID_TOUCH, key, KeyInputFlags::UP);
		panelRequest.reset();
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
		d.battery="--";
		d.charging=false;
		for(const char *battery : {"battery","rk817-battery","rk818-battery","BAT0"}) {
			std::string base="/sys/class/power_supply/"+std::string(battery)+"/";
			int percent;
			if(std::ifstream(base+"capacity")>>percent && percent>=0 && percent<=100){
				d.battery=StringFromFormat("%d%%",percent);
				std::string status;std::ifstream(base+"status")>>status;
				d.charging = status=="Charging";
				break;
			}
		}
	}
	if(!game)return;
	int speed=std::isfinite(vps) ? std::lround(vps*100.0f/59.94f) : 0;
	d.warning=speed<97;
	d.speed=StringFromFormat("%d%%",std::clamp(speed,0,9999));
	d.fps=StringFromFormat("%.0f FPS",std::isfinite(fps)?std::clamp(fps,0.f,999.f):0.f);
	d.subtitle=(id.empty() ? "" : id.substr(0,12)+" / ")+std::to_string(int((now-d.started)/60))+" MIN";
	PollSlotAction(now);
	d.fast=PSP_CoreParameter().fastForward;
	const int slot=SaveState::GetCurrentSlot();
	if(slot!=d.cachedSlot || now>=d.nextSlot){
		d.cachedSlot=slot; d.nextSlot=now+4;
		const std::string prefix=SaveState::GetGamePrefix(g_paramSFO);
		if (d.rescanSlots) {
			SaveState::Rescan(prefix);
			d.rescanSlots=false;
		}
		d.slot=StringFromFormat("SLOT %d",slot+1);
		d.date=SaveState::HasSaveInSlot(prefix,slot) ? SaveState::GetSlotDateAsString(prefix,slot) : "EMPTY";
		if (d.date.size() == 19) {
			const auto day = d.date.substr(4,1)=="-" ? d.date.substr(5,5) : d.date.substr(0,5);
			d.date = day + d.date.substr(10,6);
			d.date[2] = '/';
		}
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
