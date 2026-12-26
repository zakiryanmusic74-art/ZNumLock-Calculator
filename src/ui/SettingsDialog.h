#pragma once

#include <windows.h>
#include "../storage/Settings.h"
#include <functional>

namespace UI {

class SettingsDialog {
public:
    using ApplyCallback = std::function<void(const Storage::Settings&)>;

    static bool Show(HWND hParent, Storage::Settings& settings, ApplyCallback onApply = nullptr);

private:
    static INT_PTR CALLBACK DialogProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);
    static void InitControls(HWND hDlg, const Storage::Settings& settings);
    static void SaveFromControls(HWND hDlg, Storage::Settings& settings);
};

} // namespace UI
