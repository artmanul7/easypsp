#pragma once

#include "Core/KeyMap.h"

namespace KeyMap {
bool ApplyEasypspBindAll(const std::map<int, MultiInputMapping> &draft, bool replace);
}
