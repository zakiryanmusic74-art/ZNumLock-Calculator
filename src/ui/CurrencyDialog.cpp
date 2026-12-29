#include "CurrencyDialog.h"
#include "DialogTheme.h"
#include "../core/I18n.h"
#include "../platform/CurrencyRates.h"
#include "../platform/AutoInsert.h"
#include "../core/Value.h"
#include "../resources/resource.h"
#include <commctrl.h>
#include <string>

namespace UI {

enum {
    IDC_CUR_AMOUNT = 701,
    IDC_CUR_FROM = 702,
    IDC_CUR_TO = 703,
    IDC_CUR_SWAP = 704,
    IDC_CUR_RESULT = 705,
    IDC_CUR_STATUS = 706,
    IDC_CUR_BTN_UPDATE = 707,
    IDC_CUR_BTN_INSERT = 708,
    IDC_CUR_BTN_COPY = 709,
    IDC_CUR_BTN_CLOSE = 710,
    IDC_CUR_LIST = 711
};

static HWND s_hAmount = nullptr;
static HWND s_hFrom = nullptr;
static HWND s_hTo = nullptr;
static HWND s_hResult = nullptr;
static HWND s_hStatus = nullptr;
static HWND s_hList = nullptr;
static HWND s_hTip = nullptr;
static HFONT s_hFont = nullptr;
static HFONT s_hFontBold = nullptr;
static std::wstring s_initAmt;
static std::wstring s_lastResult;
static CurrencyDialog::InsertCallback s_onInsert = nullptr;

static void AddCurTip(HWND hDlg, HWND hCtrl, const wchar_t* text) {
    if (!s_hTip || !hCtrl || !text || !text[0]) return;
    TOOLINFOW ti = {};
    ti.cbSize = TTTOOLINFOW_V2_SIZE;
    ti.uFlags = TTF_SUBCLASS | TTF_IDISHWND;
    ti.hwnd = hDlg;
    ti.uId = reinterpret_cast<UINT_PTR>(hCtrl);
    ti.lpszText = const_cast<LPWSTR>(text);
    SendMessageW(s_hTip, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&ti));
}

static void RefreshRatesList() {
    if (!s_hList) return;
    SendMessageW(s_hList, LB_RESETCONTENT, 0, 0);
    auto& cr = Platform::CurrencyRates::Instance();
    for (const auto& c : cr.GetSupportedCurrencies()) {
        if (c.code == L"USD") continue;
        std::wstring line = L"1 USD = " + Core::Value(c.perUsd).FormatDec(4, true) + L" " + c.code + L"   (" + c.name + L")";
        SendMessageW(s_hList, LB_ADDSTRING, 0, (LPARAM)line.c_str());
    }
    if (s_hStatus) {
        SetWindowTextW(s_hStatus, (I18n::TrS(L"Обновлено: ", L"Updated: ") + cr.GetLastUpdated()).c_str());
    }
}

static void RecalcCurrency() {
    if (!s_hAmount || !s_hFrom || !s_hTo || !s_hResult) return;
    auto& cr = Platform::CurrencyRates::Instance();
    const auto& list = cr.GetSupportedCurrencies();
    int fi = (int)SendMessageW(s_hFrom, CB_GETCURSEL, 0, 0);
    int ti = (int)SendMessageW(s_hTo, CB_GETCURSEL, 0, 0);
    if (fi < 0 || fi >= (int)list.size() || ti < 0 || ti >= (int)list.size()) return;

    wchar_t buf[128] = {};
    GetWindowTextW(s_hAmount, buf, 128);
    std::wstring clean;
    for (wchar_t ch : buf) {
        if (ch == L'\0') break;
        if (ch == L',') clean += L'.';
        else if (ch != L' ' && ch != L'\u00A0' && ch != L'\u202F') clean += ch;
    }

    double amt = 0.0;
    try {
        if (!clean.empty()) amt = std::stod(clean);
    } catch (...) {
        SetWindowTextW(s_hResult, I18n::Tr(L"Некорректная сумма", L"Invalid amount"));
        s_lastResult.clear();
        return;
    }

    double conv = cr.Convert(amt, list[fi].code, list[ti].code);
    s_lastResult = Core::Value(conv).FormatDec(2, false);
    std::wstring display = Core::Value(conv).FormatDec(2, true) + L" " + list[ti].code;
    SetWindowTextW(s_hResult, display.c_str());
}

LRESULT CALLBACK CurrencyDialog::CurrencyWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    LRESULT colorRes = 0;
    if (DialogTheme::HandleCtlColor(msg, wParam, lParam, colorRes)) return colorRes;

    switch (msg) {
        case WM_CREATE: {
            if (!s_hFont) {
                s_hFont = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                    CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
                s_hFontBold = CreateFontW(17, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                    CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
            }

            auto lbl = [&](const wchar_t* t, int x, int y, int w) {
                HWND h = CreateWindowExW(0, L"STATIC", t, WS_CHILD | WS_VISIBLE, x, y, w, 18, hWnd, nullptr, nullptr, nullptr);
                SendMessageW(h, WM_SETFONT, (WPARAM)s_hFont, TRUE);
            };

            lbl(I18n::Tr(L"Сумма:", L"Amount:"), 15, 14, 100);
            s_hAmount = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", s_initAmt.empty() ? L"100" : s_initAmt.c_str(),
                WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 15, 34, 130, 25, hWnd, (HMENU)IDC_CUR_AMOUNT, nullptr, nullptr);
            SendMessageW(s_hAmount, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            lbl(I18n::Tr(L"Из валюты:", L"From:"), 155, 14, 140);
            s_hFrom = CreateWindowExW(0, L"COMBOBOX", L"",
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL, 155, 34, 185, 240, hWnd, (HMENU)IDC_CUR_FROM, nullptr, nullptr);
            SendMessageW(s_hFrom, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            HWND hSwap = CreateWindowExW(0, L"BUTTON", L"⇄",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 346, 33, 34, 27, hWnd, (HMENU)IDC_CUR_SWAP, nullptr, nullptr);
            SendMessageW(hSwap, WM_SETFONT, (WPARAM)s_hFontBold, TRUE);

            lbl(I18n::Tr(L"В валюту:", L"To:"), 386, 14, 140);
            s_hTo = CreateWindowExW(0, L"COMBOBOX", L"",
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL, 386, 34, 185, 240, hWnd, (HMENU)IDC_CUR_TO, nullptr, nullptr);
            SendMessageW(s_hTo, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            for (const auto& c : Platform::CurrencyRates::Instance().GetSupportedCurrencies()) {
                SendMessageW(s_hFrom, CB_ADDSTRING, 0, (LPARAM)c.name.c_str());
                SendMessageW(s_hTo, CB_ADDSTRING, 0, (LPARAM)c.name.c_str());
            }
            SendMessageW(s_hFrom, CB_SETCURSEL, 0, 0); // USD
            SendMessageW(s_hTo, CB_SETCURSEL, 2, 0);   // RUB

            s_hResult = CreateWindowExW(0, L"STATIC", L"—",
                WS_CHILD | WS_VISIBLE, 15, 74, 370, 28, hWnd, (HMENU)IDC_CUR_RESULT, nullptr, nullptr);
            SendMessageW(s_hResult, WM_SETFONT, (WPARAM)s_hFontBold, TRUE);

            HWND hUpdate = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"↻ Обновить из интернета", L"↻ Refresh online"),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 390, 72, 181, 28, hWnd, (HMENU)IDC_CUR_BTN_UPDATE, nullptr, nullptr);
            SendMessageW(hUpdate, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            s_hStatus = CreateWindowExW(0, L"STATIC", L"",
                WS_CHILD | WS_VISIBLE, 15, 108, 556, 20, hWnd, (HMENU)IDC_CUR_STATUS, nullptr, nullptr);
            SendMessageW(s_hStatus, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            s_hList = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
                WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_HASSTRINGS, 15, 132, 556, 175, hWnd, (HMENU)IDC_CUR_LIST, nullptr, nullptr);
            SendMessageW(s_hList, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            HWND hIns = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"↵ Вставить в калькулятор", L"↵ Insert into calculator"),
                WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 15, 318, 180, 30, hWnd, (HMENU)IDC_CUR_BTN_INSERT, nullptr, nullptr);
            SendMessageW(hIns, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            HWND hCopy = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Копировать число", L"Copy number"),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 203, 318, 145, 30, hWnd, (HMENU)IDC_CUR_BTN_COPY, nullptr, nullptr);
            SendMessageW(hCopy, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            HWND hClose = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Закрыть", L"Close"),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 480, 318, 91, 30, hWnd, (HMENU)IDC_CUR_BTN_CLOSE, nullptr, nullptr);
            SendMessageW(hClose, WM_SETFONT, (WPARAM)s_hFont, TRUE);

            RefreshRatesList();
            RecalcCurrency();

            s_hTip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr,
                WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
                CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
                hWnd, nullptr, nullptr, nullptr);
            if (s_hTip) {
                SetWindowPos(s_hTip, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
                SendMessageW(s_hTip, TTM_SETDELAYTIME, TTDT_INITIAL, 350);
                SendMessageW(s_hTip, TTM_SETMAXTIPWIDTH, 0, 320);
                AddCurTip(hWnd, s_hAmount, I18n::Tr(L"Введите сумму для конвертации.", L"Enter amount to convert."));
                AddCurTip(hWnd, s_hFrom, I18n::Tr(L"Исходная валюта.", L"Source currency."));
                AddCurTip(hWnd, hSwap, I18n::Tr(L"Поменять валюты местами.", L"Swap currencies."));
                AddCurTip(hWnd, s_hTo, I18n::Tr(L"Валюта назначения.", L"Target currency."));
                AddCurTip(hWnd, hUpdate, I18n::Tr(L"Загрузить актуальные курсы с open.er-api.com (WinHTTP, таймаут 4 сек) и сохранить в локальный кэш.", L"Fetch live rates from open.er-api.com (WinHTTP, 4s timeout) and save to local cache."));
                AddCurTip(hWnd, s_hList, I18n::Tr(L"Справочник всех загруженных курсов относительно 1 USD.", L"Reference list of all loaded rates relative to 1 USD."));
                AddCurTip(hWnd, hIns, I18n::Tr(L"Подставить пересчитанную сумму в поле ввода калькулятора.", L"Insert the converted amount into the calculator input."));
                AddCurTip(hWnd, hCopy, I18n::Tr(L"Скопировать результат в буфер обмена.", L"Copy result to clipboard."));
                AddCurTip(hWnd, hClose, I18n::Tr(L"Закрыть окно курсов валют.", L"Close currency converter window."));
            }
            DialogTheme::ApplyWindowTheme(hWnd);
            return 0;
        }

        case WM_COMMAND: {
            int id = LOWORD(wParam);
            int ev = HIWORD(wParam);
            if ((id == IDC_CUR_AMOUNT && ev == EN_CHANGE) ||
                ((id == IDC_CUR_FROM || id == IDC_CUR_TO) && ev == CBN_SELCHANGE)) {
                RecalcCurrency();
                return 0;
            }
            if (id == IDC_CUR_SWAP) {
                int fi = (int)SendMessageW(s_hFrom, CB_GETCURSEL, 0, 0);
                int ti = (int)SendMessageW(s_hTo, CB_GETCURSEL, 0, 0);
                SendMessageW(s_hFrom, CB_SETCURSEL, ti, 0);
                SendMessageW(s_hTo, CB_SETCURSEL, fi, 0);
                RecalcCurrency();
                return 0;
            }
            if (id == IDC_CUR_BTN_UPDATE) {
                SetWindowTextW(s_hStatus, I18n::Tr(L"Обновление курсов...", L"Refreshing rates..."));
                UpdateWindow(s_hStatus);
                std::wstring msg;
                bool ok = Platform::CurrencyRates::Instance().FetchOnline(msg);
                RefreshRatesList();
                RecalcCurrency();
                MessageBoxW(hWnd, msg.c_str(), I18n::Tr(L"Курсы валют", L"Exchange Rates"), MB_OK | (ok ? MB_ICONINFORMATION : MB_ICONWARNING));
                return 0;
            }
            if (id == IDC_CUR_BTN_INSERT) {
                if (!s_lastResult.empty() && s_onInsert) {
                    s_onInsert(s_lastResult);
                    DestroyWindow(hWnd);
                }
                return 0;
            }
            if (id == IDC_CUR_BTN_COPY) {
                if (!s_lastResult.empty()) Platform::AutoInsert::CopyToClipboard(hWnd, s_lastResult);
                return 0;
            }
            if (id == IDC_CUR_BTN_CLOSE) {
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

void CurrencyDialog::Show(HWND hParent, const std::wstring& initialAmount, InsertCallback onInsert) {
    s_initAmt = initialAmount;
    s_lastResult.clear();
    s_onInsert = onInsert;

    HINSTANCE hInst = GetModuleHandle(nullptr);
    HICON hIconBig = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR);
    HICON hIconSm = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);

    WNDCLASSEXW wc = { sizeof(WNDCLASSEXW) };
    wc.lpfnWndProc = CurrencyWndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"ZNumLockCurrencyWnd";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = DialogTheme::BgBrush();
    wc.hIcon = hIconBig;
    wc.hIconSm = hIconSm;
    RegisterClassExW(&wc);

    RECT rc = { 0, 0, 586, 362 };
    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE;
    DWORD ex = WS_EX_DLGMODALFRAME | WS_EX_TOPMOST;
    AdjustWindowRectEx(&rc, style, FALSE, ex);
    int w = rc.right - rc.left, h = rc.bottom - rc.top;
    int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;

    HWND hDlg = CreateWindowExW(ex, L"ZNumLockCurrencyWnd",
        I18n::Tr(L"Курсы валют и конвертер — ZNumLock Calculator", L"Currency Rates & Converter — ZNumLock Calculator"),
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
