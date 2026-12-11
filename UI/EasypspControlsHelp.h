// EasyPSP handheld controls. GPL-2.0-or-later, like the PPSSPP UI.
#pragma once

#include "Common/Data/Text/I18n.h"
#include "Common/File/FileUtil.h"
#include "Common/UI/PopupScreens.h"
#include "Common/UI/ViewGroup.h"

namespace easypsp_controls_help {

inline UI::View *Add(UI::ViewGroup *parent) {
	using namespace UI;
	auto dialog = GetI18NCategory(I18NCat::DIALOG);
	auto *help = new LinearLayout(ORIENT_VERTICAL, new LinearLayoutParams(FILL_PARENT, WRAP_CONTENT, Margins(12, 4, 12, 8)));
	help->SetSpacing(2.0f);
	for (auto line : {
		dialog->T("EasyPSP exit hint", "Quit: choose Exit in the main menu. In a game, hold Select and press Menu (F)."),
		dialog->T("EasyPSP brightness hint", "Brightness in game: Select + Up raises it. Select + Down lowers it."),
		dialog->T("EasyPSP D-Pad hint", "Swap the stick and D-Pad in Settings > Controls."),
		dialog->T("EasyPSP screen hint", "Choose the game screen or turn off the other screen in Settings > Duo and Aspect Ratio."),
	}) {
		auto *text = new TextView(line, new LinearLayoutParams(FILL_PARENT, WRAP_CONTENT));
		text->SetTextSize(TextSize::Small)->SetWordWrap();
		text->SetShadow(true);
		help->Add(text);
	}
	return parent->Add(help);
}

class FirstRunPopup final : public UI::PopupScreen {
public:
	explicit FirstRunPopup(const Path &seenFile)
		: PopupScreen(T(I18NCat::DIALOG, "EasyPSP controls"), T(I18NCat::DIALOG, "OK")), seenFile_(seenFile) {}

	const char *tag() const override { return "EasyPSPFirstRunControls"; }

	void CreatePopupContents(UI::ViewGroup *parent) override {
		Add(parent);
	}

protected:
	void OnCompleted(DialogResult) override {
		File::CreateFullPath(Path(seenFile_.GetDirectory()));
		File::WriteStringToFile(true, "1\n", seenFile_);
	}

private:
	Path seenFile_;
};

}  // namespace easypsp_controls_help
