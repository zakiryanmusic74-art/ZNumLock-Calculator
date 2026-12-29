#include "SplitDialog.h"
#include "DialogTheme.h"
#include "../core/I18n.h"
#include "../core/Value.h"
#include "../platform/AutoInsert.h"
#include "../resources/resource.h"
#include <cmath>
#include <string>

namespace UI {

enum {
    IDC_SP_AMOUNT = 941,
    IDC_SP_TIP = 942,
    IDC_SP_PEOPLE = 943,
    IDC_SP_ROUND = 944,
    IDC_SP_OUT_TIP = 945,
    IDC_SP_OUT_TOTAL = 946,
    IDC_SP_OUT_EACH = 947,
    IDC_SP_COPY = 948,
    IDC_SP_SEND = 949,
    IDC_SP_CLOSE = 950
};

static HWND s_hAmt = nullptr, s_hTip = nullptr, s_hPpl = nullptr, s_hRound = nullptr;
static HWND s_hOutTip = nullptr, s_hOutTotal = nullptr, s_hOutEach = nullptr;
static HFONT s_hFont = nullptr, s_hFontBold = nullptr, s_hFontBig = nullptr;
static std::wstring s_initAmt, s_lastEach, s_lastSummary;
static SplitDialog::InsertCallback s_onInsert = nullptr;

static double ParseDoubleLoose(HWND h) {
    wchar_t buf[128] = {};
    GetWindowTextW(h, buf, 128);
    std::wstring clean;
    for (wchar_t c : buf) {
        if (c == L'\0') break;
        if (c == L',') clean += L'.';
        else if (c != L' ' && c != L'\u00A0' && c != L'\u202F' && c != L'%') clean += c;
    }
    try { return clean.empty() ? 0.0 : std::stod(clean); } catch (...) { return 0.0; }
}

static void RecalcSplit() {
    if (!s_hAmt || !s_hTip || !s_hPpl || !s_hRound) return;
    double amt = ParseDoubleLoose(s_hAmt);
    double tipPct = ParseDoubleLoose(s_hTip);
    int people = static_cast<int>(std::round(ParseDoubleLoose(s_hPpl)));
    if (people < 1) people = 1;
    if (tipPct < 0.0) tipPct = 0.0;

    double tip = amt * tipPct / 100.0;
    double total = amt + tip;
    double each = total / people;

    static const double steps[] = { 0.0, 1.0, 10.0, 50.0, 100.0 };
    int rIdx = (int)SendMessageW(s_hRound, CB_GETCURSEL, 0, 0);
    if (rIdx > 0 && rIdx < 5) {
        double st = steps[rIdx];
        each = std::ceil(each / st) * st;
    }

    auto fmt = [](double v) { return Core::Value(v).FormatDec(2, true); };
    SetWindowTextW(s_hOutTip, (I18n::TrS(L"Чаевые: ", L"Tip: ") + fmt(tip)).c_str());
    SetWindowTextW(s_hOutTotal, (I18n::TrS(L"Итого: ", L"Total: ") + fmt(total)).c_str());
    SetWindowTextW(s_hOutEach, (I18n::TrS(L"С человека: ", L"Per person: ") + fmt(each)).c_str());

    s_lastEach = Core::Value(each).FormatDec(2, false);
    s_lastSummary = I18n::TrS(L"Счёт: ", L"Bill: ") + fmt(amt) +
                    I18n::TrS(L", чаевые ", L", tip ") + Core::Value(tipPct).FormatDec(-1, false) + L"% (" + fmt(tip) + L")" +
                    I18n::TrS(L", итого: ", L", total: ") + fmt(total) +
                    I18n::TrS(L", на ", L", split ") + std::to_wstring(people) +
                    I18n::TrS(L" чел. = ", L" ways = ") + fmt(each);
}

static LRESULT CALLBACK SplitWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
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
                s_hFontBig = CreateFontW(19, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                    CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
            }
            auto lbl = [&](const wchar_t* t, int x, int y, int w, HFONT f = nullptr) {
                HWND h = CreateWindowExW(0, L"STATIC", t, WS_CHILD | WS_VISIBLE, x, y, w, 24, hWnd, nullptr, nullptr, nullptr);
                SendMessageW(h, WM_SETFONT, (WPARAM)(f ? f : s_hFont), TRUE);
                return h;
            };

            lbl(I18n::Tr(L"Сумма счёта:", L"Bill amount:"), 16, 16, 130);
            s_hAmt = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", s_initAmt.empty() ? L"1000" : s_initAmt.c_str(),
                WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 16, 38, 170, 24, hWnd, (HMENU)IDC_SP_AMOUNT, nullptr, nullptr);
            SendMessageW(s_hAmt, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            lbl(I18n::Tr(L"Чаевые (%):", L"Tip (%):"), 204, 16, 100);
            s_hTip = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"10",
                WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 204, 38, 86, 24, hWnd, (HMENU)IDC_SP_TIP, nullptr, nullptr);
            SendMessageW(s_hTip, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            lbl(I18n::Tr(L"Человек:", L"People:"), 306, 16, 80);
            s_hPpl = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"2",
                WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 306, 38, 82, 24, hWnd, (HMENU)IDC_SP_PEOPLE, nullptr, nullptr);
            SendMessageW(s_hPpl, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            lbl(I18n::Tr(L"Округление доли (вверх):", L"Round share (up):"), 16, 74, 180);
            s_hRound = CreateWindowExW(0, L"COMBOBOX", L"",
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST, 204, 71, 184, 160, hWnd, (HMENU)IDC_SP_ROUND, nullptr, nullptr);
            SendMessageW(s_hRound, WM_SETFONT, (WPARAM)s_hFont, TRUE);
            SendMessageW(s_hRound, CB_ADDSTRING, 0, (LPARAM)I18n::Tr(L"Без округления", L"No rounding"));
            SendMessageW(s_hRound, CB_ADDSTRING, 0, (LPARAM)I18n::Tr(L"До 1", L"To nearest 1"));
            SendMessageW(s_hRound, CB_ADDSTRING, 0, (LPARAM)I18n::Tr(L"До 10", L"To nearest 10"));
            SendMessageW(s_hRound, CB_ADDSTRING, 0, (LPARAM)I18n::Tr(L"До 50", L"To nearest 50"));
            SendMessageW(s_hRound, CB_ADDSTRING, 0, (LPARAM)I18n::Tr(L"До 100", L"To nearest 100"));
            SendMessageW(s_hRound, CB_SETCURSEL, 0, 0);

            s_hOutTip = lbl(L"", 16, 112, 372, s_hFont);
            s_hOutTotal = lbl(L"", 16, 134, 372, s_hFontBold);
            s_hOutEach = lbl(L"", 16, 162, 372, s_hFontBig);

            HWND hSend = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"↵ В калькулятор", L"↵ Send share"),
                WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 16, 202, 138, 30, hWnd, (HMENU)IDC_SP_SEND, nullptr, nullptr);
            SendMessageW(hSend, WM_SETFONT, (WPARAM)s_hFontBold, TRUE);

            HWND hCopy = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Копировать итог", L"Copy summary"),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 162, 202, 132, 30, hWnd, (HMENU)IDC_SP_COPY, nullptr, nullptr);
            SendMessageW(hCopy, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            HWND hClose = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Закрыть", L"Close"),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 302, 202, 86, 30, hWnd, (HMENU)IDC_SP_CLOSE, nullptr, nullptr);
            SendMessageW(hClose, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            RecalcSplit();
            DialogTheme::ApplyWindowTheme(hWnd);
            return 0;
        }

        case WM_COMMAND: {
            int id = LOWORD(wParam);
            int ev = HIWORD(wParam);
            if (((id == IDC_SP_AMOUNT || id == IDC_SP_TIP || id == IDC_SP_PEOPLE) && ev == EN_CHANGE) ||
                (id == IDC_SP_ROUND && ev == CBN_SELCHANGE)) {
                RecalcSplit();
                return 0;
            }
            if (id == IDC_SP_COPY) {
                Platform::AutoInsert::CopyToClipboard(hWnd, s_lastSummary);
                return 0;
            }
            if (id == IDC_SP_SEND) {
                if (!s_lastEach.empty() && s_onInsert) {
                    s_onInsert(s_lastEach);
                    DestroyWindow(hWnd);
                }
                return 0;
            }
            if (id == IDC_SP_CLOSE) { DestroyWindow(hWnd); return 0; }
            break;
        }

        case WM_CLOSE:
            DestroyWindow(hWnd);
            return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

void SplitDialog::Show(HWND hParent, const Storage::Settings& settings,
                       const std::wstring& initialAmount, InsertCallback onInsert) {
    s_initAmt = initialAmount;
    s_onInsert = onInsert;
    DialogTheme::SetTheme(settings.theme);

    HINSTANCE hInst = GetModuleHandle(nullptr);
    HICON hIconBig = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR);
    HICON hIconSm = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);

    WNDCLASSEXW wc = { sizeof(WNDCLASSEXW) };
    wc.lpfnWndProc = SplitWndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"ZNumLockSplitWnd";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = DialogTheme::BgBrush();
    wc.hIcon = hIconBig;
    wc.hIconSm = hIconSm;
    RegisterClassExW(&wc);

    RECT rc = { 0, 0, 404, 248 };
    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE;
    DWORD ex = WS_EX_DLGMODALFRAME | WS_EX_TOPMOST;
    AdjustWindowRectEx(&rc, style, FALSE, ex);
    int w = rc.right - rc.left, h = rc.bottom - rc.top;
    int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;

    HWND hDlg = CreateWindowExW(ex, L"ZNumLockSplitWnd",
        I18n::Tr(L"Сплит счёта и чаевые — ZNumLock", L"Bill Split & Tip — ZNumLock"),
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
