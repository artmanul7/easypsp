// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <atomic>
#include <memory>
#include "Core/SaveState.h"

namespace easypsp_duo {
// Only actions initiated by the panel get panel feedback. A delayed result
// belongs to its original request, even if the player has changed games.
struct SlotAction {
    enum class Result { Queued, Blocked, Pending, Done, Failed };
    std::atomic<Result> result{Result::Blocked};
    int slot;
    bool saving;
};
inline thread_local std::shared_ptr<SlotAction> panelRequest;
inline SaveState::Callback WithPanelResult(SaveState::Callback normal, const std::shared_ptr<SlotAction> &request) {
    if (!request) return normal;
    request->result = SlotAction::Result::Pending;
    return [request, normal](SaveState::Status status, std::string_view message, std::string_view metadata) {
        request->result = status == SaveState::Status::FAILURE ? SlotAction::Result::Failed : SlotAction::Result::Done;
        normal(status, message, metadata);
    };
}
}
