// SPDX-License-Identifier: GPL-2.0-or-later
// Included by EasypspDuo.cpp on the UI/render thread.
namespace {
enum class KeyboardPanel { Closed, Main, Auxiliary };
KeyboardPanel keyboardPanel = KeyboardPanel::Closed;
KeyboardPanel touchKeyboardPanel = KeyboardPanel::Closed;
Draw::Framebuffer *keyboardTarget;
double nextKeyboardFrame;

void CloseKeyboardTarget() {
	if (keyboardTarget) {
		keyboardTarget->Release();
		keyboardTarget = nullptr;
	}
	keyboardPanel = KeyboardPanel::Closed;
	nextKeyboardFrame = 0;
}

bool RouteKeyboard(Screen *popup, Draw::DrawContext *draw, UIContext *ui) {
	if (!popup || std::string_view(popup->tag()) != "TextEditPopup") {
		CloseKeyboardTarget();
		return false;
	}
	if (!g_Config.bEasypspDuoEnabled || EasypspDrm_GameOnBottom()) {
		if (keyboardTarget) CloseKeyboardTarget();
		keyboardPanel = KeyboardPanel::Main;
		return false;
	}
	const double now = time_now_d();
	if (keyboardPanel == KeyboardPanel::Auxiliary && now < nextKeyboardFrame)
		return true;
	EasypspAuxSurface frame{};
	const auto status = EasypspDrm_AuxBegin(&frame);
	if (status == EasypspAuxFrameStatus::Pending)
		return keyboardPanel == KeyboardPanel::Auxiliary;
	if (status == EasypspAuxFrameStatus::Ready) {
		if (!keyboardTarget)
			keyboardTarget = draw->CreateFramebuffer({frame.width, frame.height, 1, 1, 0, true, "Duo keyboard"});
		if (keyboardTarget) {
			using namespace Draw;
			draw->BindFramebufferAsRenderTarget(keyboardTarget,
				{RPAction::CLEAR, RPAction::CLEAR, RPAction::CLEAR, 0xFF211A16, 1.0f, 0}, "Duo keyboard");
			draw->SetTargetSize(frame.width, frame.height);
			ui->SetScissorTargetSize(frame.width, frame.height);
			ui->BeginFrame();
			draw->SetViewport({0, 0, float(frame.width), float(frame.height), 0, 1});
			draw->SetScissorRect(0, 0, frame.width, frame.height);
			const Bounds bounds = ui->GetBounds();
			ui->Draw()->PushDrawMatrix(ComputeOrthoMatrix(bounds.w, bounds.h, draw->GetDeviceCaps().coordConvention, false));
			popup->render(ScreenRenderMode::TOP);
			ui->Flush();
			ui->Draw()->PopDrawMatrix();
			ui->SetScissorTargetSize(0, 0);
			if (draw->CopyFramebufferToMemory(keyboardTarget, Aspect::COLOR_BIT, 0, 0, frame.width, frame.height,
					DataFormat::B8G8R8A8_UNORM, frame.pixels, frame.pitch / 4, ReadbackMode::BLOCK, "Duo keyboard")) {
				EasypspDrm_AuxSubmit(frame.index);
				keyboardPanel = KeyboardPanel::Auxiliary;
				nextKeyboardFrame = now + 1.0 / 30.0;
				return true;
			}
		}
	}
	// Keep the dialog accessible on the main screen if the lower panel is unavailable.
	CloseKeyboardTarget();
	return false;
}

bool OpenInlineField(UI::TextEdit *field, std::string_view title, int maxLength, bool masked) {
	if (!g_screenManager || !g_screenManager->topScreen() ||
		std::string_view(g_screenManager->topScreen()->tag()) == "TextEditPopup")
		return false;
	auto draft = std::make_shared<std::string>(field->GetText());
	auto *popup = new UI::TextEditPopupScreen(draft.get(), "", title, maxLength);
	popup->SetPasswordMasking(masked);
	popup->OnChange.Add([field, draft](UI::EventParams &e) {
		field->SetText(e.s);
		UI::EventParams change{};
		change.v = field;
		change.s = e.s;
		field->OnTextChange.Trigger(change);
	});
	g_screenManager->push(popup);
	return true;
}
}  // namespace

void EasypspDuo_InitKeyboard() {
	easypsp_keyboard::route = RouteKeyboard;
	easypsp_keyboard::openField = OpenInlineField;
}
