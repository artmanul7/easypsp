// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <atomic>
#include "Core/Config.h"
#include "Core/Core.h"
#include "UI/EasypspDuoCatalog.h"

namespace easypsp_duo {

enum class ViewMode { Global = -1, Companion = 0, Dashboard = 1 };
inline std::atomic<ViewMode> pauseView{ViewMode::Global};

inline void ResetPauseView(CoreLifecycle stage) {
	if (stage == CoreLifecycle::STARTING || stage == CoreLifecycle::STOPPED)
		pauseView.store(ViewMode::Global);
}

inline bool WantsDashboard() {
	const ViewMode mode = pauseView.load();
	return mode == ViewMode::Global ? g_Config.iEasypspDuoView == int(ViewMode::Dashboard) : mode == ViewMode::Dashboard;
}

inline const Edition *CompanionEdition(std::string_view id, std::string_view version) {
	for (const Edition &row : kEditions) {
		if (id == row.id && version == row.version && HasCompanion(row))
			return &row;
	}
	return nullptr;
}

}  // namespace easypsp_duo
