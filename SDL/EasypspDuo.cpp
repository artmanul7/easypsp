// SPDX-License-Identifier: GPL-2.0-or-later

#include "EasypspDuo.h"
#include "Common/EasypspMemory.h"
#include <atomic>
#include <condition_variable>
#include <cstring>
#include <mutex>
#include <pthread.h>
#include "EasypspPanelBrightness.h"
#include "Common/UI/EasypspKeyboard.h"
#include "Common/UI/PopupScreens.h"
#include "Common/UI/ScreenManager.h"
#include "Common/UI/Context.h"
#include "Common/Render/DrawBuffer.h"
#include "UI/EasypspDuoMode.h"
#include "UI/EasypspDashboardState.h"
#include "Common/UI/EasypspClassic.h"

#include <SDL3/SDL.h>
#include "EasypspMapScale.h"
#include "EasypspMapRotate.h"
#include "EasypspPanelRaster.h"
#include <SDL3_ttf/SDL_ttf.h>
#include <string>
#include <string_view>
#include <map>
#include <limits>
#include <fstream>
#include <ctime>
#include <linux/input.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <limits.h>
#include "Core/ControlMapper.h"
#include "Core/SaveState.h"
#include "UI/EmuScreen.h"
#include "UI/GameInfoCache.h"
#include "Common/Data/Format/PNGLoad.h"

#include "Common/GPU/Vulkan/EasypspDrmApi.h"
#include "Common/System/System.h"
#include "Common/System/Display.h"
#include "Common/System/NativeApp.h"
#include "Common/System/OSD.h"
#include "Common/TimeUtil.h"
#include "Core/Config.h"
#include "Core/Core.h"
#include "Core/ELF/ParamSFO.h"
#include "Core/HW/Display.h"
#include "Core/System.h"
#include "EasypspDuoGames.h"
#include "EasypspDuoArt.h"
#include <zlib.h>

namespace {

using namespace easypsp_duo;

struct Color { uint8_t r, g, b; };
constexpr Color background{15, 19, 26};
constexpr Color card{29, 37, 49};
constexpr Color bright{244, 249, 253};
constexpr Color muted{151, 164, 176};
constexpr Color accent{96, 165, 238};
constexpr Color orange{244, 169, 78};
constexpr Color gold{242, 178, 28};
constexpr Color red{226, 70, 57};
constexpr Color green{121, 206, 155};

struct MapRasterCache {
	SurfacePtr pixels{nullptr, SDL_DestroySurface};
	float cx = 0, cy = 0, scale = 0, angle = 0;
	int width = 0, height = 0;
	bool valid = false;
};

static EasypspPanelRaster panelRaster;

class Canvas {
public:
	explicit Canvas(SDL_Surface *surface) : surface_(surface) {}

	void Rect(int x, int y, int w, int h, Color color) {
		const SDL_Rect box{X(x), Y(y), X(x + w) - X(x), Y(y + h) - Y(y)};
		SDL_FillSurfaceRect(surface_, &box, SDL_MapSurfaceRGB(surface_, color.r, color.g, color.b));
	}

	void DrawText(TTF_Font *font, std::string_view text, int x, int y, int width, Color color, int alignment = 0) {
		if (!font || text.empty() || width <= 0) return;
		SurfacePtr temporary(nullptr, SDL_DestroySurface);
		auto *rendered = panelRaster.label(font, text, {color.r, color.g, color.b, 255}, temporary);
		if (!rendered) return;
		const int maxWidth = X(x + width) - X(x);
		SDL_Rect source{0, 0, std::min(maxWidth, rendered->w), rendered->h};
		SDL_Rect destination{X(x) + (alignment == 2 ? maxWidth - source.w : alignment == 1 ? (maxWidth - source.w) / 2 : 0), Y(y), source.w, source.h};
		SDL_BlitSurface(rendered, &source, surface_, &destination);
	}

	void DashboardLayer(SDL_Surface *layer) {
		SDL_BlitSurfaceScaled(layer, nullptr, surface_, nullptr, SDL_SCALEMODE_NEAREST);
	}

	void Blit(SDL_Surface *from, const SDL_Rect &source, int x, int y, int w, int h) {
		const SDL_Rect dest{X(x), Y(y), X(x + w) - X(x), Y(y + h) - Y(y)};
		if (!panelRaster.sprite(from, source, surface_, dest))
			SDL_BlitSurfaceScaled(from, &source, surface_, &dest, SDL_SCALEMODE_LINEAR);
	}

	void Ring(float cx,float cy,float radius,int stroke,Color color) {
		const int steps=std::max(16,int(radius*4));
		float x=cx+radius,y=cy;
		for(int i=1;i<=steps;++i) {
			float a=i*6.2831853f/steps, nx=cx+radius*std::cos(a),ny=cy+radius*std::sin(a);
			Line(std::lround(x),std::lround(y),std::lround(nx),std::lround(ny),color,stroke);x=nx;y=ny;
		}
	}
	void MapBitmap(SDL_Surface *bitmap,float cx,float cy,float scale,float angle, MapRasterCache &cache) {
		// Cache only a repeated camera transform. Moving never adds a framebuffer copy.
		const bool same = cx == cache.cx && cy == cache.cy && scale == cache.scale && angle == cache.angle &&
			surface_->w == cache.width && surface_->h == cache.height;
		if (same && cache.valid && SDL_BlitSurface(cache.pixels.get(), nullptr, surface_, nullptr)) return;
		cache.valid = false;
		cache.cx = cx; cache.cy = cy; cache.scale = scale; cache.angle = angle;
		cache.width = surface_->w; cache.height = surface_->h;
		DrawMapBitmap(bitmap, cx, cy, scale, angle);
		if (same) {
			if (!cache.pixels || cache.pixels->w != cache.width || cache.pixels->h != cache.height)
				cache.pixels.reset(SDL_CreateSurface(cache.width, cache.height, surface_->format));
			if (cache.pixels) cache.valid = SDL_BlitSurface(surface_, nullptr, cache.pixels.get(), nullptr);
		}
	}

	void DrawMapBitmap(SDL_Surface *bitmap,float cx,float cy,float scale,float angle) {
		if(std::abs(angle)<.001f){
			const int x = std::lround(320-cx*scale), y = std::lround(240-cy*scale);
			const int w = std::lround(bitmap->w*scale), h = std::lround(bitmap->h*scale);
			const SDL_Rect dest{X(x), Y(y), X(x+w)-X(x), Y(y+h)-Y(y)};
			if (!easypsp_map::DrawVisible(bitmap, surface_, dest))
				Blit(bitmap,{0,0,bitmap->w,bitmap->h},x,y,w,h);
			return;
		}
		// Inverse affine transform. Advance in fixed point instead of doing trig per pixel.
		const float inverse=640.f/(surface_->w*scale), ca=std::cos(angle),sa=std::sin(angle);
		const int dx=std::lround(ca*inverse*65536),dy=std::lround(-sa*inverse*65536);
		for(int y=0;y<surface_->h;++y){
			float yy=(y+.5f-surface_->h*.5f)*inverse,xx=(.5f-surface_->w*.5f)*inverse;
			int sx=std::lround((cx+ca*xx+sa*yy)*65536),sy=std::lround((cy-sa*xx+ca*yy)*65536);
			auto *row=static_cast<uint32_t*>(surface_->pixels)+y*(surface_->pitch/4);
			easypsp_map::RotateRow(bitmap, row, surface_->w, sx, sy, dx, dy);
		}
	}

	void BeginClip(float x,float y,float w,float h) {
		const SDL_Rect rect{X(int(x)),Y(int(y)),X(int(x+w))-X(int(x)),Y(int(y+h))-Y(int(y))};
		SDL_SetSurfaceClipRect(surface_, &rect);
	}
	void EndClip() { SDL_SetSurfaceClipRect(surface_, nullptr); }
	void BlitGlyph(SDL_Surface *atlas,const SDL_Rect &src,float x,float y,float w,float h) {
		const int l=int(std::round(x*surface_->w/640)),t=int(std::round(y*surface_->h/480));
		SDL_Rect dst{l,t,int(std::round((x+w)*surface_->w/640))-l,int(std::round((y+h)*surface_->h/480))-t};
		if (!panelRaster.sprite(atlas, src, surface_, dst, true))
			SDL_BlitSurfaceScaled(atlas,&src,surface_,&dst,SDL_SCALEMODE_LINEAR);
	}
	void Line(int ax, int ay, int bx, int by, Color color, int thick = 1) {
		if (std::abs(ax - bx) > 1600 || std::abs(ay - by) > 1600) return;
		int dx = std::abs(bx - ax), dy = -std::abs(by - ay);
		const int sx = ax < bx ? 1 : -1, sy = ay < by ? 1 : -1;
		int e = dx + dy;
		for (;;) {
			if (ax > -thick && ax < 640 && ay > -thick && ay < 480) Rect(ax, ay, thick, thick, color);
			if (ax == bx && ay == by) break;
			const int q = 2 * e;
			if (q >= dy) { e += dy; ax += sx; }
			if (q <= dx) { e += dx; ay += sy; }
		}
	}

	void Rounded(int x, int y, int w, int h, int r, Color color) {
		if (w <= 0 || h <= 0) return;
		r = std::min({r, w / 2, h / 2});
		Rect(x, y + r, w, h - 2 * r, color);
		for (int i = 0; i < r; ++i) {
			const int inset = r - static_cast<int>(std::sqrt(float(r * r - (r - i) * (r - i))));
			Rect(x + inset, y + i, w - 2 * inset, 1, color);
			Rect(x + inset, y + h - i - 1, w - 2 * inset, 1, color);
		}
	}

	void Circle(int cx, int cy, int r, Color color) {
		for (int y = -r; y <= r; ++y) {
			const int x = static_cast<int>(std::sqrt(float(r * r - y * y)));
			Rect(cx - x, cy + y, x * 2 + 1, 1, color);
		}
	}

	// The auxiliary surface is XRGB8888. Blend coverage at the circular edge in panel pixels.
	void RaceDot(float cx, float cy, float radius, Color tint, float opacity = 1.0f) {
		const float scale = surface_->w / 640.0f;
		cx *= scale; cy *= scale; radius *= scale;
		const int l = std::max(0, int(std::floor(cx - radius - 1)));
		const int r = std::min(surface_->w, int(std::ceil(cx + radius + 1)));
		const int t = std::max(0, int(std::floor(cy - radius - 1)));
		const int b = std::min(surface_->h, int(std::ceil(cy + radius + 1)));
		for (int y = t; y < b; ++y) {
			auto *row = reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(surface_->pixels) + y * surface_->pitch);
			for (int x = l; x < r; ++x) {
				const float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
				const float alpha = std::clamp(radius + 0.5f - std::sqrt(dx*dx + dy*dy), 0.0f, 1.0f) * opacity;
				if (alpha == 0) continue;
				const uint32_t old = row[x];
				auto blend = [&](unsigned shift, unsigned channel) {
					const int from = (old >> shift) & 255;
					return uint32_t(std::lround(from + (int(channel) - from) * alpha)) << shift;
				};
				row[x] = blend(16, tint.r) | blend(8, tint.g) | blend(0, tint.b);
			}
		}
	}

	void Polygon(std::initializer_list<Point> points, Color color) {
		if (points.size() < 3 || points.size() > 8) return;
		const auto limits = std::minmax_element(points.begin(), points.end(), [](Point a, Point b){ return a.second < b.second; });
		for (int y = std::max(0, int(limits.first->second)); y <= std::min(479, int(limits.second->second)); ++y) {
			std::array<float, 8> intersections{};
			intersections.fill(std::numeric_limits<float>::infinity());
			size_t n = 0;
			Point previous = *(points.end() - 1);
			for (Point p : points) {
				if (n < intersections.size() && ((previous.second <= y && y < p.second) || (p.second <= y && y < previous.second)))
					intersections[n++] = previous.first + (p.first - previous.first) * (y - previous.second) / (p.second - previous.second);
				previous = p;
			}
			std::sort(intersections.begin(), intersections.end());
			for (size_t i = 0; i + 1 < n; i += 2) {
				const int a = int(intersections[i]), b = int(intersections[i + 1]);
				Rect(a, y, b - a + 1, 1, color);
			}
		}
	}

private:
	int X(int x) const { return x * surface_->w / 640; }
	int Y(int y) const { return y * surface_->h / 480; }
	SDL_Surface *surface_;
};

#include "EasypspDrumArt.h"
#include "EasypspGim.h"
#include "EasypspTagArt.h"
#include "EasypspMgaArt.h"
#include "EasypspAnalyzeArt.h"
#include "EasypspGtArt.h"

struct DuoState {
	DrumArt drumArt;
	RpgTextures rpg;
	TagArt tag;
	MgaLibrary mga;
	AnalyzeArt analyze;
	GtAssets gtAssets;
	bool drumArtAttempted=false,useDrumArt=true;
	std::map<int, TTF_Font *> fonts;
	int height = 0;
	bool ttf = false;
	bool panelFault = false;
	double next = 0;
	std::string session;
	Game activeView = Game::Dashboard;
	GameState game;
	WipeoutFont raceFont;
	CityMap cityMap;
	bool raceFontAttempted = false;
};

DuoState s;
// SDL_ttf faces stay on the thread which created them.
static thread_local std::map<int, TTF_Font *> *painterFonts = nullptr;

TTF_Font *Font(int size, bool bold = false) {
	auto [i, inserted] = (painterFonts ? *painterFonts : s.fonts).try_emplace(bold ? -size : size, nullptr);
	if (inserted) i->second = TTF_OpenFont((bold || size >= 26) ? "assets/Duo/Roboto-Bold.ttf" : "assets/Duo/Roboto-Regular.ttf", size * s.height / 480.0f);
	return i->second;
}

void ClosePanelFonts() {
	panelRaster.clear();
	for (auto [size,font] : s.fonts) if (font) TTF_CloseFont(font);
	s.fonts.clear();
	if (s.ttf) TTF_Quit();
	s.ttf = false;
	s.height = 0;
}

bool Fonts(int height) {
	if (s.ttf && s.height != height) ClosePanelFonts();
	if (!s.ttf && !TTF_Init()) return false;
	s.ttf = true;
	s.height = height;
	return Font(22) != nullptr;
}

#include "EasypspPanelTouch.h"
#include "EasypspDuoViews.h"
#include "EasypspStaticPanel.h"
#include "EasypspDashboardRuntime.h"
#include "EasypspCompanionPainter.h"

static PanelTouch menuTouch;
static MenuContacts menuContacts;

static void PollGameTouch(const char *bus, double now) {
	// Other SDL drivers own the normal finger events. BananaOS launches with offscreen.
	static const bool direct = [] {
		const char *driver = SDL_GetCurrentVideoDriver();
		return driver && std::strcmp(driver, "offscreen") == 0;
	}();
	if (!direct) return;
	static GlobalUIState previous = UISTATE_EXIT;
	const auto ui = GetUIState();
	if (ui != previous) {
		previous = ui;
		menuContacts.Cancel(now, NativeTouch);
		menuTouch.Close();
	}
	if (ui != UISTATE_MENU && ui != UISTATE_PAUSEMENU && ui != UISTATE_INGAME) return;
	menuTouch.OpenBus(bus, now);
	menuTouch.Poll([now](int slot, bool down, int x, int y) {
		menuContacts.Update(slot, down, x, y, now, NativeTouch);
	}, g_display.dp_xres, g_display.dp_yres);
}

}  // namespace

extern ScreenManager *g_screenManager;
#include "EasypspKeyboardOutput.h"

void EasypspDuo_FocusLost() {
	// SDL delivers this on the event thread, not necessarily the producer.
	panelFocusLost.store(true, std::memory_order_release);
}

void EasypspDuo_Tick() {
	if (!EasypspDrm_Wanted()) {
		companionPainter.Stop();
		return;
	}
	if (panelFocusLost.exchange(false, std::memory_order_acquire)) {
		companionPainter.Stop();
		staticPanel.reset();
		StopDashboardInput();
		s.next = 0;
	}
	const double now = time_now_d();
	const bool bottom = EasypspDrm_GameOnBottom();
	const bool plus = IsPlusModel();
	// Separate owners allow live slider preview and cancellation on either panel.
	static PanelBrightness topLight, bottomLight;
	topLight.Update(true, g_Config.iEasypspTopBrightness, !bottom || g_Config.bEasypspDuoEnabled, now);
	bottomLight.Update(false, g_Config.iEasypspBottomBrightness, bottom || g_Config.bEasypspDuoEnabled, now);
	if (touchKeyboardPanel != keyboardPanel) {
		companionPainter.Stop();
		staticPanel.reset();
		menuContacts.Cancel(now, NativeTouch);
		menuTouch.Close();
		StopDashboardInput();
		s.next = 0;
		touchKeyboardPanel = keyboardPanel;
	}
	PollGameTouch(PhysicalTouchBus(plus, bottom || keyboardPanel == KeyboardPanel::Auxiliary), now);
	if (!g_Config.bEasypspDuoEnabled) {
		companionPainter.Stop();
		staticPanel.reset();
		StopDashboardInput();
		EasypspDrm_AuxDark();
		return;
	}
	if (keyboardPanel != KeyboardPanel::Closed || s.panelFault) return;
	const bool game = PSP_IsInited() && (GetUIState() == UISTATE_INGAME || GetUIState() == UISTATE_PAUSEMENU);
	const std::string id = game ? g_paramSFO.GetDiscID() : "";
	const std::string version = game ? g_paramSFO.GetValueString("DISC_VERSION") : "";
	const Edition *edition = WantsDashboard() ? nullptr : CompanionEdition(id, version);
	const Game view = edition ? edition->game : Game::Dashboard;
	const std::string session = game ? PSP_CoreParameter().fileToStart.ToString() + "|" + id + "|" + version : "";
	const bool newSession = session != s.session;
	if (newSession || s.activeView != view) {
		companionPainter.Stop();
		panelRaster.clear();
		staticPanel.reset();
		StopDashboardInput();
		s.game = {};
		s.next = 0;
		s.activeView = view;
	}
	if (newSession) {
		dashboard = {};
		dashboard.started=now;
		if (game && g_gameInfoCache)
			dashboard.iconInfo=g_gameInfoCache->GetInfo(nullptr, PSP_CoreParameter().fileToStart, GameInfoFlags::ICON);
		s.session = session;
		s.raceFont = {};
		s.cityMap = {};
		mapCamera={};
		s.drumArt={};
		unitMotion.clear();s.gtAssets={};s.rpg={};s.tag={};s.mga={};s.analyze={};mgaSelection={};jeanneScroll={};
		s.drumArtAttempted=false;
		s.raceFontAttempted = false;
		if (edition) fprintf(stderr, "EASYPSP_DUO profile %s %s %s%s\n", edition->id, edition->version, PanelName(edition->game).data(), edition->knownLayout ? "" : " (layout pending)");
	}
	if (edition && (edition->game == Game::Patapon || edition->game == Game::Patapon2)) {
		if (!s.drumArtAttempted) {
			s.drumArtAttempted=true;
			s.drumArt.Load(edition->game==Game::Patapon2,[](uint32_t off,size_t size){
				return ReadDisc("disc0:/PSP_GAME/USRDIR/DATA_CMN.BND",off,size);
			});
		}
		SampleDrums(s.game, now, edition->game==Game::Patapon2);
	}
	const char *companionBus = PanelTouchBus(plus, bottom);
	if (companionPainter.Pending()) {
		// Read every rhythm input even while the previous panel is in flight.
		// SampleDrums updates the live rhythm, never the submitted panel snapshot.
		if (!companionPainter.Ready()) {
			if (drumsVisible && game && GetUIState() == UISTATE_INGAME) {
				secondaryTouch.OpenBus(companionBus, now);
				secondaryTouch.Poll(DrumTap);
			}
			return;
		}
		EasypspAuxSurface out{};
		const auto result = EasypspDrm_AuxBegin(&out);
		if (result == EasypspAuxFrameStatus::Pending) return;
		if (result != EasypspAuxFrameStatus::Ready || !companionPainter.CopyTo(out)) {
			companionPainter.Stop();
			staticPanel.reset();
			StopDashboardInput();
			return;
		}
		EasypspDrm_AuxSubmit(out.index);
		VisiblePanel(edition);
	}
	if (changeDrumStyle) {
		s.useDrumArt = !s.useDrumArt;
		changeDrumStyle = false;
	}
	if (holdFast && (GetUIState() != UISTATE_INGAME || Core_IsStepping())) {
		SetDashboardFast(false);
		dashboardGesture.Reset();
		dashboard.pressed = 0;
	}
	if(dashboardVisible && !edition && game){
		secondaryTouch.OpenBus(companionBus, now);
		secondaryTouch.Poll([](int slot,bool down,int x,int y){if(slot==0) DashboardTap(down,x,y);});
	} else if(drumsVisible && game && GetUIState()==UISTATE_INGAME) {
		secondaryTouch.OpenBus(companionBus, now);
		secondaryTouch.Poll(DrumTap);
	} else if(gtVisible && game){
		secondaryTouch.OpenBus(companionBus, now);
		secondaryTouch.Poll([](int slot,bool down,int x,int y){
			if(slot)return;
			bool hit=x>=550 && x<628 && y>=432 && y<468;
			if(!down && gtMapPressed && hit)gtShowMap=!gtShowMap;
			gtMapPressed=down && hit;
            bool style=s.gtAssets.Find("RaceFonts.png") && x>=437 && x<546 && y>=432 && y<468;
            if(!down && gtStylePressed && style)gtGameLook=!gtGameLook;
            gtStylePressed=down && style;
		});
	} else if(mgaVisible && game){
		secondaryTouch.OpenBus(companionBus, now);
		secondaryTouch.Poll([](int slot,bool down,int x,int y){mgaSelection.Touch(slot,down,x,y);});
		mgaSelection.Advance(now);
	} else if(jeanneVisible && game) {
		secondaryTouch.OpenBus(companionBus, now);
		secondaryTouch.Poll([](int slot,bool down,int x,int y){jeanneScroll.Touch(slot,down,x,y);});
	} else if(cityVisible && game) {
		secondaryTouch.OpenBus(companionBus, now);
		secondaryTouch.Poll([](int slot,bool down,int x,int y){mapCamera.Touch(slot,down,x,y);});
	} else if(drumsVisible && HeldDrums()) {
		StopDashboardInput();
	}
	if (now < s.next) return;
	s.next = now + 0.12;
	EasypspAuxSurface frame{};
	const auto status = EasypspDrm_AuxBegin(&frame);
	if (status == EasypspAuxFrameStatus::Pending) return;  // The last frame still owns its gestures.
	if (status == EasypspAuxFrameStatus::Unavailable) {
		staticPanel.reset();
		if (dashboardVisible || drumsVisible || cityVisible || jeanneVisible || gtVisible || mgaVisible) StopDashboardInput();
		return;
	}
	if (companionPainter.SizeChanged(frame.width, frame.height)) {
		companionPainter.Stop();
		staticPanel.reset();
	}
	SDL_Surface *surface = SDL_CreateSurfaceFrom(frame.width, frame.height, SDL_PIXELFORMAT_XRGB8888, frame.pixels, frame.pitch);
	if (!surface || !Fonts(frame.height)) {
		fprintf(stderr, "EASYPSP_DUO panel renderer setup failed: %s\n", SDL_GetError());
		SDL_DestroySurface(surface);
		StopDashboardInput();
		s.panelFault = true;
		EasypspDrm_AuxDark();
		return;
	}
	PanelData &data = s.game.panel;
	if (edition) {
		ReadCompanion(s.game, *edition, now);
		if(edition->game==Game::GT && GetUIState()==UISTATE_INGAME)s.gtAssets.Update(data,ReadDisc);
		if(edition->game==Game::TagForce && GetUIState()==UISTATE_INGAME)s.tag.Update(data.duel?data.duel->card:0,ReadDisc);
		if(edition->game==Game::Persona3 && GetUIState()==UISTATE_INGAME)s.analyze.Load(ReadDisc);
		if(edition->game==Game::MGA && GetUIState()==UISTATE_INGAME)s.mga.Load(ReadDisc);
		if ((edition->game==Game::Jeanne || edition->game==Game::Persona) && GetUIState()==UISTATE_INGAME)
			s.rpg.Update(edition->game,data,ReadDisc);
        if(data.dungeon && int(data.dungeon->id)!=s.rpg.dungeonId){
            s.rpg.dungeonId=data.dungeon->id;
            auto path=StringFromFormat("disc0:/PSP_GAME/USRDIR/pack/dng/d%02x/d%02xm.bin",s.rpg.dungeonId,s.rpg.dungeonId);
            s.rpg.floors=DecodeDungeon(ReadDisc(path.c_str(),0,65536));
        }
		if (edition->game == Game::Wipeout && data.race && !s.raceFontAttempted) {
			s.raceFontAttempted = true;
			s.raceFont.Load();
		}
		if (edition->game == Game::GTA && GetUIState() == UISTATE_INGAME) s.cityMap.LoadNext(ReadDisc);
	}
	else if (game) data.metrics = {{"Game ID", id}, {"Revision", version}};
	else data.hint = "Choose a game to use the second screen.";
	float vps = 0, fps = 0, actual = 0;
	if (game) __DisplayGetFPS(&vps, &fps, &actual);
	const std::string speed = game && std::isfinite(fps) && std::isfinite(vps) ? StringFromFormat("%.0f FPS    %.0f%% speed", fps, vps * 100.0f / 60.0f) : "";
	if(!edition) UpdateDashboard(game,id,fps,vps,now);
	std::string title = game ? g_paramSFO.GetValueString("TITLE") : "No game running";
	if(game && title.empty()) title=PSP_CoreParameter().fileToStart.GetFilename();
	if (staticPanel.same(data, view, title, frame.width, frame.height, now)) {
		SDL_DestroySurface(surface);
		return;
	}
	if (view == Game::GT) panelRaster.granTurismo(s.gtAssets.carName, s.gtAssets.trackName);
	if (edition && companionPainter.Queue(frame.width, frame.height, view, title, id + " v" + version, speed)) {
		SDL_DestroySurface(surface);
		return;
	}
	Paint(surface, data, view, title, game ? id + " v" + version : "", speed);
	SDL_DestroySurface(surface);
	EasypspDrm_AuxSubmit(frame.index);
	VisiblePanel(edition);
}

void EasypspDuo_Shutdown() {
	companionPainter.Stop();
	staticPanel.reset();
	CloseKeyboardTarget();
	touchKeyboardPanel = KeyboardPanel::Closed;
	menuContacts.Cancel(time_now_d(), NativeTouch);
	menuTouch.Close();
	StopDashboardInput();
	dashboard={};
	ClosePanelFonts();
	s = {};
}

