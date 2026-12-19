// SPDX-License-Identifier: GPL-2.0-or-later
// Included next to the SDL renderer. One producer, one painter, no frame queue.
// The producer samples PSP data and loads disc assets. Until it consumes the
// result it cannot reuse the panel, art, camera, scroll state or raster cache.
// Only the producer accesses DRM, PSP memory and the input devices.
class CompanionPainter {
public:
	~CompanionPainter() { Stop(); }
	bool Pending() const { return pending_; }
	bool Ready() const { return ready_.load(std::memory_order_acquire); }
	bool SizeChanged(int w, int h) const {
		return buffer_ && (buffer_->w != w || buffer_->h != h);
	}

	bool Queue(int w, int h, Game view, const std::string &title, std::string edition, std::string speed) {
		if (disabled_ || pending_ || w <= 0 || h <= 0 || w > 1024 || h > 768)
			return false;
		if (!buffer_) {
			// A single private 32-bit surface costs 1.17 MiB (DS) or 3 MiB (Plus).
			// Keep the direct renderer available under memory pressure.
			if (EasypspMemory::Available() < 128 * EasypspMemory::MiB) {
				disabled_ = true;
				return false;
			}
			buffer_.reset(SDL_CreateSurface(w, h, SDL_PIXELFORMAT_XRGB8888));
			if (!buffer_ || pthread_create(&thread_, nullptr, Entry, this) != 0) {
				buffer_.reset();
				disabled_ = true;
				return false;
			}
			started_ = true;
		}
		{
			std::lock_guard<std::mutex> lock(mutex_);
			view_ = view;
			title_ = title;
			edition_ = std::move(edition);
			speed_ = std::move(speed);
			queued_ = pending_ = true;
		}
		wake_.notify_one();
		return true;
	}

	bool CopyTo(const EasypspAuxSurface &dest) {
		if (!Ready() || SizeChanged(dest.width, dest.height) || dest.pitch < dest.width * 4)
			return false;
		// Blend on ordinary cached RAM. Write the scanout buffer once, never read it.
		const auto *src = static_cast<const uint8_t *>(buffer_->pixels);
		auto *out = static_cast<uint8_t *>(dest.pixels);
		for (int y = 0; y < dest.height; ++y)
			std::memcpy(out + y * dest.pitch, src + y * buffer_->pitch, dest.width * 4);
		pending_ = false;
		ready_.store(false, std::memory_order_relaxed);
		return true;
	}

	void Stop() {
		disabled_ = false;
		if (!started_) return;
		{
			std::lock_guard<std::mutex> lock(mutex_);
			stop_ = true;
		}
		wake_.notify_one();
		pthread_join(thread_, nullptr);
		buffer_.reset();
		started_ = pending_ = queued_ = stop_ = false;
		ready_.store(false, std::memory_order_relaxed);
	}

private:
	static void *Entry(void *arg) {
		auto &self = *static_cast<CompanionPainter *>(arg);
		pthread_setname_np(pthread_self(), "EasyPSP-Duo");
		std::map<int, TTF_Font *> localFonts;
		painterFonts = &localFonts;
		self.Run();
		panelRaster.clear();
		for (auto &entry : localFonts)
			if (entry.second) TTF_CloseFont(entry.second);
		painterFonts = nullptr;
		return nullptr;
	}

	void Run() {
		for (;;) {
			{
				std::unique_lock<std::mutex> lock(mutex_);
				wake_.wait(lock, [this] { return queued_ || stop_; });
				if (stop_) return;
				queued_ = false;
			}
			Paint(buffer_.get(), s.game.panel, view_, title_, edition_, speed_);
			ready_.store(true, std::memory_order_release);
		}
	}

	pthread_t thread_{};
	std::mutex mutex_;
	std::condition_variable wake_;
	bool started_ = false, disabled_ = false, pending_ = false;
	bool queued_ = false, stop_ = false;
	std::atomic<bool> ready_{false};
	SurfacePtr buffer_{nullptr, SDL_DestroySurface};
	Game view_ = Game::Dashboard;
	std::string title_, edition_, speed_;
};

static CompanionPainter companionPainter;
static std::atomic<bool> panelFocusLost{false};

static void VisiblePanel(const Edition *edition) {
	dashboardVisible = !edition;
	jeanneVisible = edition && edition->game == Game::Jeanne;
	gtVisible = edition && edition->game == Game::GT;
	mgaVisible = edition && edition->game == Game::MGA;
	cityVisible = edition && edition->game == Game::GTA;
	drumsVisible = edition && (edition->game == Game::Patapon || edition->game == Game::Patapon2);
}
