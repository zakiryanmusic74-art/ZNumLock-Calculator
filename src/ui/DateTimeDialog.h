#pragma once

#include <windows.h>
#include <functional>
#include <string>
#include "../storage/Settings.h"

namespace UI {

class DateTimeDialog {
public:
    using InsertCallback = std::function<void(const std::wstring&)>;
    static void Show(HWND hParent, const Storage::Settings& settings, InsertCallback onInsert);
};

} // namespace UI
