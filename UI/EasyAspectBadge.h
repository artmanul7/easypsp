// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "Common/Render/DrawBuffer.h"
#include "Common/UI/Context.h"

namespace easyaspect {

inline void DrawBadge(UIContext &dc, const Bounds &badge, float scale, bool installed) {
	dc.RebindTexture();
	dc.FillRect(UI::Drawable(0xF02B251F), badge);
	const float x = badge.x2() - 9 * scale, y = badge.centerY();
	const auto segment = [&](float x1, float y1, float x2, float y2) {
		dc.Draw()->Line(dc.GetTheme().whiteImage, x + x1 * scale, y + y1 * scale,
			x + x2 * scale, y + y2 * scale, 2 * scale, installed ? 0xFFA8F2B7 : 0xFFFFFFFF);
	};
	if (installed) {
		segment(-5, 0, -2, 3);
		segment(-2, 3, 5, -4);
	} else {
		segment(0, -5, 0, 4);
		segment(-4, 0, 0, 4);
		segment(0, 4, 4, 0);
	}
	dc.SetFontScale(0.7f * scale, 0.7f * scale);
	dc.DrawText(dc.GetTheme().uiFont, "AR", badge.x + 3 * scale, y, 0xFFFFFFFF, ALIGN_VCENTER);
	dc.SetFontScale(1.0f, 1.0f);
}

}  // namespace easyaspect
