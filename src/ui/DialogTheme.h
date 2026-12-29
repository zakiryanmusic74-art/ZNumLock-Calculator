#pragma once

#include <windows.h>
#include "../storage/Settings.h"

namespace UI {
namespace DialogTheme {

void SetTheme(Storage::ThemeType theme);
bool IsDark();
COLORREF BgColor();
COLORREF InputBgColor();
COLORREF TextColor();
COLORREF AccentColor();
HBRUSH BgBrush();
HBRUSH InputBrush();

void ApplyWindowTheme(HWND hWnd);
bool HandleCtlColor(UINT msg, WPARAM wParam, LPARAM lParam, LRESULT& outResult);

} // namespace DialogTheme
} // namespace UI
