// SPDX-License-Identifier: GPL-2.0-or-later
// Included by EasypspDrm.h, inside easypsp_drm. Both panels share the DRM master.

struct AuxFrame {
	uint32_t handle = 0;
	uint32_t fb = 0;
	uint32_t pitch = 0;
	size_t bytes = 0;
	void *pixels = MAP_FAILED;
};

struct AuxPanel {
	uint32_t connector = 0;
	uint32_t crtc = 0;
	drmModeModeInfo mode{};
	drmModeCrtc saved{};
	std::array<AuxFrame, 2> frames;
	std::atomic<bool> pending{false};
	bool wasSet = false;
	bool available = false;
	bool attempted = false;
	bool lit = false;
	int visible = -1;
	int submitted = -1;
};

static AuxPanel aux;

static void auxPower(bool on) {
	const char *backlight = S.screen == 1 ? "backlight1" : "backlight0";
	std::string path = std::string("/sys/class/backlight/") + backlight + "/bl_power";
	int fd = open(path.c_str(), O_WRONLY | O_CLOEXEC);
	if (fd >= 0) {
		const char value = on ? '0' : '4';
		if (write(fd, &value, 1) == 1) aux.lit = on;
		close(fd);
	}
}

static void auxClose() {
	if (!aux.attempted) return;
	auxPower(false);
	for (int i = 0; aux.pending.load() && i < 6; ++i) drainEvents(40, false, &aux.pending);
	if (aux.wasSet) {
		auto set = fn<int(*)(int, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t *, int, drmModeModeInfo *)>("drmModeSetCrtc");
		if (aux.saved.mode_valid && aux.saved.buffer_id) {
			if (set(S.fd, aux.crtc, aux.saved.buffer_id, aux.saved.x, aux.saved.y, &aux.connector, 1, &aux.saved.mode))
				set(S.fd, aux.crtc, 0, 0, 0, nullptr, 0, nullptr);
		} else {
			set(S.fd, aux.crtc, 0, 0, 0, nullptr, 0, nullptr);
		}
	}
	auto rm = fn<int(*)(int, uint32_t)>("drmModeRmFB");
	for (AuxFrame &frame : aux.frames) {
		if (frame.pixels != MAP_FAILED) munmap(frame.pixels, frame.bytes);
		if (frame.fb && rm) rm(S.fd, frame.fb);
		if (frame.handle) {
			drm_mode_destroy_dumb destroy{};
			destroy.handle = frame.handle;
			ioctl(S.fd, DRM_IOCTL_MODE_DESTROY_DUMB, &destroy);
		}
		frame = {};
	}
	aux.pending.store(false);
	aux.attempted = aux.available = aux.wasSet = aux.lit = false;
	aux.visible = aux.submitted = -1;
	aux.connector = aux.crtc = 0;
	aux.saved = {};
}

static bool auxOpen() {
	if (aux.attempted) return aux.available;
	aux.attempted = true;
	auto getRes = fn<drmModeRes *(*)(int)>("drmModeGetResources");
	auto freeRes = fn<void(*)(drmModeRes *)>("drmModeFreeResources");
	auto getCon = fn<drmModeConnector *(*)(int, uint32_t)>("drmModeGetConnector");
	auto freeCon = fn<void(*)(drmModeConnector *)>("drmModeFreeConnector");
	auto getEnc = fn<drmModeEncoder *(*)(int, uint32_t)>("drmModeGetEncoder");
	auto freeEnc = fn<void(*)(drmModeEncoder *)>("drmModeFreeEncoder");
	auto getCrtc = fn<drmModeCrtc *(*)(int, uint32_t)>("drmModeGetCrtc");
	auto freeCrtc = fn<void(*)(drmModeCrtc *)>("drmModeFreeCrtc");
	auto add = fn<decltype(&drmModeAddFB2)>("drmModeAddFB2");
	if (!getRes || !freeRes || !getCon || !freeCon || !getEnc || !freeEnc || !getCrtc || !freeCrtc || !add) return false;
	drmModeRes *resources = getRes(S.fd);
	if (!resources) return false;
	const unsigned want = S.screen == 1 ? 2 : 1;
	for (int i = 0; i < resources->count_connectors && !aux.crtc; ++i) {
		drmModeConnector *connector = getCon(S.fd, resources->connectors[i]);
		if (!connector) continue;
		if (connector->connector_type == DRM_MODE_CONNECTOR_DSI && connector->connector_type_id == want &&
			connector->connection == DRM_MODE_CONNECTED && connector->count_modes) {
			for (int j = -1; j < connector->count_encoders && !aux.crtc; ++j) {
				const uint32_t id = j < 0 ? connector->encoder_id : connector->encoders[j];
				drmModeEncoder *encoder = id ? getEnc(S.fd, id) : nullptr;
				if (!encoder) continue;
				if (encoder->crtc_id && encoder->crtc_id != S.crtc) aux.crtc = encoder->crtc_id;
				for (int c = 0; c < resources->count_crtcs && c < 32 && !aux.crtc; ++c) {
					if ((encoder->possible_crtcs & (1u << c)) && resources->crtcs[c] != S.crtc)
						aux.crtc = resources->crtcs[c];
				}
				freeEnc(encoder);
			}
			aux.connector = connector->connector_id;
			aux.mode = connector->modes[0];
			for (int j = 0; j < connector->count_modes; ++j) {
				if (connector->modes[j].type & DRM_MODE_TYPE_PREFERRED) {
					aux.mode = connector->modes[j];
					break;
				}
			}
		}
		freeCon(connector);
	}
	freeRes(resources);
	if (!aux.connector || !aux.crtc || !aux.mode.hdisplay || !aux.mode.vdisplay) {
		fprintf(stderr, "EASYPSP_DUO DSI-%u has no independent CRTC\n", want);
		return false;
	}
	if (auto *old = getCrtc(S.fd, aux.crtc)) {
		aux.saved = *old;
		freeCrtc(old);
	}
	for (auto &frame : aux.frames) {
		drm_mode_create_dumb create{};
		create.width = aux.mode.hdisplay;
		create.height = aux.mode.vdisplay;
		create.bpp = 32;
		if (ioctl(S.fd, DRM_IOCTL_MODE_CREATE_DUMB, &create)) return false;
		frame.handle = create.handle;
		frame.pitch = create.pitch;
		frame.bytes = create.size;
		uint32_t handles[4]{frame.handle}, pitches[4]{frame.pitch}, offsets[4]{};
		if (add(S.fd, create.width, create.height, DRM_FORMAT_XRGB8888, handles, pitches, offsets, &frame.fb, 0)) return false;
		drm_mode_map_dumb map{};
		map.handle = frame.handle;
		if (ioctl(S.fd, DRM_IOCTL_MODE_MAP_DUMB, &map)) return false;
		frame.pixels = mmap(nullptr, frame.bytes, PROT_READ | PROT_WRITE, MAP_SHARED, S.fd, map.offset);
		if (frame.pixels == MAP_FAILED) return false;
	}
	aux.available = true;
	fprintf(stderr, "EASYPSP_DUO panel DSI-%u %ux%u CRTC %u\n", want, aux.mode.hdisplay, aux.mode.vdisplay, aux.crtc);
	return true;
}

