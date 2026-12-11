// SPDX-License-Identifier: GPL-2.0-or-later
// BananaOS 0.6.0 OF paths are stable even if Linux changes event node numbering.
static bool IsPlusModel() {
	static const bool plus = [] {
		std::ifstream compatible("/proc/device-tree/compatible", std::ios::binary);
		for (std::string value; std::getline(compatible, value, char(0)); )
			if (value == "anbernic,rg-ds-plus") return true;
		return false;
	}();
	return plus;
}

constexpr const char *PhysicalTouchBus(bool plus, bool bottom) {
	if (bottom) return "fe5e0000";
	return plus ? nullptr : "fe5c0000";
}

// The companion is on the physical panel opposite the game.
constexpr const char *PanelTouchBus(bool plus, bool gameOnBottom) {
	return PhysicalTouchBus(plus, !gameOnBottom);
}

class PanelTouchFrames {
	struct Finger { int x = 0, y = 0; bool down = false, reported = false; };
	std::array<Finger, 10> fingers_{};
	int slot_ = 0;
	bool dropping_ = false;
	input_absinfo ax_{}, ay_{};

	static int Scale(int raw, const input_absinfo &axis, int extent) {
		const int bounded = std::clamp(raw, axis.minimum, axis.maximum);
		return (int64_t(bounded) - axis.minimum) * (extent - 1) / (int64_t(axis.maximum) - axis.minimum);
	}

public:
	PanelTouchFrames() = default;
	PanelTouchFrames(input_absinfo x, input_absinfo y) : ax_(x), ay_(y) {}

	// evdev can omit unchanged coordinates, even on the first new contact after open.
	void SyncPosition(int fd) {
		input_absinfo slot{};
		if (ioctl(fd, EVIOCGABS(ABS_MT_SLOT), &slot) == 0) slot_ = slot.value;
		std::array<int, 11> x{ABS_MT_POSITION_X}, y{ABS_MT_POSITION_Y};
		if (ioctl(fd, EVIOCGMTSLOTS(sizeof(x)), x.data()) < 0 ||
			ioctl(fd, EVIOCGMTSLOTS(sizeof(y)), y.data()) < 0) return;
		for (size_t i = 0; i < fingers_.size(); ++i) {
			fingers_[i].x = x[i+1];
			fingers_[i].y = y[i+1];
		}
	}

	bool EndsDroppedFrame(const input_event &ev) const {
		return dropping_ && ev.type == EV_SYN && ev.code == SYN_REPORT;
	}

	template<class Listener> void Cancel(Listener &notify) {
		for (int i = 0; i < int(fingers_.size()); ++i)
			if (fingers_[i].reported) notify(i, false, -1, -1);
		fingers_ = {};
		slot_ = 0;
	}

	template<class Listener> void Feed(const input_event &ev, int width, int height, Listener &notify) {
		if (ev.type == EV_SYN && ev.code == SYN_DROPPED) {
			Cancel(notify);
			dropping_ = true;
			return;
		}
		if (dropping_) {
			if (ev.type == EV_SYN && ev.code == SYN_REPORT) dropping_ = false;
			return;
		}
		if (ev.type == EV_ABS) {
			if (ev.code == ABS_MT_SLOT) slot_ = ev.value;
			if (slot_ < 0 || slot_ >= int(fingers_.size())) return;
			auto &f = fingers_[slot_];
			if (ev.code == ABS_MT_TRACKING_ID) f.down = ev.value >= 0;
			if (ev.code == ABS_MT_POSITION_X) f.x = ev.value;
			if (ev.code == ABS_MT_POSITION_Y) f.y = ev.value;
		}
		if (ev.type != EV_SYN || ev.code != SYN_REPORT) return;
		for (int i = 0; i < int(fingers_.size()); ++i) {
			auto &f = fingers_[i];
			if (!f.down && !f.reported) continue;
			notify(i, f.down, Scale(f.x, ax_, width), Scale(f.y, ay_, height));
			f.reported = f.down;
		}
	}
};

class PanelTouch {
	PanelTouchFrames frames_;
	int fd_ = -1;
	double retry_ = 0;
public:
	~PanelTouch(){Close();}
	void Close(){
		if(fd_>=0){ioctl(fd_,EVIOCGRAB,0);close(fd_);}
		fd_=-1; frames_={}; retry_=0;
	}
	void OpenBus(const char *bus, double now){
		if (!bus || fd_>=0 || now<retry_) return;
		retry_=now+3;
		for(int n=0;n<64;++n){
			const std::string ev="event"+std::to_string(n);
			char sys[PATH_MAX];
			if(!realpath(("/sys/class/input/"+ev+"/device").c_str(),sys) || !strstr(sys,bus))continue;
			int fd=open(("/dev/input/"+ev).c_str(),O_RDONLY|O_NONBLOCK|O_CLOEXEC);
			if(fd<0)continue;
			char name[128]{};
			input_absinfo ax{}, ay{};
			if(ioctl(fd,EVIOCGNAME(sizeof(name)),name)<0 || !strstr(name,"Goodix") ||
				ioctl(fd,EVIOCGABS(ABS_MT_POSITION_X),&ax)<0 || ioctl(fd,EVIOCGABS(ABS_MT_POSITION_Y),&ay)<0 ||
				ax.maximum<=ax.minimum || ay.maximum<=ay.minimum || ioctl(fd,EVIOCGRAB,1)<0){close(fd);continue;}
			frames_ = PanelTouchFrames(ax, ay);
			frames_.SyncPosition(fd);
			fd_=fd;return;
		}
	}
	template<class Listener> void Poll(Listener notify, int width=640, int height=480){
		if(fd_<0 || width<=0 || height<=0)return;
		input_event ev;
		while(true){
			auto count=read(fd_,&ev,sizeof(ev));
			if(count!=sizeof(ev)){
				if(count<0 && errno==EINTR) continue;
				if(count==0 || (count<0 && errno!=EAGAIN)){frames_.Cancel(notify);Close();}
				break;
			}
			if (frames_.EndsDroppedFrame(ev)) frames_.SyncPosition(fd_);
			frames_.Feed(ev, width, height, notify);
		}
	}
};

// PPSSPP receives one DOWN, changed positions, and one UP per contact.
class MenuContacts {
	struct Contact { bool down = false; int x = 0, y = 0; };
	std::array<Contact, 10> contacts_{};
public:
	template<class Send> void Update(int slot, bool down, int x, int y, double now, Send send) {
		auto &previous = contacts_[slot];
		if (!previous.down && !down) return;
		if (previous.down && down && previous.x == x && previous.y == y) return;
		TouchInput touch{};
		touch.id = slot;
		touch.timestamp = now;
		touch.flags = down ? (previous.down ? TouchInputFlags::MOVE : TouchInputFlags::DOWN) : TouchInputFlags::UP;
		if (x < 0 || y < 0) {
			touch.flags = TouchInputFlags::UP | TouchInputFlags::CANCEL;
			x = previous.x;
			y = previous.y;
		}
		touch.x = float(x);
		touch.y = float(y);
		previous = {down, x, y};
		send(touch);
	}
	template<class Send> void Cancel(double now, Send send) {
		for (int slot = 0; slot < int(contacts_.size()); ++slot)
			if (contacts_[slot].down) Update(slot, false, -1, -1, now, send);
	}
};
