#pragma once
#include <cstdio>
#include <string>
#include "Core/Config.h"
#include "Common/System/OSD.h"

namespace easypsp_bright {

inline std::string panelDir() {
	// game on top (screen 0) = backlight1, bottom (screen 1) = backlight0
	return std::string("/sys/class/backlight/") + (g_Config.iEasypspScreen == 1 ? "backlight0" : "backlight1");
}

inline int readInt(const std::string &path) {
	FILE *f = fopen(path.c_str(), "r");
	if (!f) return -1;
	int v = -1;
	if (fscanf(f, "%d", &v) != 1) v = -1;
	fclose(f);
	return v;
}

inline int readPct() {
	int top = readInt(panelDir() + "/max_brightness"), cur = readInt(panelDir() + "/brightness");
	if (top <= 0 || cur < 0) return 0;
	return (cur * 100 + top / 2) / top;
}

inline void step(int dir) {
	int &level = g_Config.iEasypspScreen == 1 ? g_Config.iEasypspBottomBrightness : g_Config.iEasypspTopBrightness;
	int cur = level > 0 ? level : readPct();
	int next = dir > 0 ? (cur / 10 + 1) * 10 : ((cur + 9) / 10 - 1) * 10;
	if (next < 10) next = 10;
	if (next > 100) next = 100;
	level = next;  // EasypspDuo_Tick applies this to the physical game screen.
	g_Config.Save("EasypspBrightness");
	char text[64];
	snprintf(text, sizeof(text), "%s screen brightness %d%%", g_Config.iEasypspScreen == 1 ? "Bottom" : "Top", next);
	g_OSD.Show(OSDType::MESSAGE_INFO, text, 1.0f, "easypsp_bright");
}

}  // namespace easypsp_bright
