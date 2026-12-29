#include "UpdateDialog.h"
#include "DialogTheme.h"
#include "../core/I18n.h"
#include "../resources/resource.h"
#include <commctrl.h>
#include <shellapi.h>
#include <thread>
#include <string>

namespace UI {

enum {
    IDC_UPD_NOTES = 801,
    IDC_UPD_PROGRESS = 802,
    IDC_UPD_STATUS = 803,
    IDC_UPD_BTN_UPDATE = 804,
    IDC_UPD_BTN_OPEN = 805,
    IDC_UPD_BTN_SKIP = 806,
    IDC_UPD_BTN_LATER = 807,
    WM_UPD_PROGRESS = WM_APP + 61,
    WM_UPD_DONE = WM_APP + 62
};

struct UpdateProgressPayload {
    std::wstring status;
    int percent = 0;
    bool ok = false;
    std::wstring error;
};

static const Platform::UpdateInfo* s_pInfo = nullptr;
static bool s_isAuto = false;
static bool s_busy = false;
static UpdateDialogResult s_result = UpdateDialogResult::Later;
static HWND s_hProgress = nullptr;
static HWND s_hStatus = nullptr;
static HWND s_hBtnUpdate = nullptr;
static HWND s_hBtnOpen = nullptr;
static HWND s_hBtnSkip = nullptr;
static HWND s_hBtnLater = nullptr;
static HFONT s_hFont = nullptr;
static HFONT s_hFontBold = nullptr;

static std::wstring FormatSizeText(size_t bytes) {
    if (bytes == 0) return L"";
    double kb = bytes / 1024.0;
    wchar_t buf[64];
    if (kb >= 1024.0) swprintf_s(buf, L"%.2f MB", kb / 1024.0);
    else swprintf_s(buf, L"%.0f KB", kb);
    return buf;
}

static LRESULT CALLBACK UpdateWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    LRESULT colorRes = 0;
    if (DialogTheme::HandleCtlColor(msg, wParam, lParam, colorRes)) return colorRes;

    switch (msg) {
        case WM_CREATE: {
            if (!s_hFont) {
                s_hFont = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                    CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
                s_hFontBold = CreateFontW(16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                    CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
            }

            std::wstring heading = I18n::TrS(L"Доступна новая версия: ", L"A new version is available: ") +
                                   L"v" + s_pInfo->latestVersion;
            HWND hTitle = CreateWindowExW(0, L"STATIC", heading.c_str(),
                WS_CHILD | WS_VISIBLE, 15, 14, 490, 22, hWnd, nullptr, nullptr, nullptr);
            SendMessageW(hTitle, WM_SETFONT, (WPARAM)s_hFontBold, TRUE);

            std::wstring meta = I18n::TrS(L"Установлена: v", L"Installed: v") + s_pInfo->currentVersion +
                                I18n::TrS(L"  →  Новая: v", L"  →  Latest: v") + s_pInfo->latestVersion;
            if (s_pInfo->assetSize > 0) {
                meta += I18n::TrS(L"   (", L"   (") + FormatSizeText(s_pInfo->assetSize) + L")";
            }
            HWND hMeta = CreateWindowExW(0, L"STATIC", meta.c_str(),
                WS_CHILD | WS_VISIBLE, 15, 38, 490, 18, hWnd, nullptr, nullptr, nullptr);
            SendMessageW(hMeta, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            std::wstring notes = s_pInfo->releaseNotes;
            std::wstring normalized;
            normalized.reserve(notes.size() + 32);
            for (size_t i = 0; i < notes.size(); ++i) {
                if (notes[i] == L'\n' && (i == 0 || notes[i - 1] != L'\r')) normalized += L"\r\n";
                else normalized += notes[i];
            }
            if (normalized.empty()) {
                normalized = I18n::Tr(L"Описание изменений доступно на странице релиза GitHub.",
                                      L"Release notes are available on the GitHub release page.");
            }
            HWND hNotes = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", normalized.c_str(),
                WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | WS_VSCROLL,
                15, 64, 490, 175, hWnd, (HMENU)IDC_UPD_NOTES, nullptr, nullptr);
            SendMessageW(hNotes, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            s_hStatus = CreateWindowExW(0, L"STATIC",
                I18n::Tr(L"Личные настройки, история и пользовательские формулы (.udf) будут сохранены.",
                         L"Your settings, history, and custom .udf formulas will be preserved."),
                WS_CHILD | WS_VISIBLE, 15, 248, 490, 18, hWnd, (HMENU)IDC_UPD_STATUS, nullptr, nullptr);
            SendMessageW(s_hStatus, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            s_hProgress = CreateWindowExW(0, PROGRESS_CLASSW, nullptr,
                WS_CHILD | WS_VISIBLE | PBS_SMOOTH,
                15, 270, 490, 16, hWnd, (HMENU)IDC_UPD_PROGRESS, nullptr, nullptr);
            SendMessageW(s_hProgress, PBM_SETRANGE, 0, MAKELPARAM(0, 100));
            ShowWindow(s_hProgress, SW_HIDE);

            s_hBtnUpdate = CreateWindowExW(0, L"BUTTON",
                I18n::Tr(L"Обновить сейчас", L"Update now"),
                WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                15, 296, 138, 30, hWnd, (HMENU)IDC_UPD_BTN_UPDATE, nullptr, nullptr);
            SendMessageW(s_hBtnUpdate, WM_SETFONT, (WPARAM)s_hFontBold, TRUE);
            if (s_pInfo->downloadUrl.empty()) EnableWindow(s_hBtnUpdate, FALSE);

            s_hBtnOpen = CreateWindowExW(0, L"BUTTON",
                I18n::Tr(L"Открыть GitHub", L"Open GitHub"),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                160, 296, 120, 30, hWnd, (HMENU)IDC_UPD_BTN_OPEN, nullptr, nullptr);
            SendMessageW(s_hBtnOpen, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            if (s_isAuto) {
                s_hBtnSkip = CreateWindowExW(0, L"BUTTON",
                    I18n::Tr(L"Пропустить", L"Skip version"),
                    WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                    287, 296, 118, 30, hWnd, (HMENU)IDC_UPD_BTN_SKIP, nullptr, nullptr);
                SendMessageW(s_hBtnSkip, WM_SETFONT, (WPARAM)s_hFont, TRUE);
            }

            s_hBtnLater = CreateWindowExW(0, L"BUTTON",
                I18n::Tr(L"Позже", L"Later"),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                412, 296, 93, 30, hWnd, (HMENU)IDC_UPD_BTN_LATER, nullptr, nullptr);
            SendMessageW(s_hBtnLater, WM_SETFONT, (WPARAM)s_hFont, TRUE);
            DialogTheme::ApplyWindowTheme(hWnd);
            return 0;
        }

        case WM_UPD_PROGRESS: {
            auto* p = reinterpret_cast<UpdateProgressPayload*>(lParam);
            if (p) {
                ShowWindow(s_hProgress, SW_SHOW);
                SetWindowTextW(s_hStatus, p->status.c_str());
                SendMessageW(s_hProgress, PBM_SETPOS, p->percent, 0);
                delete p;
            }
            return 0;
        }

        case WM_UPD_DONE: {
            s_busy = false;
            auto* p = reinterpret_cast<UpdateProgressPayload*>(lParam);
            bool ok = p && p->ok;
            std::wstring err = p ? p->error : L"";
            delete p;
            if (ok) {
                s_result = UpdateDialogResult::RestartToUpdate;
                DestroyWindow(hWnd);
            } else {
                EnableWindow(s_hBtnUpdate, TRUE);
                EnableWindow(s_hBtnOpen, TRUE);
                if (s_hBtnSkip) EnableWindow(s_hBtnSkip, TRUE);
                EnableWindow(s_hBtnLater, TRUE);
                ShowWindow(s_hProgress, SW_HIDE);
                SetWindowTextW(s_hStatus, err.c_str());
                MessageBoxW(hWnd, err.c_str(),
                            I18n::Tr(L"Ошибка обновления", L"Update Error"),
                            MB_OK | MB_ICONWARNING);
            }
            return 0;
        }

        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id == IDC_UPD_BTN_UPDATE && !s_busy) {
                s_busy = true;
                EnableWindow(s_hBtnUpdate, FALSE);
                EnableWindow(s_hBtnOpen, FALSE);
                if (s_hBtnSkip) EnableWindow(s_hBtnSkip, FALSE);
                EnableWindow(s_hBtnLater, FALSE);
                ShowWindow(s_hProgress, SW_SHOW);
                SendMessageW(s_hProgress, PBM_SETPOS, 0, 0);

                Platform::UpdateInfo copy = *s_pInfo;
                std::thread([hWnd, copy]() {
                    std::wstring err;
                    bool ok = Platform::Updater::DownloadAndLaunchUpdate(copy,
                        [hWnd](const std::wstring& status, int pct) {
                            auto* pl = new UpdateProgressPayload{ status, pct, false, L"" };
                            PostMessageW(hWnd, WM_UPD_PROGRESS, 0, reinterpret_cast<LPARAM>(pl));
                        },
                        err);
                    auto* done = new UpdateProgressPayload{ L"", 100, ok, err };
                    PostMessageW(hWnd, WM_UPD_DONE, 0, reinterpret_cast<LPARAM>(done));
                }).detach();
                return 0;
            }
            if (id == IDC_UPD_BTN_OPEN) {
                ShellExecuteW(hWnd, L"open", s_pInfo->releaseUrl.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
                return 0;
            }
            if (id == IDC_UPD_BTN_SKIP && !s_busy) {
                s_result = UpdateDialogResult::SkipVersion;
                DestroyWindow(hWnd);
                return 0;
            }
            if (id == IDC_UPD_BTN_LATER && !s_busy) {
                s_result = UpdateDialogResult::Later;
                DestroyWindow(hWnd);
                return 0;
            }
            break;
        }

        case WM_CLOSE:
            if (s_busy) return 0;
            s_result = UpdateDialogResult::Later;
            DestroyWindow(hWnd);
            return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

UpdateDialogResult UpdateDialog::Show(HWND hParent, const Platform::UpdateInfo& info, bool isAutoCheck) {
    s_pInfo = &info;
    s_isAuto = isAutoCheck;
    s_busy = false;
    s_result = UpdateDialogResult::Later;

    HINSTANCE hInst = GetModuleHandle(nullptr);
    HICON hIconBig = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR);
    HICON hIconSm = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);

    WNDCLASSEXW wc = { sizeof(WNDCLASSEXW) };
    wc.lpfnWndProc = UpdateWndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"ZNumLockUpdateWnd";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = DialogTheme::BgBrush();
    wc.hIcon = hIconBig;
    wc.hIconSm = hIconSm;
    RegisterClassExW(&wc);

    RECT rc = { 0, 0, 520, 340 };
    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE;
    DWORD ex = WS_EX_DLGMODALFRAME | WS_EX_TOPMOST;
    AdjustWindowRectEx(&rc, style, FALSE, ex);
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;

    HWND hDlg = CreateWindowExW(ex, L"ZNumLockUpdateWnd",
        I18n::Tr(L"Обновление ZNumLock Calculator", L"ZNumLock Calculator Update"),
        style, x, y, w, h, hParent, nullptr, hInst, nullptr);
    if (hIconBig) SendMessageW(hDlg, WM_SETICON, ICON_BIG, (LPARAM)hIconBig);
    if (hIconSm) SendMessageW(hDlg, WM_SETICON, ICON_SMALL, (LPARAM)hIconSm);

    if (hParent) EnableWindow(hParent, FALSE);
    MSG m;
    while (IsWindow(hDlg) && GetMessageW(&m, nullptr, 0, 0)) {
        if (!IsDialogMessageW(hDlg, &m)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
    }
    if (hParent) {
        EnableWindow(hParent, TRUE);
        SetForegroundWindow(hParent);
    }
    return s_result;
}

} // namespace UI
