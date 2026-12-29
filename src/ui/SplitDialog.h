#pragma once

#include <windows.h>
#include <functional>
#include <string>
#include "../storage/Settings.h"

namespace UI {

class SplitDialog {
public:
    using InsertCallback = std::function<void(const std::wstring&)>;
    static void Show(HWND hParent, const Storage::Settings& settings,
                     const std::wstring& initialAmount, InsertCallback onInsert);
};

} // namespace UI
