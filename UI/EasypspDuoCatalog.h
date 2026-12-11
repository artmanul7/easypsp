// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <array>
#include <string_view>

namespace easypsp_duo {

enum class Game { Dashboard, Patapon, Patapon2, GTA, Lumines, GT, MGA, Jeanne, Wipeout, Persona3, Persona, TagForce };

struct Edition {
	Game game;
	const char *id;
	const char *version;
	bool knownLayout;
};

#include "SDL/EasypspDuoEditions.inc"

// Race needs an executable-specific reader. The catalog also lists editions
// awaiting one. Other regional panels can run while live-data testing is pending.
inline bool HasCompanion(const Edition &edition) {
	return edition.game != Game::Wipeout || edition.knownLayout;
}

struct GameTitle {
	Game game;
	std::string_view title;
	std::string_view panel;
};

inline constexpr std::array<GameTitle, 11> kGameTitles{{
	{Game::Patapon, "Patapon", "Drums"},
	{Game::Patapon2, "Patapon 2", "Drums"},
	{Game::GTA, "GTA: Liberty City Stories", "Map"},
	{Game::Lumines, "Lumines: Puzzle Fusion", "Lumines"},
	{Game::GT, "Gran Turismo", "Telemetry"},
	{Game::MGA, "Metal Gear Ac!d", "Cards"},
	{Game::Jeanne, "Jeanne d'Arc", "Battle"},
	{Game::Wipeout, "WipEout Pure", "Race"},
	{Game::Persona3, "Persona 3 Portable", "Analyze"},
	{Game::Persona, "Shin Megami Tensei: Persona", "Party"},
	{Game::TagForce, "Yu-Gi-Oh! GX Tag Force", "Duel"},
}};

inline std::string_view PanelName(Game game) {
	for (const auto &row : kGameTitles) if (row.game == game) return row.panel;
	return "Dashboard";
}

}  // namespace easypsp_duo

