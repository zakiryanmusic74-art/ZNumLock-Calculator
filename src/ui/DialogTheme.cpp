#include "DialogTheme.h"
#include "Theme.h"
#include <dwmapi.h>
#include <uxtheme.h>

#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "uxtheme.lib")

namespace UI {
namespace DialogTheme {

static Storage::ThemeType g_theme = Storage::ThemeType::ClassicAuthentic;
static HBRUSH g_hBgBrush = nullptr;
static HBRUSH g_hInputBrush = nullptr;
static COLORREF g_bg = RGB(240, 240, 240);
static COLORREF g_inputBg = RGB(255, 255, 255);
static COLORREF g_text = RGB(0, 0, 0);
static COLORREF g_accent = RGB(0, 120, 215);

static void RebuildBrushes() {
    if (g_hBgBrush) { DeleteObject(g_hBgBrush); g_hBgBrush = nullptr; }
    if (g_hInputBrush) { DeleteObject(g_hInputBrush); g_hInputBrush = nullptr; }
    if (IsDark()) {
        ThemeColors c = Theme::GetColors(g_theme);
        g_bg = c.bgMain;
        g_inputBg = c.bgEdit;
        g_text = c.textPrimary;
        g_accent = c.textAccent;
        g_hBgBrush = CreateSolidBrush(g_bg);
        g_hInputBrush = CreateSolidBrush(g_inputBg);
    }
}

void SetTheme(Storage::ThemeType theme) {
    g_theme = theme;
    RebuildBrushes();
}

bool IsDark() {
    return g_theme == Storage::ThemeType::DarkEngineering ||
           g_theme == Storage::ThemeType::SlateBlue;
}

COLORREF BgColor() { return IsDark() ? g_bg : GetSysColor(COLOR_BTNFACE); }
COLORREF InputBgColor() { return IsDark() ? g_inputBg : GetSysColor(COLOR_WINDOW); }
COLORREF TextColor() { return IsDark() ? g_text : GetSysColor(COLOR_WINDOWTEXT); }
COLORREF AccentColor() { return g_accent; }
HBRUSH BgBrush() { return (IsDark() && g_hBgBrush) ? g_hBgBrush : GetSysColorBrush(COLOR_BTNFACE); }
HBRUSH InputBrush() { return (IsDark() && g_hInputBrush) ? g_hInputBrush : GetSysColorBrush(COLOR_WINDOW); }

static BOOL CALLBACK ThemeChildProc(HWND hChild, LPARAM lParam) {
    bool dark = (lParam != 0);
    wchar_t cls[64] = {};
    GetClassNameW(hChild, cls, 64);
    if (lstrcmpiW(cls, L"Button") == 0) {
        LONG st = GetWindowLongW(hChild, GWL_STYLE);
        int type = st & BS_TYPEMASK;
        if (type == BS_CHECKBOX || type == BS_AUTOCHECKBOX ||
            type == BS_RADIOBUTTON || type == BS_AUTORADIOBUTTON) {
            // Classic theme keeps check/radio text legible without dark-mode owner draw glitches
            SetWindowTheme(hChild, dark ? L"" : nullptr, dark ? L"" : nullptr);
        } else {
            SetWindowTheme(hChild, dark ? L"DarkMode_Explorer" : nullptr, nullptr);
        }
    } else if (lstrcmpiW(cls, L"Edit") == 0 ||
               lstrcmpiW(cls, L"ListBox") == 0 ||
               lstrcmpiW(cls, L"ComboBox") == 0) {
        SetWindowTheme(hChild, dark ? L"DarkMode_CFD" : nullptr, nullptr);
    }
    return TRUE;
}

void ApplyWindowTheme(HWND hWnd) {
    if (!hWnd || !IsWindow(hWnd)) return;
    BOOL dark = IsDark() ? TRUE : FALSE;
    // DWMWA_USE_IMMERSIVE_DARK_MODE (20 on Win10 2004+/Win11, 19 on older Win10)
    if (FAILED(DwmSetWindowAttribute(hWnd, 20, &dark, sizeof(dark)))) {
        DwmSetWindowAttribute(hWnd, 19, &dark, sizeof(dark));
    }
    if (dark) {
        SetClassLongPtrW(hWnd, GCLP_HBRBACKGROUND, reinterpret_cast<LONG_PTR>(BgBrush()));
    } else {
        SetClassLongPtrW(hWnd, GCLP_HBRBACKGROUND, reinterpret_cast<LONG_PTR>(GetSysColorBrush(COLOR_BTNFACE)));
    }
    EnumChildWindows(hWnd, ThemeChildProc, dark ? 1 : 0);
    InvalidateRect(hWnd, nullptr, TRUE);
}

bool HandleCtlColor(UINT msg, WPARAM wParam, LPARAM lParam, LRESULT& outResult) {
    if (!IsDark()) return false;
    HDC hdc = reinterpret_cast<HDC>(wParam);
    switch (msg) {
        case WM_CTLCOLORDLG:
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN: {
            SetTextColor(hdc, g_text);
            SetBkColor(hdc, g_bg);
            outResult = reinterpret_cast<LRESULT>(BgBrush());
            return true;
        }
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORLISTBOX: {
            SetTextColor(hdc, g_text);
            SetBkColor(hdc, g_inputBg);
            outResult = reinterpret_cast<LRESULT>(InputBrush());
            return true;
        }
        default:
            return false;
    }
}

} // namespace DialogTheme
} // namespace UI
