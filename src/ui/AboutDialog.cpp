#include "AboutDialog.h"
#include "DialogTheme.h"
#include "../core/AppVersion.h"
#include "../core/I18n.h"
#include "../platform/AutoInsert.h"
#include "../resources/resource.h"
#include <shellapi.h>
#include <sstream>

namespace UI {

enum {
    IDC_ABT_GITHUB = 901,
    IDC_ABT_UPDATES = 902,
    IDC_ABT_COPY_INFO = 903,
    IDC_ABT_CLOSE = 904
};

static const Storage::Settings* s_pSet = nullptr;
static size_t s_udfCount = 0;
static AboutDialog::CheckUpdatesCallback s_onCheck = nullptr;
static bool s_triggerUpdates = false;
static HFONT s_hFont = nullptr;
static HFONT s_hFontBold = nullptr;
static HFONT s_hFontTitle = nullptr;
static HICON s_hIconLarge = nullptr;

static std::wstring BuildSystemReport() {
    OSVERSIONINFOEXW osv = {};
    osv.dwOSVersionInfoSize = sizeof(osv);
    using RtlGetVersionFn = LONG(WINAPI*)(OSVERSIONINFOEXW*);
    if (HMODULE ntdll = GetModuleHandleW(L"ntdll.dll")) {
        auto fn = reinterpret_cast<RtlGetVersionFn>(GetProcAddress(ntdll, "RtlGetVersion"));
        if (fn) fn(&osv);
    }

    const wchar_t* themeName = L"ClassicAuthentic";
    if (s_pSet) {
        if (s_pSet->theme == Storage::ThemeType::DarkEngineering) themeName = L"DarkEngineering";
        else if (s_pSet->theme == Storage::ThemeType::SlateBlue) themeName = L"SlateBlue";
    }

    std::wstringstream ss;
    ss << L"ZNumLock Calculator v" << APP_VERSION_STR << L" (x64, Portable /MT)\r\n"
       << L"OS: Windows " << osv.dwMajorVersion << L"." << osv.dwMinorVersion
       << L" (build " << osv.dwBuildNumber << L")\r\n"
       << L"Language: " << (I18n::IsEn() ? L"English" : L"Russian") << L"\r\n"
       << L"Theme: " << themeName;
    if (s_pSet && !s_pSet->skinFile.empty()) ss << L" (skin: " << s_pSet->skinFile << L")";
    ss << L"\r\n";
    if (s_pSet) {
        ss << L"ViewMode: " << static_cast<int>(s_pSet->viewMode)
           << L" | Scale: " << s_pSet->uiScalePercent << L"%\r\n"
           << L"Opacity: " << s_pSet->opacityPercent << L"%"
           << L" | AutoUpdate: " << (s_pSet->checkUpdates ? L"ON" : L"OFF") << L"\r\n";
    }
    ss << L"UDF formulas loaded: " << s_udfCount << L"\r\n"
       << L"INI: " << Storage::Settings::GetDefaultIniPath() << L"\r\n"
       << L"GitHub: https://github.com/" << APP_GITHUB_OWNER << L"/" << APP_GITHUB_REPO;
    return ss.str();
}

static LRESULT CALLBACK AboutWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    LRESULT colorRes = 0;
    if (DialogTheme::HandleCtlColor(msg, wParam, lParam, colorRes)) return colorRes;

    switch (msg) {
        case WM_CREATE: {
            if (!s_hFont) {
                s_hFont = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                    CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
                s_hFontBold = CreateFontW(15, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                    CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
                s_hFontTitle = CreateFontW(21, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                    CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
            }

            HWND hIcon = CreateWindowExW(0, L"STATIC", nullptr, WS_CHILD | WS_VISIBLE | SS_ICON,
                20, 20, 48, 48, hWnd, nullptr, nullptr, nullptr);
            if (s_hIconLarge) SendMessageW(hIcon, STM_SETICON, reinterpret_cast<WPARAM>(s_hIconLarge), 0);

            HWND hTitle = CreateWindowExW(0, L"STATIC", L"ZNumLock Calculator",
                WS_CHILD | WS_VISIBLE, 82, 18, 340, 26, hWnd, nullptr, nullptr, nullptr);
            SendMessageW(hTitle, WM_SETFONT, (WPARAM)s_hFontTitle, TRUE);

            std::wstring ver = I18n::TrS(L"Версия ", L"Version ") + APP_VERSION_STR + L"  •  Windows x64 (Portable)";
            HWND hVer = CreateWindowExW(0, L"STATIC", ver.c_str(),
                WS_CHILD | WS_VISIBLE, 82, 46, 340, 20, hWnd, nullptr, nullptr, nullptr);
            SendMessageW(hVer, WM_SETFONT, (WPARAM)s_hFontBold, TRUE);

            std::wstring body = I18n::TrS(
                L"Современный портативный ремейк NumLock Calculator 3.3.\r\n"
                L"Авторы: Google Antigravity & @zakiryan\r\n\r\n"
                L"• 7 видов интерфейса, 3 темы + 18 обложек .apr\r\n"
                L"• ",
                L"Modern portable remake of NumLock Calculator 3.3.\r\n"
                L"Authors: Google Antigravity & @zakiryan\r\n\r\n"
                L"• 7 interface views, 3 themes + 18 .apr skins\r\n"
                L"• ") + std::to_wstring(s_udfCount) + I18n::TrS(
                L" формул .udf, мини-блокнот, даты и сплит счёта\r\n"
                L"• Excel / Docs / НДС, курсы валют, автообновление\r\n"
                L"• Два языка интерфейса: Русский / English",
                L" .udf formulas, notepad, date/time & bill split\r\n"
                L"• Excel / Docs / VAT, live rates, auto-update\r\n"
                L"• Bilingual UI: English / Русский");
            HWND hBody = CreateWindowExW(0, L"STATIC", body.c_str(),
                WS_CHILD | WS_VISIBLE, 20, 82, 405, 118, hWnd, nullptr, nullptr, nullptr);
            SendMessageW(hBody, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            HWND hGh = CreateWindowExW(0, L"BUTTON", L"GitHub",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 20, 214, 92, 30, hWnd, (HMENU)IDC_ABT_GITHUB, nullptr, nullptr);
            SendMessageW(hGh, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            HWND hUpd = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Обновления", L"Check updates"),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 118, 214, 116, 30, hWnd, (HMENU)IDC_ABT_UPDATES, nullptr, nullptr);
            SendMessageW(hUpd, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            HWND hCopy = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Отчёт о системе", L"Copy sys info"),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 240, 214, 114, 30, hWnd, (HMENU)IDC_ABT_COPY_INFO, nullptr, nullptr);
            SendMessageW(hCopy, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            HWND hClose = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Закрыть", L"Close"),
                WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 360, 214, 70, 30, hWnd, (HMENU)IDC_ABT_CLOSE, nullptr, nullptr);
            SendMessageW(hClose, WM_SETFONT, (WPARAM)s_hFontBold, TRUE);

            DialogTheme::ApplyWindowTheme(hWnd);
            return 0;
        }

        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id == IDC_ABT_GITHUB) {
                std::wstring url = std::wstring(L"https://github.com/") + APP_GITHUB_OWNER + L"/" + APP_GITHUB_REPO;
                ShellExecuteW(hWnd, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
                return 0;
            }
            if (id == IDC_ABT_UPDATES) {
                s_triggerUpdates = true;
                DestroyWindow(hWnd);
                return 0;
            }
            if (id == IDC_ABT_COPY_INFO) {
                std::wstring rep = BuildSystemReport();
                Platform::AutoInsert::CopyToClipboard(hWnd, rep);
                MessageBoxW(hWnd,
                    I18n::Tr(L"Информация о системе и версии скопирована в буфер обмена.",
                             L"System & version report copied to clipboard."),
                    I18n::Tr(L"О программе", L"About"), MB_OK | MB_ICONINFORMATION);
                return 0;
            }
            if (id == IDC_ABT_CLOSE) {
                DestroyWindow(hWnd);
                return 0;
            }
            break;
        }

        case WM_CLOSE:
            DestroyWindow(hWnd);
            return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

void AboutDialog::Show(HWND hParent, const Storage::Settings& settings,
                       size_t udfCount, CheckUpdatesCallback onCheckUpdates) {
    s_pSet = &settings;
    s_udfCount = udfCount;
    s_onCheck = onCheckUpdates;
    s_triggerUpdates = false;
    DialogTheme::SetTheme(settings.theme);

    HINSTANCE hInst = GetModuleHandle(nullptr);
    s_hIconLarge = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, 48, 48, LR_DEFAULTCOLOR);
    HICON hIconSm = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);

    WNDCLASSEXW wc = { sizeof(WNDCLASSEXW) };
    wc.lpfnWndProc = AboutWndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"ZNumLockAboutWnd";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = DialogTheme::BgBrush();
    wc.hIcon = s_hIconLarge;
    wc.hIconSm = hIconSm;
    RegisterClassExW(&wc);

    RECT rc = { 0, 0, 450, 262 };
    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE;
    DWORD ex = WS_EX_DLGMODALFRAME | WS_EX_TOPMOST;
    AdjustWindowRectEx(&rc, style, FALSE, ex);
    int w = rc.right - rc.left, h = rc.bottom - rc.top;
    int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;

    HWND hDlg = CreateWindowExW(ex, L"ZNumLockAboutWnd",
        I18n::Tr(L"О программе — ZNumLock Calculator", L"About — ZNumLock Calculator"),
        style, x, y, w, h, hParent, nullptr, hInst, nullptr);
    if (s_hIconLarge) SendMessageW(hDlg, WM_SETICON, ICON_BIG, (LPARAM)s_hIconLarge);
    if (hIconSm) SendMessageW(hDlg, WM_SETICON, ICON_SMALL, (LPARAM)hIconSm);

    if (hParent) EnableWindow(hParent, FALSE);
    MSG m;
    while (IsWindow(hDlg) && GetMessageW(&m, nullptr, 0, 0)) {
        if (!IsDialogMessageW(hDlg, &m)) { TranslateMessage(&m); DispatchMessageW(&m); }
    }
    if (hParent) {
        EnableWindow(hParent, TRUE);
        SetForegroundWindow(hParent);
    }
    if (s_triggerUpdates && s_onCheck) {
        s_onCheck();
    }
}

} // namespace UI
