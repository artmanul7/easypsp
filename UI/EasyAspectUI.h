#pragma once
#include "Core/EasyAspect.h"
#include "Common/File/Path.h"
class ScreenManager;
namespace easyaspect {
void OpenScanner(ScreenManager *sm);
void ConfirmRemoveDownloads(ScreenManager *sm);
void OpenGlobal(ScreenManager *sm);
void OpenPicker(ScreenManager *sm, const Edition *e);
extern Path afterPause;
}

