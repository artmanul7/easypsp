// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <string>
#include "Common/Data/Text/I18n.h"
#include "Common/System/System.h"
#include "Common/UI/PopupScreens.h"
#include "Common/UI/Screen.h"
#include "Common/UI/ScrollView.h"
#include "Common/UI/ViewGroup.h"
#include "UI/EasypspDuoCatalog.h"
#include "UI/EasyAspectBadge.h"

namespace easypsp_duo {

enum class Guide { Duo, AspectRatios };

class GuidePopup final : public UI::PopupScreen {
public:
	explicit GuidePopup(Guide guide)
		: PopupScreen(guide == Guide::Duo ? "How Duo Works" : "How Aspect Ratios Work", "Close"), guide_(guide) {}
	const char *tag() const override { return guide_ == Guide::Duo ? "EasyPSPDuoGuide" : "EasyPSPAspectGuide"; }

	void CreatePopupContents(UI::ViewGroup *parent) override {
		using namespace UI;
		auto *scroll = parent->Add(new ScrollView(ORIENT_VERTICAL, new LinearLayoutParams(FILL_PARENT, WRAP_CONTENT, 1.0f)));
		auto *content = scroll->Add(new LinearLayout(ORIENT_VERTICAL));
		content->SetSpacing(4.0f);
		if (guide_ == Guide::Duo)
			AddDuo(content);
		else
			AddAspectRatios(content);
	}

private:
	Guide guide_;

	class BadgeRow final : public UI::TextView {
	public:
		BadgeRow(bool installed, const char *description)
			: TextView(description, new UI::LinearLayoutParams(UI::FILL_PARENT, UI::WRAP_CONTENT)), installed_(installed) {
			SetSmall(true);
			SetWordWrap();
			SetFocusable(true);
			SetPadding(UI::Margins(54, 4, 8, 4));
		}
		void Draw(UIContext &dc) override {
			TextView::Draw(dc);
			easyaspect::DrawBadge(dc, Bounds(bounds_.x + 3, bounds_.y + 4, 41, 20), 1.0f, installed_);
		}
		std::string DescribeText() const override {
			return std::string(installed_ ? "AR ✓ " : "AR ↓ ") + GetText();
		}
	private:
		bool installed_;
	};

	static void Section(UI::LinearLayout *content, const char *title, const char *body) {
		using namespace UI;
		content->Add(new ItemHeader(title));
		auto *text = content->Add(new TextView(body, new LinearLayoutParams(FILL_PARENT, WRAP_CONTENT)));
		text->SetSmall(true);
		text->SetFocusable(true);
		text->SetPadding(Margins(8, 2));
		text->SetWordWrap();
	}

	void AddAspectRatios(UI::LinearLayout *content) {
		using namespace UI;
		Section(content, "Find patches for your games",
			"Open your games folder, then choose Find aspect ratio patches. EasyPSP checks each game's ID and revision against a limited catalog. Choose Download patches to get the matching files over Wi-Fi.");
		content->Add(new ItemHeader("Badges in your library"));
		content->Add(new BadgeRow(false, "A patch is available to download for this edition."));
		content->Add(new BadgeRow(true, "The patch is downloaded and ready to use offline."));
		Section(content, "Set the format",
			"Global Aspect Ratio sets the default. To change one edition, open Game info > Aspect ratio. Choose Use global setting to follow the default again. If the chosen format is unavailable, the game uses Original PSP (16:9).");
		Section(content, "Why cheats are needed",
			"Modified formats use PPSSPP cheat codes to change the game camera. Other enabled cheats for that game also run. Turn off competing camera or aspect ratio codes to avoid conflicts. RetroAchievements Hardcore mode blocks cheats.");
		Section(content, "Play in the original format",
			"If cheats are off at launch, you can enable them or choose Original PSP this time and keep your saved format. To change the format from the pause menu, save your progress before leaving the game.");
		Section(content, "Remove downloaded patches",
			"Choose Remove all aspect ratio patches and confirm. This also clears downloads for games you have deleted. Your games, saves, other cheat files and format choices are kept. Scan again to download patches later.");
		Section(content, "More about aspect ratio mods",
			"EasyPSP uses patches from this GitHub project. Open it for game-specific codes and examples. Library badges show which editions EasyPSP supports.");
		content->Add(new Choice("PPSSPP Aspect Ratio Mods on GitHub"))->OnClick.Add([](EventParams &) {
			System_LaunchUrl(LaunchUrlType::BROWSER_URL, "https://github.com/MarsInsanity/PPSSPP-Aspect-Ratio-Mods");
		});
	}

	void AddDuo(UI::LinearLayout *content) {
		using namespace UI;
		Section(content, "Choose your game screen",
			"Set Screen to Top or Bottom. Save your progress before confirming the restart. The other screen shows Dashboard or Game companion. Turn off Use second screen to play on the game screen alone.");
		Section(content, "Dashboard and Game companion",
			"Dashboard shows emulation speed, save slots and emulator controls. Second screen view sets the default for all games. Switch views in the pause menu for the current session.");
		Section(content, "Games with companions",
			"Only the games listed below have companions. Select a title to see the disc IDs and revisions. Other editions use Dashboard. Some companions show live data only during a race, battle or level.");
		for (const GameTitle &entry : kGameTitles) {
			content->Add(new Choice(entry.title))->OnClick.Add([this, entry](EventParams &) {
				std::string body(entry.panel);
				body += " companion\n\n";
				for (const Edition &edition : kEditions) {
					if (edition.game != entry.game) continue;
					body += edition.id;
					body += "  v";
					body += edition.version;
					if (!HasCompanion(edition)) {
						body += "  -  Dashboard only\n";
						continue;
					}
					body += edition.knownLayout ? "  -  Reference layout\n" : "  -  Regional edition; live data needs testing\n";
				}
				body += "\nThe ID and revision come from the game image.";
				screenManager()->push(new MessagePopupScreen(entry.title, body, T(I18NCat::DIALOG, "OK"), ""));
			});
		}
	}

protected:
	bool FillVertical() const override { return true; }
	UI::Size PopupWidth() const override { return 440; }
};

}  // namespace easypsp_duo
