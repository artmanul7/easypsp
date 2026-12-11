// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <string_view>

class Screen;
class UIContext;
namespace Draw { class DrawContext; }
namespace UI { class TextEdit; }

// Installed by the direct-display SDL frontend. UI and panel rendering run on the frame thread.
namespace easypsp_keyboard {
inline bool (*route)(Screen *, Draw::DrawContext *, UIContext *) = nullptr;
inline bool (*openField)(UI::TextEdit *, std::string_view, int, bool) = nullptr;
}
