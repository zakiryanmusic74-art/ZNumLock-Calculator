#include "SettingsDialog.h"
#include "DialogTheme.h"
#include "../core/I18n.h"
#include "../platform/Autostart.h"
#include "../resources/resource.h"
#include <commctrl.h>
#include <vector>
#include <string>

namespace UI {

static Storage::Settings* s_pSettings = nullptr;
static SettingsDialog::ApplyCallback s_applyCb = nullptr;
static bool s_result = false;
static bool s_capturingKey = false;
static HHOOK s_hKeyHook = nullptr;

// Control IDs
enum {
    IDC_RADIO_INSERT_SINGLE = 200,
    IDC_RADIO_INSERT_DOUBLE = 201,
    IDC_RADIO_NUMLOCK_SINGLE = 202,
    IDC_RADIO_NUMLOCK_DOUBLE = 203,
    IDC_RADIO_CUSTOM = 204,
    IDC_CHK_MOD_CTRL = 220,
    IDC_CHK_MOD_ALT = 221,
    IDC_CHK_MOD_SHIFT = 222,
    IDC_CHK_MOD_WIN = 223,
    IDC_COMBO_KEY = 224,
    IDC_BTN_CAPTURE = 225,
    IDC_LBL_HOTKEY_PREVIEW = 226,
    IDC_CHECK_AUTO_INSERT = 205,
    IDC_CHECK_AUTO_CLIPBOARD = 206,
    IDC_CHECK_AUTO_EXEC = 207,
    IDC_CHECK_ALWAYS_ON_TOP = 208,
    IDC_CHECK_SMART_DOT = 209,
    IDC_CHECK_GROUP_DIGITS = 210,
    IDC_COMBO_THEME = 211,
    IDC_COMBO_VIEW = 214,
    IDC_BTN_OK = 212,
    IDC_BTN_CANCEL = 213,
    IDC_COMBO_SCALE = 227,
    IDC_CHECK_START_HIDDEN = 228,
    IDC_CHECK_DECIMAL_COMMA = 229,
    IDC_COMBO_PRECISION = 230,
    IDC_CHECK_AUTOSTART = 231,
    IDC_CHECK_SEQUENTIAL = 232,
    IDC_CHECK_EXTRA_HOTKEYS = 233,
    IDC_COMBO_OPACITY = 234,
    IDC_COMBO_VAT_RATE = 235,
    IDC_COMBO_WORDS_CUR = 236,
    IDC_COMBO_SUFFIX = 237,
    IDC_SLIDER_OPACITY = 238,
    IDC_LBL_OPACITY_VAL = 239,
    IDC_COMBO_LANGUAGE = 240,
    IDC_CHECK_UPDATES = 241
};

static HWND s_hRadioInsertSingle = nullptr;
static HWND s_hRadioInsertDouble = nullptr;
static HWND s_hRadioSingle = nullptr;
static HWND s_hRadioDouble = nullptr;
static HWND s_hRadioCustom = nullptr;
static HWND s_hChkModCtrl = nullptr;
static HWND s_hChkModAlt = nullptr;
static HWND s_hChkModShift = nullptr;
static HWND s_hChkModWin = nullptr;
static HWND s_hComboKey = nullptr;
static HWND s_hBtnCapture = nullptr;
static HWND s_hLblHotkeyPreview = nullptr;

static HWND s_hChkAutoInsert = nullptr;
static HWND s_hChkAutoClip = nullptr;
static HWND s_hChkAutoExec = nullptr;
static HWND s_hChkAlwaysOnTop = nullptr;
static HWND s_hChkSmartDot = nullptr;
static HWND s_hChkGroupDigits = nullptr;
static HWND s_hChkStartHidden = nullptr;
static HWND s_hChkDecimalComma = nullptr;
static HWND s_hCmbPrecision = nullptr;
static HWND s_hChkAutostart = nullptr;
static HWND s_hChkSequential = nullptr;
static HWND s_hChkExtraHotkeys = nullptr;
static HWND s_hSliderOpacity = nullptr;
static HWND s_hLblOpacityVal = nullptr;
static HWND s_hCmbVatRate = nullptr;
static HWND s_hCmbWordsCur = nullptr;
static HWND s_hCmbSuffix = nullptr;
static HWND s_hCmbLanguage = nullptr;
static HWND s_hChkUpdates = nullptr;
static HWND s_hCmbTheme = nullptr;
static HWND s_hCmbView = nullptr;
static HWND s_hCmbScale = nullptr;
static HWND s_hToolTip = nullptr;
static HWND s_hParentWnd = nullptr;
static int s_origOpacity = 100;
static HFONT s_hDlgFont = nullptr;
static HFONT s_hDlgBoldFont = nullptr;

static const wchar_t* s_suffixValues[] = {
    L"",
    L"₽", L"₸", L"$", L"€", L"¥", L"£", L"BYN", L"₴", L"UZS", L"KGS", L"AED", L"TRY", L"руб.", L"тг.",
    L"%", L"‰", L"°", L"рад",
    L"мм", L"см", L"дм", L"м", L"км", L"дюйм",
    L"мм²", L"см²", L"м²", L"га", L"км²",
    L"мм³", L"см³", L"м³", L"мл", L"л",
    L"мг", L"г", L"кг", L"ц", L"т",
    L"Вт", L"кВт", L"МВт", L"кВт·ч", L"В", L"А", L"Ом", L"Гц",
    L"Па", L"кПа", L"МПа", L"бар", L"Н", L"кН", L"Дж", L"кДж", L"кал", L"ккал", L"°C", L"K",
    L"м/с", L"км/ч", L"об/мин",
    L"бит", L"Б", L"КБ", L"МБ", L"ГБ", L"ТБ",
    L"шт.", L"уп.", L"кор.", L"пал.", L"рул.", L"пог. м", L"компл.",
    L"с", L"мин", L"ч", L"сут.", L"мес.", L"год"
};

static const wchar_t* s_wordsCurrenciesRu[] = {
    L"Без валюты",
    L"Рубли (₽)",
    L"Тенге (₸)",
    L"Доллары США ($)",
    L"Евро (€)",
    L"Юани (¥)",
    L"Белорусские рубли (BYN)",
    L"Гривны (₴)",
    L"Узбекские сумы (UZS)",
    L"Киргизские сомы (KGS)",
    L"Фунты стерлингов (£)",
    L"Дирхамы ОАЭ (AED)",
    L"Турецкие лиры (TRY)"
};

static const wchar_t* s_wordsCurrenciesEn[] = {
    L"No currency",
    L"Russian Rubles (₽)",
    L"Kazakhstani Tenge (₸)",
    L"US Dollars ($)",
    L"Euros (€)",
    L"Chinese Yuan (¥)",
    L"Belarusian Rubles (BYN)",
    L"Ukrainian Hryvnia (₴)",
    L"Uzbekistani Sum (UZS)",
    L"Kyrgyzstani Som (KGS)",
    L"British Pounds (£)",
    L"UAE Dirhams (AED)",
    L"Turkish Lira (TRY)"
};

static const wchar_t* s_vatPresets[] = {
    L"0", L"5", L"7", L"10", L"12", L"16", L"18", L"20", L"22"
};

static void PreviewParentOpacity(int pct) {
    if (!s_hParentWnd || !IsWindow(s_hParentWnd)) return;
    if (pct < 30) pct = 30;
    if (pct > 100) pct = 100;
    LONG_PTR ex = GetWindowLongPtrW(s_hParentWnd, GWL_EXSTYLE);
    if (pct < 100) {
        SetWindowLongPtrW(s_hParentWnd, GWL_EXSTYLE, ex | WS_EX_LAYERED);
        SetLayeredWindowAttributes(s_hParentWnd, 0, static_cast<BYTE>((pct * 255) / 100), LWA_ALPHA);
    } else if (ex & WS_EX_LAYERED) {
        SetLayeredWindowAttributes(s_hParentWnd, 0, 255, LWA_ALPHA);
        SetWindowLongPtrW(s_hParentWnd, GWL_EXSTYLE, ex & ~WS_EX_LAYERED);
    }
}

static void AddSettingsTooltip(HWND hDlg, HWND hCtrl, const wchar_t* text) {
    if (!s_hToolTip || !hCtrl || !text || !text[0]) return;
    auto regHwnd = [&](HWND target) {
        TOOLINFOW ti = {};
        ti.cbSize = TTTOOLINFOW_V2_SIZE;
        ti.uFlags = TTF_SUBCLASS | TTF_IDISHWND;
        ti.hwnd = hDlg;
        ti.uId = reinterpret_cast<UINT_PTR>(target);
        ti.lpszText = const_cast<LPWSTR>(text);
        SendMessageW(s_hToolTip, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&ti));
    };
    regHwnd(hCtrl);
    // For editable comboboxes, also attach tooltip to the inner edit control
    HWND hChild = GetWindow(hCtrl, GW_CHILD);
    if (hChild) regHwnd(hChild);
}

struct KeyEntry {
    const wchar_t* name;
    UINT vk;
};

static const KeyEntry s_keyTable[] = {
    { L"Insert", VK_INSERT },
    { L"A", 'A' }, { L"B", 'B' }, { L"C", 'C' }, { L"D", 'D' }, { L"E", 'E' },
    { L"F", 'F' }, { L"G", 'G' }, { L"H", 'H' }, { L"I", 'I' }, { L"J", 'J' },
    { L"K", 'K' }, { L"L", 'L' }, { L"M", 'M' }, { L"N", 'N' }, { L"O", 'O' },
    { L"P", 'P' }, { L"Q", 'Q' }, { L"R", 'R' }, { L"S", 'S' }, { L"T", 'T' },
    { L"U", 'U' }, { L"V", 'V' }, { L"W", 'W' }, { L"X", 'X' }, { L"Y", 'Y' }, { L"Z", 'Z' },
    { L"0", '0' }, { L"1", '1' }, { L"2", '2' }, { L"3", '3' }, { L"4", '4' },
    { L"5", '5' }, { L"6", '6' }, { L"7", '7' }, { L"8", '8' }, { L"9", '9' },
    { L"F1", VK_F1 }, { L"F2", VK_F2 }, { L"F3", VK_F3 }, { L"F4", VK_F4 },
    { L"F5", VK_F5 }, { L"F6", VK_F6 }, { L"F7", VK_F7 }, { L"F8", VK_F8 },
    { L"F9", VK_F9 }, { L"F10", VK_F10 }, { L"F11", VK_F11 }, { L"F12", VK_F12 },
    { L"Пробел (Space)", VK_SPACE }, { L"Tab", VK_TAB },
    { L"Pause / Break", VK_PAUSE }, { L"Delete", VK_DELETE },
    { L"Home", VK_HOME }, { L"End", VK_END }, { L"Page Up", VK_PRIOR }, { L"Page Down", VK_NEXT },
    { L"NumPad *", VK_MULTIPLY }, { L"NumPad +", VK_ADD }, { L"NumPad -", VK_SUBTRACT },
    { L"NumPad /", VK_DIVIDE }, { L"~ (Tilde)", VK_OEM_3 }
};

static std::wstring FormatHotkeyString(UINT mods, UINT vk) {
    std::wstring s;
    if (mods & MOD_WIN) s += L"Win + ";
    if (mods & MOD_CONTROL) s += L"Ctrl + ";
    if (mods & MOD_ALT) s += L"Alt + ";
    if (mods & MOD_SHIFT) s += L"Shift + ";

    for (const auto& k : s_keyTable) {
        if (k.vk == vk) {
            if (vk == VK_SPACE) s += I18n::Tr(L"Пробел (Space)", L"Space");
            else if (vk == VK_OEM_3) s += I18n::Tr(L"~ (Тильда)", L"~ (Tilde)");
            else s += k.name;
            return s;
        }
    }
    wchar_t buf[32];
    swprintf_s(buf, I18n::Tr(L"Клавиша 0x%X", L"Key 0x%X"), vk);
    return s + buf;
}

static void UpdateHotkeyPreview() {
    if (!s_hLblHotkeyPreview) return;
    UINT mods = 0;
    if (SendMessageW(s_hChkModWin, BM_GETCHECK, 0, 0) == BST_CHECKED) mods |= MOD_WIN;
    if (SendMessageW(s_hChkModCtrl, BM_GETCHECK, 0, 0) == BST_CHECKED) mods |= MOD_CONTROL;
    if (SendMessageW(s_hChkModAlt, BM_GETCHECK, 0, 0) == BST_CHECKED) mods |= MOD_ALT;
    if (SendMessageW(s_hChkModShift, BM_GETCHECK, 0, 0) == BST_CHECKED) mods |= MOD_SHIFT;

    int sel = static_cast<int>(SendMessageW(s_hComboKey, CB_GETCURSEL, 0, 0));
    UINT vk = VK_INSERT;
    if (sel >= 0 && sel < _countof(s_keyTable)) {
        vk = s_keyTable[sel].vk;
    }

    std::wstring str = I18n::TrS(L"Текущая комбинация: ", L"Current shortcut: ") + FormatHotkeyString(mods, vk);
    SetWindowTextW(s_hLblHotkeyPreview, str.c_str());
}

static HWND s_hDlgWnd = nullptr;

static LRESULT CALLBACK CaptureKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION && s_capturingKey && (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN)) {
        auto* pKbd = reinterpret_cast<KBDLLHOOKSTRUCT*>(lParam);
        UINT vk = pKbd->vkCode;

        // Skip standalone modifier presses
        if (vk != VK_CONTROL && vk != VK_LCONTROL && vk != VK_RCONTROL &&
            vk != VK_MENU && vk != VK_LMENU && vk != VK_RMENU &&
            vk != VK_SHIFT && vk != VK_LSHIFT && vk != VK_RSHIFT &&
            vk != VK_LWIN && vk != VK_RWIN) {

            // Detect held modifiers
            UINT mods = 0;
            if (GetAsyncKeyState(VK_CONTROL) & 0x8000) mods |= MOD_CONTROL;
            if (GetAsyncKeyState(VK_MENU) & 0x8000) mods |= MOD_ALT;
            if (GetAsyncKeyState(VK_SHIFT) & 0x8000) mods |= MOD_SHIFT;
            if ((GetAsyncKeyState(VK_LWIN) & 0x8000) || (GetAsyncKeyState(VK_RWIN) & 0x8000)) mods |= MOD_WIN;

            // Update UI controls
            SendMessageW(s_hChkModCtrl, BM_SETCHECK, (mods & MOD_CONTROL) ? BST_CHECKED : BST_UNCHECKED, 0);
            SendMessageW(s_hChkModAlt, BM_SETCHECK, (mods & MOD_ALT) ? BST_CHECKED : BST_UNCHECKED, 0);
            SendMessageW(s_hChkModShift, BM_SETCHECK, (mods & MOD_SHIFT) ? BST_CHECKED : BST_UNCHECKED, 0);
            SendMessageW(s_hChkModWin, BM_SETCHECK, (mods & MOD_WIN) ? BST_CHECKED : BST_UNCHECKED, 0);

            // Select key in combo if available
            int foundIdx = -1;
            for (int i = 0; i < _countof(s_keyTable); ++i) {
                if (s_keyTable[i].vk == vk) {
                    foundIdx = i;
                    break;
                }
            }
            if (foundIdx >= 0) {
                SendMessageW(s_hComboKey, CB_SETCURSEL, foundIdx, 0);
            }

            // Uncheck standard radios, check Custom
            SendMessageW(s_hRadioInsertSingle, BM_SETCHECK, BST_UNCHECKED, 0);
            SendMessageW(s_hRadioInsertDouble, BM_SETCHECK, BST_UNCHECKED, 0);
            SendMessageW(s_hRadioSingle, BM_SETCHECK, BST_UNCHECKED, 0);
            SendMessageW(s_hRadioDouble, BM_SETCHECK, BST_UNCHECKED, 0);
            SendMessageW(s_hRadioCustom, BM_SETCHECK, BST_CHECKED, 0);

            // Stop capturing
            s_capturingKey = false;
            SetWindowTextW(s_hBtnCapture, I18n::Tr(L"Захватить нажатие", L"Capture key"));
            if (s_hKeyHook) {
                UnhookWindowsHookEx(s_hKeyHook);
                s_hKeyHook = nullptr;
            }

            UpdateHotkeyPreview();
            return 1; // Swallow key
        }
    }
    return CallNextHookEx(s_hKeyHook, nCode, wParam, lParam);
}

static LRESULT CALLBACK SettingsWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    LRESULT colorRes = 0;
    if (DialogTheme::HandleCtlColor(msg, wParam, lParam, colorRes)) return colorRes;

    switch (msg) {
        case WM_CREATE: {
            s_hDlgWnd = hWnd;
            if (!s_hDlgFont) {
                s_hDlgFont = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, 
                                         DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, 
                                         CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
                s_hDlgBoldFont = CreateFontW(15, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, 
                                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, 
                                             CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
            }
            HFONT hFont = s_hDlgFont;

            auto createLabel = [&](const wchar_t* text, int x, int y, int w, int h, bool bold = false) {
                HWND hStatic = CreateWindowExW(0, L"STATIC", text, WS_CHILD | WS_VISIBLE, 
                                               x, y, w, h, hWnd, nullptr, nullptr, nullptr);
                SendMessageW(hStatic, WM_SETFONT, (WPARAM)(bold ? s_hDlgBoldFont : hFont), TRUE);
                return hStatic;
            };

            // Section 1: Hotkey mode
            createLabel(I18n::Tr(L"1. Режим вызова калькулятора:", L"1. Calculator Hotkey Mode:"), 20, 12, 520, 20, true);

            s_hRadioInsertSingle = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Одиночное нажатие Insert (рекомендуется для ноутбуков)", L"Single Insert press (recommended for laptops)"),
                WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON | WS_GROUP, 25, 36, 510, 24, hWnd, (HMENU)IDC_RADIO_INSERT_SINGLE, nullptr, nullptr);
            SendMessageW(s_hRadioInsertSingle, WM_SETFONT, (WPARAM)hFont, TRUE);

            s_hRadioInsertDouble = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Двойное нажатие Insert", L"Double Insert press"),
                WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON, 25, 62, 510, 24, hWnd, (HMENU)IDC_RADIO_INSERT_DOUBLE, nullptr, nullptr);
            SendMessageW(s_hRadioInsertDouble, WM_SETFONT, (WPARAM)hFont, TRUE);

            s_hRadioSingle = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Одиночное нажатие NumLock (классический режим)", L"Single NumLock press (classic mode)"),
                WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON, 25, 88, 510, 24, hWnd, (HMENU)IDC_RADIO_NUMLOCK_SINGLE, nullptr, nullptr);
            SendMessageW(s_hRadioSingle, WM_SETFONT, (WPARAM)hFont, TRUE);

            s_hRadioDouble = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Двойное нажатие NumLock", L"Double NumLock press"),
                WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON, 25, 114, 510, 24, hWnd, (HMENU)IDC_RADIO_NUMLOCK_DOUBLE, nullptr, nullptr);
            SendMessageW(s_hRadioDouble, WM_SETFONT, (WPARAM)hFont, TRUE);

            s_hRadioCustom = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Пользовательская комбинация клавиш (выберите ниже):", L"Custom hotkey combination (select below):"),
                WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON, 25, 140, 510, 24, hWnd, (HMENU)IDC_RADIO_CUSTOM, nullptr, nullptr);
            SendMessageW(s_hRadioCustom, WM_SETFONT, (WPARAM)hFont, TRUE);

            // Modifiers checkboxes row
            s_hChkModCtrl = CreateWindowExW(0, L"BUTTON", L"Ctrl", 
                WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 45, 168, 55, 22, hWnd, (HMENU)IDC_CHK_MOD_CTRL, nullptr, nullptr);
            SendMessageW(s_hChkModCtrl, WM_SETFONT, (WPARAM)hFont, TRUE);

            s_hChkModAlt = CreateWindowExW(0, L"BUTTON", L"Alt", 
                WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 105, 168, 50, 22, hWnd, (HMENU)IDC_CHK_MOD_ALT, nullptr, nullptr);
            SendMessageW(s_hChkModAlt, WM_SETFONT, (WPARAM)hFont, TRUE);

            s_hChkModShift = CreateWindowExW(0, L"BUTTON", L"Shift", 
                WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 160, 168, 60, 22, hWnd, (HMENU)IDC_CHK_MOD_SHIFT, nullptr, nullptr);
            SendMessageW(s_hChkModShift, WM_SETFONT, (WPARAM)hFont, TRUE);

            s_hChkModWin = CreateWindowExW(0, L"BUTTON", L"Win", 
                WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 225, 168, 55, 22, hWnd, (HMENU)IDC_CHK_MOD_WIN, nullptr, nullptr);
            SendMessageW(s_hChkModWin, WM_SETFONT, (WPARAM)hFont, TRUE);

            // Key Combo Box
            s_hComboKey = CreateWindowExW(0, L"COMBOBOX", L"", 
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL, 290, 167, 130, 220, hWnd, (HMENU)IDC_COMBO_KEY, nullptr, nullptr);
            SendMessageW(s_hComboKey, WM_SETFONT, (WPARAM)hFont, TRUE);

            for (const auto& k : s_keyTable) {
                const wchar_t* label = k.name;
                if (k.vk == VK_SPACE) label = I18n::Tr(L"Пробел (Space)", L"Space");
                else if (k.vk == VK_OEM_3) label = I18n::Tr(L"~ (Тильда)", L"~ (Tilde)");
                SendMessageW(s_hComboKey, CB_ADDSTRING, 0, (LPARAM)label);
            }

            // Interactive capture button
            s_hBtnCapture = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Захватить нажатие", L"Capture key"),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 428, 166, 130, 25, hWnd, (HMENU)IDC_BTN_CAPTURE, nullptr, nullptr);
            SendMessageW(s_hBtnCapture, WM_SETFONT, (WPARAM)hFont, TRUE);

            s_hLblHotkeyPreview = createLabel(I18n::Tr(L"Текущая комбинация: Insert", L"Current shortcut: Insert"), 45, 198, 500, 20, true);

            // Section 2: Options
            createLabel(I18n::Tr(L"2. Параметры интеграции и вычислений:", L"2. Integration & Calculation Options:"), 20, 230, 520, 20, true);

            s_hChkAutoInsert = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Автовставка результата в активное окно по Enter", L"Auto-insert result into active window on Enter"),
                WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 25, 254, 510, 24, hWnd, (HMENU)IDC_CHECK_AUTO_INSERT, nullptr, nullptr);
            SendMessageW(s_hChkAutoInsert, WM_SETFONT, (WPARAM)hFont, TRUE);

            s_hChkAutoClip = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Автоматически копировать результат в буфер обмена", L"Automatically copy result to clipboard"),
                WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 25, 280, 510, 24, hWnd, (HMENU)IDC_CHECK_AUTO_CLIPBOARD, nullptr, nullptr);
            SendMessageW(s_hChkAutoClip, WM_SETFONT, (WPARAM)hFont, TRUE);

            s_hChkAutoExec = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Автовыполнение функций (AutoExecute при клике)", L"Auto-execute functions on click"),
                WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 25, 306, 510, 24, hWnd, (HMENU)IDC_CHECK_AUTO_EXEC, nullptr, nullptr);
            SendMessageW(s_hChkAutoExec, WM_SETFONT, (WPARAM)hFont, TRUE);

            s_hChkAlwaysOnTop = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Поверх всех окон (Always on Top)", L"Always on Top"),
                WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 25, 332, 510, 24, hWnd, (HMENU)IDC_CHECK_ALWAYS_ON_TOP, nullptr, nullptr);
            SendMessageW(s_hChkAlwaysOnTop, WM_SETFONT, (WPARAM)hFont, TRUE);

            s_hChkSmartDot = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Умная точка на NumPad (независимо от раскладки RU/EN)", L"Smart NumPad dot (independent of keyboard layout)"),
                WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 25, 358, 510, 24, hWnd, (HMENU)IDC_CHECK_SMART_DOT, nullptr, nullptr);
            SendMessageW(s_hChkSmartDot, WM_SETFONT, (WPARAM)hFont, TRUE);

            s_hChkGroupDigits = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Разделять группы разрядов пробелом (1 000 000)", L"Group thousands with spaces (1 000 000)"),
                WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 25, 384, 510, 24, hWnd, (HMENU)IDC_CHECK_GROUP_DIGITS, nullptr, nullptr);
            SendMessageW(s_hChkGroupDigits, WM_SETFONT, (WPARAM)hFont, TRUE);

            s_hChkStartHidden = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Запускать скрытым в трее (ждать горячую клавишу)", L"Start hidden in system tray (wait for hotkey)"),
                WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 25, 410, 510, 24, hWnd, (HMENU)IDC_CHECK_START_HIDDEN, nullptr, nullptr);
            SendMessageW(s_hChkStartHidden, WM_SETFONT, (WPARAM)hFont, TRUE);

            s_hChkDecimalComma = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Отображать дробную часть через запятую (3,14)", L"Use decimal comma (3,14) instead of dot"),
                WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 25, 436, 510, 24, hWnd, (HMENU)IDC_CHECK_DECIMAL_COMMA, nullptr, nullptr);
            SendMessageW(s_hChkDecimalComma, WM_SETFONT, (WPARAM)hFont, TRUE);

            // Section 3: Theme & View
            createLabel(I18n::Tr(L"Точность вывода:", L"Decimal precision:"), 25, 470, 140, 20);
            s_hCmbPrecision = CreateWindowExW(0, L"COMBOBOX", L"",
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL, 170, 467, 350, 200, hWnd, (HMENU)IDC_COMBO_PRECISION, nullptr, nullptr);
            SendMessageW(s_hCmbPrecision, WM_SETFONT, (WPARAM)hFont, TRUE);
            SendMessageW(s_hCmbPrecision, CB_ADDSTRING, 0, (LPARAM)I18n::Tr(L"Автоматически (без лишних нулей)", L"Automatic (trim trailing zeros)"));
            for (int p = 0; p <= 10; ++p) {
                std::wstring lbl = std::to_wstring(p) + I18n::TrS(L" знаков после точки", L" decimal places");
                SendMessageW(s_hCmbPrecision, CB_ADDSTRING, 0, (LPARAM)lbl.c_str());
            }

            createLabel(I18n::Tr(L"Тема оформления:", L"Color theme:"), 25, 500, 140, 20);
            s_hCmbTheme = CreateWindowExW(0, L"COMBOBOX", L"",
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL, 170, 497, 350, 150, hWnd, (HMENU)IDC_COMBO_THEME, nullptr, nullptr);
            SendMessageW(s_hCmbTheme, WM_SETFONT, (WPARAM)hFont, TRUE);
            SendMessageW(s_hCmbTheme, CB_ADDSTRING, 0, (LPARAM)I18n::Tr(L"Классическая Windows (Classic Authentic)", L"Classic Windows (Authentic)"));
            SendMessageW(s_hCmbTheme, CB_ADDSTRING, 0, (LPARAM)I18n::Tr(L"Темная инженерная (Dark Engineering)", L"Dark Engineering"));
            SendMessageW(s_hCmbTheme, CB_ADDSTRING, 0, (LPARAM)I18n::Tr(L"Грифельно-синяя (Slate Blue)", L"Slate Blue"));

            createLabel(I18n::Tr(L"Вид интерфейса:", L"Interface view:"), 25, 530, 140, 20);
            s_hCmbView = CreateWindowExW(0, L"COMBOBOX", L"",
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL, 170, 527, 350, 150, hWnd, (HMENU)IDC_COMBO_VIEW, nullptr, nullptr);
            SendMessageW(s_hCmbView, WM_SETFONT, (WPARAM)hFont, TRUE);
            SendMessageW(s_hCmbView, CB_ADDSTRING, 0, (LPARAM)I18n::Tr(L"Инженерный с историей (как в оригинале)", L"Engineering with History (classic)"));
            SendMessageW(s_hCmbView, CB_ADDSTRING, 0, (LPARAM)I18n::Tr(L"Инженерный (без истории)", L"Engineering (no history)"));
            SendMessageW(s_hCmbView, CB_ADDSTRING, 0, (LPARAM)I18n::Tr(L"Простой (компактный)", L"Simple (compact)"));
            SendMessageW(s_hCmbView, CB_ADDSTRING, 0, (LPARAM)I18n::Tr(L"Программистский (HEX/DEC/OCT/BIN)", L"Programmer (HEX/DEC/OCT/BIN)"));
            SendMessageW(s_hCmbView, CB_ADDSTRING, 0, (LPARAM)I18n::Tr(L"Статистический", L"Statistical"));
            SendMessageW(s_hCmbView, CB_ADDSTRING, 0, (LPARAM)I18n::Tr(L"Финансовый (НДС, кредиты, валюты)", L"Financial (VAT, loans, currencies)"));
            SendMessageW(s_hCmbView, CB_ADDSTRING, 0, (LPARAM)I18n::Tr(L"Перевод величин", L"Unit Converter"));

            createLabel(I18n::Tr(L"Масштаб окна:", L"Window scale:"), 25, 560, 140, 20);
            s_hCmbScale = CreateWindowExW(0, L"COMBOBOX", L"",
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL, 170, 557, 350, 150, hWnd, (HMENU)IDC_COMBO_SCALE, nullptr, nullptr);
            SendMessageW(s_hCmbScale, WM_SETFONT, (WPARAM)hFont, TRUE);
            SendMessageW(s_hCmbScale, CB_ADDSTRING, 0, (LPARAM)I18n::Tr(L"100% (Компактный)", L"100% (Compact)"));
            SendMessageW(s_hCmbScale, CB_ADDSTRING, 0, (LPARAM)I18n::Tr(L"125% (По умолчанию / как в оригинале)", L"125% (Default / classic)"));
            SendMessageW(s_hCmbScale, CB_ADDSTRING, 0, (LPARAM)I18n::Tr(L"150% (Крупный)", L"150% (Large)"));
            SendMessageW(s_hCmbScale, CB_ADDSTRING, 0, (LPARAM)I18n::Tr(L"175% (Очень крупный)", L"175% (Extra large)"));
            SendMessageW(s_hCmbScale, CB_ADDSTRING, 0, (LPARAM)I18n::Tr(L"200% (4K мониторы)", L"200% (4K displays)"));

            // Section 4: Windows & Office (right column)
            createLabel(I18n::Tr(L"4. Windows, Excel и Docs:", L"4. Windows, Excel & Docs:"), 575, 20, 260, 20, true);

            s_hChkAutostart = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Автозапуск вместе с Windows", L"Start with Windows"),
                WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 575, 48, 255, 24, hWnd, (HMENU)IDC_CHECK_AUTOSTART, nullptr, nullptr);
            SendMessageW(s_hChkAutostart, WM_SETFONT, (WPARAM)hFont, TRUE);

            s_hChkSequential = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Считать слева направо (без приоритета)", L"Evaluate left-to-right (no precedence)"),
                WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 575, 76, 260, 24, hWnd, (HMENU)IDC_CHECK_SEQUENTIAL, nullptr, nullptr);
            SendMessageW(s_hChkSequential, WM_SETFONT, (WPARAM)hFont, TRUE);

            s_hChkExtraHotkeys = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Ctrl+Alt+V/E/K (ans, расчёт, строка)", L"Ctrl+Alt+V/E/K (ans, calc, mini bar)"),
                WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 575, 104, 270, 24, hWnd, (HMENU)IDC_CHECK_EXTRA_HOTKEYS, nullptr, nullptr);
            SendMessageW(s_hChkExtraHotkeys, WM_SETFONT, (WPARAM)hFont, TRUE);

            createLabel(I18n::Tr(L"Прозрачность окна:", L"Window opacity:"), 575, 144, 175, 20);
            s_hLblOpacityVal = createLabel(L"100%", 765, 144, 55, 20, true);
            s_hSliderOpacity = CreateWindowExW(0, TRACKBAR_CLASSW, L"",
                WS_CHILD | WS_VISIBLE | TBS_AUTOTICKS | WS_TABSTOP,
                575, 166, 240, 28, hWnd, (HMENU)IDC_SLIDER_OPACITY, nullptr, nullptr);
            SendMessageW(s_hSliderOpacity, TBM_SETRANGE, TRUE, MAKELPARAM(30, 100));
            SendMessageW(s_hSliderOpacity, TBM_SETTICFREQ, 10, 0);

            createLabel(I18n::Tr(L"Ставка НДС (%):", L"VAT rate (%):"), 575, 206, 240, 20);
            s_hCmbVatRate = CreateWindowExW(0, L"COMBOBOX", L"",
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWN | WS_VSCROLL | WS_TABSTOP,
                575, 228, 240, 200, hWnd, (HMENU)IDC_COMBO_VAT_RATE, nullptr, nullptr);
            SendMessageW(s_hCmbVatRate, WM_SETFONT, (WPARAM)hFont, TRUE);
            for (const wchar_t* vp : s_vatPresets) {
                SendMessageW(s_hCmbVatRate, CB_ADDSTRING, 0, (LPARAM)vp);
            }

            createLabel(I18n::Tr(L"Валюта «число прописью»:", L"Number-to-words currency:"), 575, 266, 240, 20);
            s_hCmbWordsCur = CreateWindowExW(0, L"COMBOBOX", L"",
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,
                575, 288, 240, 280, hWnd, (HMENU)IDC_COMBO_WORDS_CUR, nullptr, nullptr);
            SendMessageW(s_hCmbWordsCur, WM_SETFONT, (WPARAM)hFont, TRUE);
            const wchar_t** curArr = I18n::IsEn() ? s_wordsCurrenciesEn : s_wordsCurrenciesRu;
            for (int i = 0; i < _countof(s_wordsCurrenciesRu); ++i) {
                SendMessageW(s_hCmbWordsCur, CB_ADDSTRING, 0, (LPARAM)curArr[i]);
            }

            createLabel(I18n::Tr(L"Суффикс при вставке:", L"Insert suffix:"), 575, 326, 250, 20);
            s_hCmbSuffix = CreateWindowExW(0, L"COMBOBOX", L"",
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,
                575, 348, 240, 320, hWnd, (HMENU)IDC_COMBO_SUFFIX, nullptr, nullptr);
            SendMessageW(s_hCmbSuffix, WM_SETFONT, (WPARAM)hFont, TRUE);
            SendMessageW(s_hCmbSuffix, CB_ADDSTRING, 0, (LPARAM)I18n::Tr(L"(без суффикса)", L"(none)"));
            for (int i = 1; i < _countof(s_suffixValues); ++i) {
                SendMessageW(s_hCmbSuffix, CB_ADDSTRING, 0, (LPARAM)s_suffixValues[i]);
            }

            createLabel(I18n::Tr(L"Язык / Language:", L"Language / Язык:"), 575, 388, 240, 20, true);
            s_hCmbLanguage = CreateWindowExW(0, L"COMBOBOX", L"",
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_TABSTOP,
                575, 410, 240, 120, hWnd, (HMENU)IDC_COMBO_LANGUAGE, nullptr, nullptr);
            SendMessageW(s_hCmbLanguage, WM_SETFONT, (WPARAM)hFont, TRUE);
            SendMessageW(s_hCmbLanguage, CB_ADDSTRING, 0, (LPARAM)L"Русский (Russian)");
            SendMessageW(s_hCmbLanguage, CB_ADDSTRING, 0, (LPARAM)L"English (Английский)");

            s_hChkUpdates = CreateWindowExW(0, L"BUTTON",
                I18n::Tr(L"Проверять обновления при запуске (1 раз в сутки)", L"Check for updates on startup (daily)"),
                WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                575, 448, 265, 24, hWnd, (HMENU)IDC_CHECK_UPDATES, nullptr, nullptr);
            SendMessageW(s_hChkUpdates, WM_SETFONT, (WPARAM)hFont, TRUE);

            // Buttons
            HWND hBtnOk = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Сохранить", L"Save"),
                WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 595, 600, 110, 32, hWnd, (HMENU)IDC_BTN_OK, nullptr, nullptr);
            SendMessageW(hBtnOk, WM_SETFONT, (WPARAM)s_hDlgBoldFont, TRUE);

            HWND hBtnCancel = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Отмена", L"Cancel"),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 715, 600, 100, 32, hWnd, (HMENU)IDC_BTN_CANCEL, nullptr, nullptr);
            SendMessageW(hBtnCancel, WM_SETFONT, (WPARAM)hFont, TRUE);

            // Populate current values
            if (s_pSettings) {
                if (s_pSettings->hotkeyMode == Storage::HotkeyMode::InsertSingle) {
                    SendMessageW(s_hRadioInsertSingle, BM_SETCHECK, BST_CHECKED, 0);
                } else if (s_pSettings->hotkeyMode == Storage::HotkeyMode::InsertDouble) {
                    SendMessageW(s_hRadioInsertDouble, BM_SETCHECK, BST_CHECKED, 0);
                } else if (s_pSettings->hotkeyMode == Storage::HotkeyMode::NumLockSingle) {
                    SendMessageW(s_hRadioSingle, BM_SETCHECK, BST_CHECKED, 0);
                } else if (s_pSettings->hotkeyMode == Storage::HotkeyMode::NumLockDouble) {
                    SendMessageW(s_hRadioDouble, BM_SETCHECK, BST_CHECKED, 0);
                } else {
                    SendMessageW(s_hRadioCustom, BM_SETCHECK, BST_CHECKED, 0);
                }

                SendMessageW(s_hChkModCtrl, BM_SETCHECK, (s_pSettings->customModifiers & MOD_CONTROL) ? BST_CHECKED : BST_UNCHECKED, 0);
                SendMessageW(s_hChkModAlt, BM_SETCHECK, (s_pSettings->customModifiers & MOD_ALT) ? BST_CHECKED : BST_UNCHECKED, 0);
                SendMessageW(s_hChkModShift, BM_SETCHECK, (s_pSettings->customModifiers & MOD_SHIFT) ? BST_CHECKED : BST_UNCHECKED, 0);
                SendMessageW(s_hChkModWin, BM_SETCHECK, (s_pSettings->customModifiers & MOD_WIN) ? BST_CHECKED : BST_UNCHECKED, 0);

                int keyIdx = 0; // Default Insert
                for (int i = 0; i < _countof(s_keyTable); ++i) {
                    if (s_keyTable[i].vk == s_pSettings->customVK) {
                        keyIdx = i;
                        break;
                    }
                }
                SendMessageW(s_hComboKey, CB_SETCURSEL, keyIdx, 0);
                UpdateHotkeyPreview();

                SendMessageW(s_hChkAutoInsert, BM_SETCHECK, s_pSettings->autoInsert ? BST_CHECKED : BST_UNCHECKED, 0);
                SendMessageW(s_hChkAutoClip, BM_SETCHECK, s_pSettings->autoCopyClipboard ? BST_CHECKED : BST_UNCHECKED, 0);
                SendMessageW(s_hChkAutoExec, BM_SETCHECK, s_pSettings->autoExecute ? BST_CHECKED : BST_UNCHECKED, 0);
                SendMessageW(s_hChkAlwaysOnTop, BM_SETCHECK, s_pSettings->alwaysOnTop ? BST_CHECKED : BST_UNCHECKED, 0);
                SendMessageW(s_hChkSmartDot, BM_SETCHECK, s_pSettings->smartNumPadDot ? BST_CHECKED : BST_UNCHECKED, 0);
                SendMessageW(s_hChkGroupDigits, BM_SETCHECK, s_pSettings->groupDigits ? BST_CHECKED : BST_UNCHECKED, 0);
                SendMessageW(s_hChkStartHidden, BM_SETCHECK, s_pSettings->startHidden ? BST_CHECKED : BST_UNCHECKED, 0);
                SendMessageW(s_hChkDecimalComma, BM_SETCHECK, s_pSettings->decimalComma ? BST_CHECKED : BST_UNCHECKED, 0);
                int precSel = (s_pSettings->decimalPrecision < 0) ? 0 : (s_pSettings->decimalPrecision + 1);
                if (precSel > 11) precSel = 11;
                SendMessageW(s_hCmbPrecision, CB_SETCURSEL, precSel, 0);
                SendMessageW(s_hChkAutostart, BM_SETCHECK, Platform::Autostart::IsEnabled() ? BST_CHECKED : BST_UNCHECKED, 0);
                SendMessageW(s_hChkSequential, BM_SETCHECK, s_pSettings->sequentialEval ? BST_CHECKED : BST_UNCHECKED, 0);
                SendMessageW(s_hChkExtraHotkeys, BM_SETCHECK, s_pSettings->enableExtraHotkeys ? BST_CHECKED : BST_UNCHECKED, 0);
                int opac = s_pSettings->opacityPercent;
                if (opac < 30) opac = 30;
                if (opac > 100) opac = 100;
                SendMessageW(s_hSliderOpacity, TBM_SETPOS, TRUE, opac);
                SetWindowTextW(s_hLblOpacityVal, (std::to_wstring(opac) + L"%").c_str());

                wchar_t vatText[32];
                swprintf_s(vatText, L"%g", s_pSettings->vatRate);
                SetWindowTextW(s_hCmbVatRate, vatText);

                SendMessageW(s_hCmbWordsCur, CB_SETCURSEL, s_pSettings->wordsCurrency, 0);

                int sufIdx = 0;
                for (int i = 1; i < _countof(s_suffixValues); ++i) {
                    if (s_pSettings->insertSuffix == s_suffixValues[i]) {
                        sufIdx = i;
                        break;
                    }
                }
                SendMessageW(s_hCmbSuffix, CB_SETCURSEL, sufIdx, 0);
                SendMessageW(s_hCmbLanguage, CB_SETCURSEL, s_pSettings->language == 1 ? 1 : 0, 0);
                SendMessageW(s_hChkUpdates, BM_SETCHECK, s_pSettings->checkUpdates ? BST_CHECKED : BST_UNCHECKED, 0);
                SendMessageW(s_hCmbTheme, CB_SETCURSEL, static_cast<int>(s_pSettings->theme), 0);
                SendMessageW(s_hCmbView, CB_SETCURSEL, static_cast<int>(s_pSettings->viewMode), 0);

                int scaleCur = 1; // 125%
                if (s_pSettings->uiScalePercent <= 100) scaleCur = 0;
                else if (s_pSettings->uiScalePercent <= 125) scaleCur = 1;
                else if (s_pSettings->uiScalePercent <= 150) scaleCur = 2;
                else if (s_pSettings->uiScalePercent <= 175) scaleCur = 3;
                else scaleCur = 4;
                SendMessageW(s_hCmbScale, CB_SETCURSEL, scaleCur, 0);
            }

            // Initialize tooltips for every settings control
            s_hToolTip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr,
                WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
                CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
                hWnd, nullptr, nullptr, nullptr);
            if (s_hToolTip) {
                SetWindowPos(s_hToolTip, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
                SendMessageW(s_hToolTip, TTM_SETDELAYTIME, TTDT_INITIAL, 350);
                SendMessageW(s_hToolTip, TTM_SETDELAYTIME, TTDT_AUTOPOP, 15000);
                SendMessageW(s_hToolTip, TTM_SETMAXTIPWIDTH, 0, 320);

                AddSettingsTooltip(hWnd, s_hRadioInsertSingle, I18n::Tr(L"Одно нажатие клавиши Insert быстро открывает или скрывает калькулятор из любой программы.", L"Single Insert press shows or hides the calculator from any app."));
                AddSettingsTooltip(hWnd, s_hRadioInsertDouble, I18n::Tr(L"Двойное быстрое нажатие Insert вызывает калькулятор, а одиночное работает как обычно.", L"Double-tap Insert toggles the calculator; single press works normally."));
                AddSettingsTooltip(hWnd, s_hRadioSingle, I18n::Tr(L"Классический режим: одно нажатие NumLock открывает или скрывает калькулятор.", L"Classic mode: single NumLock press toggles the calculator."));
                AddSettingsTooltip(hWnd, s_hRadioDouble, I18n::Tr(L"Двойное быстрое нажатие NumLock вызывает калькулятор.", L"Double-tap NumLock toggles the calculator."));
                AddSettingsTooltip(hWnd, s_hRadioCustom, I18n::Tr(L"Включить собственную комбинацию клавиш, заданную ниже.", L"Enable the custom hotkey configured below."));
                AddSettingsTooltip(hWnd, s_hChkModCtrl, I18n::Tr(L"Добавить Ctrl к пользовательской горячей клавише.", L"Include Ctrl in custom hotkey."));
                AddSettingsTooltip(hWnd, s_hChkModAlt, I18n::Tr(L"Добавить Alt к пользовательской горячей клавише.", L"Include Alt in custom hotkey."));
                AddSettingsTooltip(hWnd, s_hChkModShift, I18n::Tr(L"Добавить Shift к пользовательской горячей клавише.", L"Include Shift in custom hotkey."));
                AddSettingsTooltip(hWnd, s_hChkModWin, I18n::Tr(L"Добавить клавишу Win к пользовательской горячей клавише.", L"Include Win key in custom hotkey."));
                AddSettingsTooltip(hWnd, s_hComboKey, I18n::Tr(L"Выберите основную клавишу для вызова калькулятора.", L"Select the main key for the hotkey."));
                AddSettingsTooltip(hWnd, s_hBtnCapture, I18n::Tr(L"Нажмите и сразу задайте нужную комбинацию прямо с клавиатуры.", L"Click and press any key combination on your keyboard."));

                AddSettingsTooltip(hWnd, s_hChkAutoInsert, I18n::Tr(L"После нажатия Enter результат сам впечатается в активный документ (Word, Excel, браузер), а окно скроется.", L"After pressing Enter, types the result into the active app and hides the calculator."));
                AddSettingsTooltip(hWnd, s_hChkAutoClip, I18n::Tr(L"Каждый посчитанный результат автоматически копируется в буфер обмена (Ctrl+V).", L"Automatically copies every calculated result to the clipboard."));
                AddSettingsTooltip(hWnd, s_hChkAutoExec, I18n::Tr(L"При клике по кнопке функции (sin, sqrt...) сразу считает результат для текущего числа.", L"Clicking a function button immediately evaluates it on the current value."));
                AddSettingsTooltip(hWnd, s_hChkAlwaysOnTop, I18n::Tr(L"Удерживает окно калькулятора поверх всех остальных окон.", L"Keeps the calculator window above other windows."));
                AddSettingsTooltip(hWnd, s_hChkSmartDot, I18n::Tr(L"Кнопка разделителя на цифровой клавиатуре всегда вводит точку независимо от раскладки RU/EN.", L"NumPad decimal key always inserts a dot regardless of keyboard layout."));
                AddSettingsTooltip(hWnd, s_hChkGroupDigits, I18n::Tr(L"Разделяет тысячи пробелом для удобного чтения (1 000 000). Продолжать расчёты можно прямо с пробелами.", L"Groups thousands with spaces (1 000 000). Calculations still work seamlessly."));
                AddSettingsTooltip(hWnd, s_hChkStartHidden, I18n::Tr(L"При запуске программы окно не появляется на экране, а сразу ждёт в трее нажатия горячей клавиши.", L"Starts hidden in the system tray waiting for the hotkey."));
                AddSettingsTooltip(hWnd, s_hChkDecimalComma, I18n::Tr(L"Показывать дробную часть через запятую (3,14) вместо точки (3.14).", L"Display decimal separator as comma (3,14) instead of dot (3.14)."));
                AddSettingsTooltip(hWnd, s_hCmbPrecision, I18n::Tr(L"Количество знаков после разделителя в итоговом ответе (или автоматически без лишних нулей).", L"Fixed decimal places or automatic trimming."));
                AddSettingsTooltip(hWnd, s_hCmbTheme, I18n::Tr(L"Цветовая тема оформления главного окна калькулятора.", L"Built-in color theme for the main window."));
                AddSettingsTooltip(hWnd, s_hCmbView, I18n::Tr(L"Набор кнопок и наличие журнала истории на главном экране.", L"Keypad layout and history panel visibility."));
                AddSettingsTooltip(hWnd, s_hCmbScale, I18n::Tr(L"Размер окна и шрифтов калькулятора (удобно для ноутбуков и 4K-мониторов).", L"UI scaling for laptops and high-DPI / 4K monitors."));

                AddSettingsTooltip(hWnd, s_hChkAutostart, I18n::Tr(L"Добавляет калькулятор в автозагрузку текущего пользователя Windows (права администратора не требуются).", L"Adds calculator to current user Windows startup (no admin rights needed)."));
                AddSettingsTooltip(hWnd, s_hChkSequential, I18n::Tr(L"Выкл (по умолчанию): инженерный порядок (2+2*2 = 6). Вкл: строго слева направо (2+2*2 = 8).", L"Off (default): math precedence (2+2*2 = 6). On: left-to-right (2+2*2 = 8)."));
                AddSettingsTooltip(hWnd, s_hChkExtraHotkeys, I18n::Tr(L"Ctrl+Alt+V — вставить последний ответ без открытия окна. Ctrl+Alt+E — посчитать выделенный текст. Ctrl+Alt+K — открыть/скрыть компактную строку (Mini Bar).", L"Ctrl+Alt+V pastes last answer directly. Ctrl+Alt+E evaluates selected text. Ctrl+Alt+K toggles the floating Mini Bar."));
                AddSettingsTooltip(hWnd, s_hSliderOpacity, I18n::Tr(L"Передвигайте ползунок, чтобы сделать окно калькулятора полупрозрачным (от 30% до 100%). Изменение видно сразу.", L"Drag to adjust window opacity (30%–100%) with live preview."));
                AddSettingsTooltip(hWnd, s_hCmbVatRate, I18n::Tr(L"Выберите ставку НДС из списка или введите свою (например: 12, 16, 20, 15.5). Используется в меню «Excel / Docs / НДС».", L"Select or type a custom VAT/tax rate used in Excel/Docs/VAT commands."));
                AddSettingsTooltip(hWnd, s_hCmbWordsCur, I18n::Tr(L"Валюта для команды «Копировать число прописью» в меню «Excel / Docs / НДС».", L"Currency used for \"Copy amount in words\"."));
                AddSettingsTooltip(hWnd, s_hCmbSuffix, I18n::Tr(L"Единица измерения или валюта, которая автоматически дописывается при автовставке и копировании денежного формата.", L"Unit or currency symbol appended on insert / money copy."));
                AddSettingsTooltip(hWnd, s_hCmbLanguage, I18n::Tr(L"Язык интерфейса программы (переключается сразу после нажатия «Сохранить»).", L"Interface language (applied immediately on Save)."));
                AddSettingsTooltip(hWnd, s_hChkUpdates, I18n::Tr(L"Тихая фоновая проверка новых релизов на GitHub не чаще раза в сутки. Если интернета нет — уведомлений не будет.", L"Silently check GitHub Releases once a day. Never interrupts when offline."));
                AddSettingsTooltip(hWnd, hBtnOk, I18n::Tr(L"Сохранить все настройки в ZNumLockCalc.ini и сразу применить их.", L"Save all settings to ZNumLockCalc.ini and apply immediately."));
                AddSettingsTooltip(hWnd, hBtnCancel, I18n::Tr(L"Закрыть окно настроек без сохранения изменений.", L"Close settings without saving changes."));
            }
            DialogTheme::ApplyWindowTheme(hWnd);
            return 0;
        }

        case WM_HSCROLL: {
            if ((HWND)lParam == s_hSliderOpacity) {
                int pos = static_cast<int>(SendMessageW(s_hSliderOpacity, TBM_GETPOS, 0, 0));
                if (s_hLblOpacityVal) {
                    SetWindowTextW(s_hLblOpacityVal, (std::to_wstring(pos) + L"%").c_str());
                }
                PreviewParentOpacity(pos);
            }
            return 0;
        }

        case WM_COMMAND: {
            int wmId = LOWORD(wParam);
            int wmEvent = HIWORD(wParam);

            if (wmId == IDC_CHK_MOD_CTRL || wmId == IDC_CHK_MOD_ALT || 
                wmId == IDC_CHK_MOD_SHIFT || wmId == IDC_CHK_MOD_WIN || 
                (wmId == IDC_COMBO_KEY && wmEvent == CBN_SELCHANGE)) {
                // If modifier/key changed, auto-check Custom
                SendMessageW(s_hRadioInsertSingle, BM_SETCHECK, BST_UNCHECKED, 0);
                SendMessageW(s_hRadioInsertDouble, BM_SETCHECK, BST_UNCHECKED, 0);
                SendMessageW(s_hRadioSingle, BM_SETCHECK, BST_UNCHECKED, 0);
                SendMessageW(s_hRadioDouble, BM_SETCHECK, BST_UNCHECKED, 0);
                SendMessageW(s_hRadioCustom, BM_SETCHECK, BST_CHECKED, 0);
                UpdateHotkeyPreview();
                return 0;
            }

            if (wmId == IDC_BTN_CAPTURE) {
                if (!s_capturingKey) {
                    s_capturingKey = true;
                    SetWindowTextW(s_hBtnCapture, I18n::Tr(L"[ Нажмите... ]", L"[ Press key... ]"));
                    if (!s_hKeyHook) {
                        s_hKeyHook = SetWindowsHookExW(WH_KEYBOARD_LL, CaptureKeyboardProc, GetModuleHandle(nullptr), 0);
                    }
                } else {
                    s_capturingKey = false;
                    SetWindowTextW(s_hBtnCapture, I18n::Tr(L"Захватить нажатие", L"Capture key"));
                    if (s_hKeyHook) {
                        UnhookWindowsHookEx(s_hKeyHook);
                        s_hKeyHook = nullptr;
                    }
                }
                return 0;
            }

            if (wmId == IDC_BTN_OK) {
                if (s_pSettings) {
                    if (SendMessageW(s_hRadioInsertSingle, BM_GETCHECK, 0, 0) == BST_CHECKED) {
                        s_pSettings->hotkeyMode = Storage::HotkeyMode::InsertSingle;
                    } else if (SendMessageW(s_hRadioInsertDouble, BM_GETCHECK, 0, 0) == BST_CHECKED) {
                        s_pSettings->hotkeyMode = Storage::HotkeyMode::InsertDouble;
                    } else if (SendMessageW(s_hRadioSingle, BM_GETCHECK, 0, 0) == BST_CHECKED) {
                        s_pSettings->hotkeyMode = Storage::HotkeyMode::NumLockSingle;
                    } else if (SendMessageW(s_hRadioDouble, BM_GETCHECK, 0, 0) == BST_CHECKED) {
                        s_pSettings->hotkeyMode = Storage::HotkeyMode::NumLockDouble;
                    } else {
                        s_pSettings->hotkeyMode = Storage::HotkeyMode::Custom;
                    }

                    UINT mods = 0;
                    if (SendMessageW(s_hChkModWin, BM_GETCHECK, 0, 0) == BST_CHECKED) mods |= MOD_WIN;
                    if (SendMessageW(s_hChkModCtrl, BM_GETCHECK, 0, 0) == BST_CHECKED) mods |= MOD_CONTROL;
                    if (SendMessageW(s_hChkModAlt, BM_GETCHECK, 0, 0) == BST_CHECKED) mods |= MOD_ALT;
                    if (SendMessageW(s_hChkModShift, BM_GETCHECK, 0, 0) == BST_CHECKED) mods |= MOD_SHIFT;
                    s_pSettings->customModifiers = mods;

                    int selKey = static_cast<int>(SendMessageW(s_hComboKey, CB_GETCURSEL, 0, 0));
                    if (selKey >= 0 && selKey < _countof(s_keyTable)) {
                        s_pSettings->customVK = s_keyTable[selKey].vk;
                    }

                    s_pSettings->autoInsert = (SendMessageW(s_hChkAutoInsert, BM_GETCHECK, 0, 0) == BST_CHECKED);
                    s_pSettings->autoCopyClipboard = (SendMessageW(s_hChkAutoClip, BM_GETCHECK, 0, 0) == BST_CHECKED);
                    s_pSettings->autoExecute = (SendMessageW(s_hChkAutoExec, BM_GETCHECK, 0, 0) == BST_CHECKED);
                    s_pSettings->alwaysOnTop = (SendMessageW(s_hChkAlwaysOnTop, BM_GETCHECK, 0, 0) == BST_CHECKED);
                    s_pSettings->smartNumPadDot = (SendMessageW(s_hChkSmartDot, BM_GETCHECK, 0, 0) == BST_CHECKED);
                    s_pSettings->groupDigits = (SendMessageW(s_hChkGroupDigits, BM_GETCHECK, 0, 0) == BST_CHECKED);
                    s_pSettings->startHidden = (SendMessageW(s_hChkStartHidden, BM_GETCHECK, 0, 0) == BST_CHECKED);
                    s_pSettings->decimalComma = (SendMessageW(s_hChkDecimalComma, BM_GETCHECK, 0, 0) == BST_CHECKED);
                    int precIdx = static_cast<int>(SendMessageW(s_hCmbPrecision, CB_GETCURSEL, 0, 0));
                    s_pSettings->decimalPrecision = (precIdx <= 0) ? -1 : (precIdx - 1);

                    bool wantAutostart = (SendMessageW(s_hChkAutostart, BM_GETCHECK, 0, 0) == BST_CHECKED);
                    if (wantAutostart != Platform::Autostart::IsEnabled()) {
                        std::wstring err;
                        if (!Platform::Autostart::SetEnabled(wantAutostart, err)) {
                            MessageBoxW(hWnd, err.c_str(), I18n::Tr(L"Автозапуск Windows", L"Windows Startup"), MB_OK | MB_ICONWARNING);
                        }
                    }

                    s_pSettings->sequentialEval = (SendMessageW(s_hChkSequential, BM_GETCHECK, 0, 0) == BST_CHECKED);
                    s_pSettings->enableExtraHotkeys = (SendMessageW(s_hChkExtraHotkeys, BM_GETCHECK, 0, 0) == BST_CHECKED);

                    s_pSettings->opacityPercent = static_cast<int>(SendMessageW(s_hSliderOpacity, TBM_GETPOS, 0, 0));

                    wchar_t vatBuf[64] = {};
                    GetWindowTextW(s_hCmbVatRate, vatBuf, 64);
                    std::wstring vatClean;
                    for (wchar_t ch : vatBuf) {
                        if (ch == L'\0') break;
                        if (ch == L',') vatClean += L'.';
                        else if (ch != L'%' && ch != L' ' && ch != L'\t') vatClean += ch;
                    }
                    try {
                        if (!vatClean.empty()) {
                            double vr = std::stod(vatClean);
                            if (vr >= 0.0 && vr <= 100.0) s_pSettings->vatRate = vr;
                        }
                    } catch (...) {}

                    int wcSel = static_cast<int>(SendMessageW(s_hCmbWordsCur, CB_GETCURSEL, 0, 0));
                    if (wcSel >= 0 && wcSel < _countof(s_wordsCurrenciesRu)) s_pSettings->wordsCurrency = wcSel;

                    int sufSel = static_cast<int>(SendMessageW(s_hCmbSuffix, CB_GETCURSEL, 0, 0));
                    if (sufSel <= 0 || sufSel >= _countof(s_suffixValues)) {
                        s_pSettings->insertSuffix.clear();
                    } else {
                        s_pSettings->insertSuffix = s_suffixValues[sufSel];
                    }

                    int langSel = static_cast<int>(SendMessageW(s_hCmbLanguage, CB_GETCURSEL, 0, 0));
                    s_pSettings->language = (langSel == 1) ? 1 : 0;
                    I18n::SetLang(s_pSettings->language == 1 ? I18n::Lang::En : I18n::Lang::Ru);
                    s_pSettings->checkUpdates = (SendMessageW(s_hChkUpdates, BM_GETCHECK, 0, 0) == BST_CHECKED);

                    int themeIdx = static_cast<int>(SendMessageW(s_hCmbTheme, CB_GETCURSEL, 0, 0));
                    if (themeIdx >= 0) s_pSettings->theme = static_cast<Storage::ThemeType>(themeIdx);

                    int viewIdx = static_cast<int>(SendMessageW(s_hCmbView, CB_GETCURSEL, 0, 0));
                    if (viewIdx >= 0) s_pSettings->viewMode = static_cast<Storage::ViewMode>(viewIdx);

                    int scaleIdx = static_cast<int>(SendMessageW(s_hCmbScale, CB_GETCURSEL, 0, 0));
                    int scaleTable[] = { 100, 125, 150, 175, 200 };
                    if (scaleIdx >= 0 && scaleIdx < _countof(scaleTable)) {
                        s_pSettings->uiScalePercent = scaleTable[scaleIdx];
                    }

                    s_pSettings->isFirstRun = false;
                    s_pSettings->Save(Storage::Settings::GetDefaultIniPath());

                    if (s_applyCb) {
                        s_applyCb(*s_pSettings);
                    }
                }
                if (s_hKeyHook) {
                    UnhookWindowsHookEx(s_hKeyHook);
                    s_hKeyHook = nullptr;
                }
                s_result = true;
                DestroyWindow(hWnd);
                return 0;
            } else if (wmId == IDC_BTN_CANCEL) {
                PreviewParentOpacity(s_origOpacity);
                if (s_hKeyHook) {
                    UnhookWindowsHookEx(s_hKeyHook);
                    s_hKeyHook = nullptr;
                }
                s_result = false;
                DestroyWindow(hWnd);
                return 0;
            }
            break;
        }

        case WM_CLOSE:
            PreviewParentOpacity(s_origOpacity);
            if (s_hKeyHook) {
                UnhookWindowsHookEx(s_hKeyHook);
                s_hKeyHook = nullptr;
            }
            s_result = false;
            DestroyWindow(hWnd);
            return 0;

        default:
            break;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

bool SettingsDialog::Show(HWND hParent, Storage::Settings& settings, ApplyCallback onApply) {
    s_pSettings = &settings;
    s_applyCb = onApply;
    s_hParentWnd = hParent;
    s_origOpacity = settings.opacityPercent;
    s_result = false;
    s_capturingKey = false;

    DialogTheme::SetTheme(settings.theme);

    HINSTANCE hInstance = GetModuleHandle(nullptr);
    HICON hIconBig = (HICON)LoadImageW(hInstance, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR);
    HICON hIconSm = (HICON)LoadImageW(hInstance, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);

    WNDCLASSEXW wc = { sizeof(WNDCLASSEXW) };
    wc.lpfnWndProc = SettingsWndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"ZNumLockSettingsWnd";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = DialogTheme::BgBrush();
    wc.hIcon = hIconBig;
    wc.hIconSm = hIconSm;
    RegisterClassExW(&wc);

    int dlgW = 860;
    int dlgH = 685;
    int x = (GetSystemMetrics(SM_CXSCREEN) - dlgW) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - dlgH) / 2;

    HWND hWnd = CreateWindowExW(WS_EX_DLGMODALFRAME | WS_EX_TOPMOST, L"ZNumLockSettingsWnd", 
                                I18n::Tr(L"Настройки ZNumLock Calculator", L"ZNumLock Calculator Settings"), 
                                WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                                x, y, dlgW, dlgH, hParent, nullptr, hInstance, nullptr);

    if (hIconBig) SendMessageW(hWnd, WM_SETICON, ICON_BIG, (LPARAM)hIconBig);
    if (hIconSm) SendMessageW(hWnd, WM_SETICON, ICON_SMALL, (LPARAM)hIconSm);

    if (hParent) EnableWindow(hParent, FALSE);

    MSG msg;
    while (IsWindow(hWnd) && GetMessageW(&msg, nullptr, 0, 0)) {
        if (!IsDialogMessageW(hWnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    if (hParent) {
        EnableWindow(hParent, TRUE);
        SetForegroundWindow(hParent);
    }

    return s_result;
}

} // namespace UI
