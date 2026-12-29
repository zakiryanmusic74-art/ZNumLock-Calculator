#include "DateTimeDialog.h"
#include "DialogTheme.h"
#include "../core/I18n.h"
#include "../platform/AutoInsert.h"
#include "../resources/resource.h"
#include <commctrl.h>
#include <cmath>
#include <string>

namespace UI {

enum {
    IDC_DT_FROM = 921,
    IDC_DT_TO = 922,
    IDC_DT_DIFF_OUT = 923,
    IDC_DT_COPY_DAYS = 924,
    IDC_DT_BASE = 925,
    IDC_DT_OFFSET = 926,
    IDC_DT_ADD_OUT = 927,
    IDC_DT_TIME_A = 928,
    IDC_DT_TIME_OP = 929,
    IDC_DT_TIME_B = 930,
    IDC_DT_TIME_OUT = 931,
    IDC_DT_TIME_SEND = 932,
    IDC_DT_CLOSE = 933
};

static HWND s_hFrom = nullptr, s_hTo = nullptr, s_hDiffOut = nullptr;
static HWND s_hBase = nullptr, s_hOffset = nullptr, s_hAddOut = nullptr;
static HWND s_hTimeA = nullptr, s_hTimeOp = nullptr, s_hTimeB = nullptr, s_hTimeOut = nullptr;
static HFONT s_hFont = nullptr, s_hFontBold = nullptr;
static DateTimeDialog::InsertCallback s_onInsert = nullptr;
static int64_t s_lastDiffDays = 0;
static std::wstring s_lastTimeStr;

static int64_t SystemTimeToDays(const SYSTEMTIME& st) {
    FILETIME ft = {};
    SYSTEMTIME mid = st;
    mid.wHour = 12; mid.wMinute = 0; mid.wSecond = 0; mid.wMilliseconds = 0;
    SystemTimeToFileTime(&mid, &ft);
    ULARGE_INTEGER ui;
    ui.LowPart = ft.dwLowDateTime;
    ui.HighPart = ft.dwHighDateTime;
    return static_cast<int64_t>(ui.QuadPart / 864000000000ULL);
}

static SYSTEMTIME DaysToSystemTime(int64_t days) {
    ULARGE_INTEGER ui;
    ui.QuadPart = static_cast<ULONGLONG>(days) * 864000000000ULL;
    FILETIME ft = { ui.LowPart, ui.HighPart };
    SYSTEMTIME st = {};
    FileTimeToSystemTime(&ft, &st);
    return st;
}

static const wchar_t* WeekdayName(int dow) {
    static const wchar_t* ru[] = { L"Вс", L"Пн", L"Вт", L"Ср", L"Чт", L"Пт", L"Сб" };
    static const wchar_t* en[] = { L"Sun", L"Mon", L"Tue", L"Wed", L"Thu", L"Fri", L"Sat" };
    if (dow < 0 || dow > 6) return L"";
    return I18n::IsEn() ? en[dow] : ru[dow];
}

static void RecalcDiff() {
    if (!s_hFrom || !s_hTo || !s_hDiffOut) return;
    SYSTEMTIME a = {}, b = {};
    SendMessageW(s_hFrom, DTM_GETSYSTEMTIME, 0, reinterpret_cast<LPARAM>(&a));
    SendMessageW(s_hTo, DTM_GETSYSTEMTIME, 0, reinterpret_cast<LPARAM>(&b));
    int64_t d1 = SystemTimeToDays(a);
    int64_t d2 = SystemTimeToDays(b);
    int64_t diff = d2 - d1;
    s_lastDiffDays = diff;
    int64_t absDiff = diff < 0 ? -diff : diff;

    // Count Mon-Fri business days in (min, max]
    int64_t lo = d1 < d2 ? d1 : d2;
    int64_t hi = d1 < d2 ? d2 : d1;
    int64_t biz = 0;
    if (absDiff <= 36600) {
        for (int64_t d = lo + 1; d <= hi; ++d) {
            SYSTEMTIME cur = DaysToSystemTime(d);
            if (cur.wDayOfWeek >= 1 && cur.wDayOfWeek <= 5) biz++;
        }
    }

    int64_t weeks = absDiff / 7;
    int64_t rem = absDiff % 7;
    std::wstring txt = std::to_wstring(diff) + I18n::TrS(L" дн.  (", L" days  (") +
                       std::to_wstring(weeks) + I18n::TrS(L" нед. ", L" wk ") +
                       std::to_wstring(rem) + I18n::TrS(L" дн.)  •  Рабочих: ", L" d)  •  Workdays: ") +
                       std::to_wstring(biz);
    SetWindowTextW(s_hDiffOut, txt.c_str());
}

static void RecalcAdd() {
    if (!s_hBase || !s_hOffset || !s_hAddOut) return;
    SYSTEMTIME a = {};
    SendMessageW(s_hBase, DTM_GETSYSTEMTIME, 0, reinterpret_cast<LPARAM>(&a));
    wchar_t buf[64] = {};
    GetWindowTextW(s_hOffset, buf, 64);
    int64_t off = 0;
    try { if (buf[0]) off = std::stoll(buf); } catch (...) { off = 0; }
    SYSTEMTIME res = DaysToSystemTime(SystemTimeToDays(a) + off);
    wchar_t out[128];
    swprintf_s(out, L"%02d.%02d.%04d  (%s)", res.wDay, res.wMonth, res.wYear, WeekdayName(res.wDayOfWeek));
    SetWindowTextW(s_hAddOut, out);
}

static bool ParseTimeHMS(const wchar_t* s, int64_t& outSec) {
    outSec = 0;
    int64_t parts[3] = { 0, 0, 0 };
    int count = 0;
    bool neg = false;
    std::wstring cur;
    for (const wchar_t* p = s; ; ++p) {
        if (*p == L'-' && count == 0 && cur.empty()) { neg = true; continue; }
        if (*p == L':' || *p == L'.' || *p == L'\0') {
            if (!cur.empty() && count < 3) {
                try { parts[count++] = std::stoll(cur); } catch (...) { return false; }
                cur.clear();
            }
            if (*p == L'\0') break;
        } else if (iswdigit(*p)) {
            cur += *p;
        } else if (*p != L' ') {
            return false;
        }
    }
    if (count == 0) return false;
    int64_t total = (count == 1) ? parts[0] * 60
                  : (count == 2) ? (parts[0] * 3600 + parts[1] * 60)
                                 : (parts[0] * 3600 + parts[1] * 60 + parts[2]);
    outSec = neg ? -total : total;
    return true;
}

static void RecalcTime() {
    if (!s_hTimeA || !s_hTimeB || !s_hTimeOp || !s_hTimeOut) return;
    wchar_t aBuf[64] = {}, bBuf[64] = {};
    GetWindowTextW(s_hTimeA, aBuf, 64);
    GetWindowTextW(s_hTimeB, bBuf, 64);
    int64_t sa = 0, sb = 0;
    if (!ParseTimeHMS(aBuf, sa) || !ParseTimeHMS(bBuf, sb)) {
        SetWindowTextW(s_hTimeOut, I18n::Tr(L"Формат: ЧЧ:ММ или ЧЧ:ММ:СС", L"Format: HH:MM or HH:MM:SS"));
        s_lastTimeStr.clear();
        return;
    }
    int op = (int)SendMessageW(s_hTimeOp, CB_GETCURSEL, 0, 0);
    int64_t res = (op == 1) ? (sa - sb) : (sa + sb);
    bool neg = res < 0;
    int64_t a = neg ? -res : res;
    int64_t hh = a / 3600;
    int64_t mm = (a % 3600) / 60;
    int64_t ss = a % 60;
    wchar_t tbuf[64];
    swprintf_s(tbuf, L"%s%02lld:%02lld:%02lld", neg ? L"-" : L"", hh, mm, ss);
    s_lastTimeStr = tbuf;
    wchar_t out[128];
    double totalMin = res / 60.0;
    swprintf_s(out, I18n::Tr(L"%s   (%.1f мин / %.2f ч)", L"%s   (%.1f min / %.2f hr)"),
               tbuf, totalMin, res / 3600.0);
    SetWindowTextW(s_hTimeOut, out);
}

static LRESULT CALLBACK DateTimeWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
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
            }

            auto lbl = [&](const wchar_t* t, int x, int y, int w, bool bold = false) {
                HWND h = CreateWindowExW(0, L"STATIC", t, WS_CHILD | WS_VISIBLE, x, y, w, 20, hWnd, nullptr, nullptr, nullptr);
                SendMessageW(h, WM_SETFONT, (WPARAM)(bold ? s_hFontBold : s_hFont), TRUE);
                return h;
            };

            // Section 1: Date difference
            lbl(I18n::Tr(L"1. Разница между датами:", L"1. Difference Between Dates:"), 16, 14, 380, true);
            lbl(I18n::Tr(L"От:", L"From:"), 16, 40, 40);
            s_hFrom = CreateWindowExW(0, DATETIMEPICK_CLASSW, L"", WS_CHILD | WS_VISIBLE | DTS_SHORTDATECENTURYFORMAT,
                60, 38, 130, 24, hWnd, (HMENU)IDC_DT_FROM, nullptr, nullptr);
            SendMessageW(s_hFrom, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            lbl(I18n::Tr(L"До:", L"To:"), 206, 40, 34);
            s_hTo = CreateWindowExW(0, DATETIMEPICK_CLASSW, L"", WS_CHILD | WS_VISIBLE | DTS_SHORTDATECENTURYFORMAT,
                242, 38, 130, 24, hWnd, (HMENU)IDC_DT_TO, nullptr, nullptr);
            SendMessageW(s_hTo, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            HWND hCopyDays = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Копир. дни", L"Copy days"),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 384, 36, 94, 27, hWnd, (HMENU)IDC_DT_COPY_DAYS, nullptr, nullptr);
            SendMessageW(hCopyDays, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            s_hDiffOut = lbl(L"", 16, 68, 462, true);

            // Section 2: Add / subtract days
            lbl(I18n::Tr(L"2. Прибавить / вычесть дни (например, 30 или -14):", L"2. Add / Subtract Days (e.g. 30 or -14):"), 16, 106, 460, true);
            s_hBase = CreateWindowExW(0, DATETIMEPICK_CLASSW, L"", WS_CHILD | WS_VISIBLE | DTS_SHORTDATECENTURYFORMAT,
                16, 132, 140, 24, hWnd, (HMENU)IDC_DT_BASE, nullptr, nullptr);
            SendMessageW(s_hBase, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            s_hOffset = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"30",
                WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 170, 132, 86, 24, hWnd, (HMENU)IDC_DT_OFFSET, nullptr, nullptr);
            SendMessageW(s_hOffset, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            s_hAddOut = lbl(L"", 272, 135, 206, true);

            // Section 3: Time arithmetic
            lbl(I18n::Tr(L"3. Калькулятор времени (ЧЧ:ММ или ЧЧ:ММ:СС):", L"3. Time Calculator (HH:MM or HH:MM:SS):"), 16, 176, 460, true);
            s_hTimeA = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"08:45",
                WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 16, 202, 105, 24, hWnd, (HMENU)IDC_DT_TIME_A, nullptr, nullptr);
            SendMessageW(s_hTimeA, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            s_hTimeOp = CreateWindowExW(0, L"COMBOBOX", L"",
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST, 129, 202, 50, 90, hWnd, (HMENU)IDC_DT_TIME_OP, nullptr, nullptr);
            SendMessageW(s_hTimeOp, WM_SETFONT, (WPARAM)s_hFontBold, TRUE);
            SendMessageW(s_hTimeOp, CB_ADDSTRING, 0, (LPARAM)L"+");
            SendMessageW(s_hTimeOp, CB_ADDSTRING, 0, (LPARAM)L"−");
            SendMessageW(s_hTimeOp, CB_SETCURSEL, 0, 0);

            s_hTimeB = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"01:30",
                WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 187, 202, 105, 24, hWnd, (HMENU)IDC_DT_TIME_B, nullptr, nullptr);
            SendMessageW(s_hTimeB, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            HWND hSendTime = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"↵ В калькулятор", L"↵ Send to calc"),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 304, 200, 174, 27, hWnd, (HMENU)IDC_DT_TIME_SEND, nullptr, nullptr);
            SendMessageW(hSendTime, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            s_hTimeOut = lbl(L"", 16, 234, 462, true);

            HWND hClose = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Закрыть", L"Close"),
                WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 384, 268, 94, 30, hWnd, (HMENU)IDC_DT_CLOSE, nullptr, nullptr);
            SendMessageW(hClose, WM_SETFONT, (WPARAM)s_hFontBold, TRUE);

            RecalcDiff();
            RecalcAdd();
            RecalcTime();
            DialogTheme::ApplyWindowTheme(hWnd);
            return 0;
        }

        case WM_NOTIFY: {
            auto* nm = reinterpret_cast<NMHDR*>(lParam);
            if (nm && (nm->idFrom == IDC_DT_FROM || nm->idFrom == IDC_DT_TO) && nm->code == DTN_DATETIMECHANGE) {
                RecalcDiff();
            } else if (nm && nm->idFrom == IDC_DT_BASE && nm->code == DTN_DATETIMECHANGE) {
                RecalcAdd();
            }
            return 0;
        }

        case WM_COMMAND: {
            int id = LOWORD(wParam);
            int ev = HIWORD(wParam);
            if (id == IDC_DT_OFFSET && ev == EN_CHANGE) { RecalcAdd(); return 0; }
            if ((id == IDC_DT_TIME_A || id == IDC_DT_TIME_B) && ev == EN_CHANGE) { RecalcTime(); return 0; }
            if (id == IDC_DT_TIME_OP && ev == CBN_SELCHANGE) { RecalcTime(); return 0; }
            if (id == IDC_DT_COPY_DAYS) {
                Platform::AutoInsert::CopyToClipboard(hWnd, std::to_wstring(s_lastDiffDays));
                return 0;
            }
            if (id == IDC_DT_TIME_SEND) {
                if (!s_lastTimeStr.empty() && s_onInsert) {
                    s_onInsert(s_lastTimeStr);
                    DestroyWindow(hWnd);
                }
                return 0;
            }
            if (id == IDC_DT_CLOSE) { DestroyWindow(hWnd); return 0; }
            break;
        }

        case WM_CLOSE:
            DestroyWindow(hWnd);
            return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

void DateTimeDialog::Show(HWND hParent, const Storage::Settings& settings, InsertCallback onInsert) {
    s_onInsert = onInsert;
    DialogTheme::SetTheme(settings.theme);

    HINSTANCE hInst = GetModuleHandle(nullptr);
    HICON hIconBig = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR);
    HICON hIconSm = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);

    WNDCLASSEXW wc = { sizeof(WNDCLASSEXW) };
    wc.lpfnWndProc = DateTimeWndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"ZNumLockDateTimeWnd";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = DialogTheme::BgBrush();
    wc.hIcon = hIconBig;
    wc.hIconSm = hIconSm;
    RegisterClassExW(&wc);

    RECT rc = { 0, 0, 496, 314 };
    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE;
    DWORD ex = WS_EX_DLGMODALFRAME | WS_EX_TOPMOST;
    AdjustWindowRectEx(&rc, style, FALSE, ex);
    int w = rc.right - rc.left, h = rc.bottom - rc.top;
    int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;

    HWND hDlg = CreateWindowExW(ex, L"ZNumLockDateTimeWnd",
        I18n::Tr(L"Калькулятор дат и времени — ZNumLock", L"Date & Time Calculator — ZNumLock"),
        style, x, y, w, h, hParent, nullptr, hInst, nullptr);
    if (hIconBig) SendMessageW(hDlg, WM_SETICON, ICON_BIG, (LPARAM)hIconBig);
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
}

} // namespace UI
