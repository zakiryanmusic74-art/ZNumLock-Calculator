#pragma once

#include <windows.h>
#include "../platform/Updater.h"

namespace UI {

enum class UpdateDialogResult {
    Later = 0,
    SkipVersion = 1,
    RestartToUpdate = 2
};

class UpdateDialog {
public:
    static UpdateDialogResult Show(HWND hParent, const Platform::UpdateInfo& info, bool isAutoCheck);
};

} // namespace UI
