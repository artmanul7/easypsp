// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "Core/KeyMap.h"
#include <set>

// The in-game mapper owns gameplay. Only match mapped pad chords outside
// gameplay; do not send SELECT, UP or BACK to a suspended PSP to infer them.
class EasypspMenuShortcuts {
public:
	int Handle(const KeyInput &key, bool menu) {
		if (key.deviceId != DEVICE_ID_PAD_0) return 0;
		const int code = key.keyCode;
		if (key.flags & KeyInputFlags::UP) {
			held_.erase(code);
			return consumed_.erase(code) ? -1 : 0;
		}
		if (!(key.flags & KeyInputFlags::DOWN)) return 0;
		if (!menu) {
			held_.clear();
			consumed_.clear();
			return 0;
		}
		if (!held_.insert(code).second)
			return consumed_.count(code) ? -1 : 0;
		for (auto action : {VIRTKEY_EXIT_APP, VIRTKEY_EASYPSP_BRIGHT_UP, VIRTKEY_EASYPSP_BRIGHT_DOWN}) {
			std::vector<KeyMap::MultiInputMapping> mappings;
			if (!KeyMap::InputMappingsFromPspButton(action, &mappings, true)) continue;
			for (const auto &combo : mappings) {
				const auto &parts = combo.mappings;
				if (parts.size() < 2 || parts[parts.size()-1].keyCode != code) continue;
				bool match = true;
				for (const auto &part : parts) {
					if ((part.deviceId != DEVICE_ID_PAD_0 && part.deviceId != DEVICE_ID_ANY) || !held_.count(part.keyCode)) {
						match = false;
						break;
					}
				}
				if (match) {
					consumed_.insert(code);
					return action;
				}
			}
		}
		return 0;
	}
private:
	std::set<int> held_, consumed_;
};
