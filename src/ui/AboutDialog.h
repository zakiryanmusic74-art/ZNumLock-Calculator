#pragma once

#include <windows.h>
#include <functional>
#include "../storage/Settings.h"

namespace UI {

class AboutDialog {
public:
    using CheckUpdatesCallback = std::function<void()>;
    static void Show(HWND hParent, const Storage::Settings& settings,
                     size_t udfCount, CheckUpdatesCallback onCheckUpdates);
};

} // namespace UI
