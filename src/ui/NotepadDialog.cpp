#include "NotepadDialog.h"
#include "DialogTheme.h"
#include "../core/I18n.h"
#include "../core/MathEngine.h"
#include "../core/UdfEngine.h"
#include "../core/Parser.h"
#include "../storage/Settings.h"
#include "../platform/AutoInsert.h"
#include "../resources/resource.h"
#include <commdlg.h>
#include <commctrl.h>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <vector>

namespace UI {

static Core::MathEngine* s_pMath = nullptr;
static Core::UdfEngine* s_pUdf = nullptr;
static const Storage::Settings* s_pSettings = nullptr;
static NotepadDialog::InsertCallback s_onInsert = nullptr;

enum {
    IDC_NP_EDIT_INPUT = 601,
    IDC_NP_EDIT_RESULTS = 602,
    IDC_NP_BTN_COPY_ALL = 603,
    IDC_NP_BTN_INSERT_LAST = 604,
    IDC_NP_BTN_SAVE = 605,
    IDC_NP_BTN_LOAD = 606,
    IDC_NP_BTN_CLEAR = 607,
    IDC_NP_BTN_CLOSE = 608,
    IDC_NP_BTN_HELP = 609
};

static HWND s_hInput = nullptr;
static HWND s_hResults = nullptr;
static HWND s_hNpTip = nullptr;
static HFONT s_hFontUI = nullptr;
static HFONT s_hFontMono = nullptr;
static std::wstring s_lastGoodResult;

static void AddNpTip(HWND hDlg, HWND hCtrl, const wchar_t* text) {
    if (!s_hNpTip || !hCtrl || !text || !text[0]) return;
    TOOLINFOW ti = {};
    ti.cbSize = TTTOOLINFOW_V2_SIZE;
    ti.uFlags = TTF_SUBCLASS | TTF_IDISHWND;
    ti.hwnd = hDlg;
    ti.uId = reinterpret_cast<UINT_PTR>(hCtrl);
    ti.lpszText = const_cast<LPWSTR>(text);
    SendMessageW(s_hNpTip, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&ti));
}

static std::wstring TrimW(const std::wstring& s) {
    size_t a = 0;
    while (a < s.size() && (s[a] == L' ' || s[a] == L'\t' || s[a] == L'\r')) a++;
    size_t b = s.size();
    while (b > a && (s[b - 1] == L' ' || s[b - 1] == L'\t' || s[b - 1] == L'\r')) b--;
    return s.substr(a, b - a);
}

static std::wstring GetWindowTextStr(HWND hWnd) {
    int len = GetWindowTextLengthW(hWnd);
    if (len <= 0) return L"";
    std::wstring buf(len + 1, 0);
    GetWindowTextW(hWnd, &buf[0], len + 1);
    buf.pop_back();
    return buf;
}

static void RecalculateNotepad() {
    if (!s_hInput || !s_hResults || !s_pMath) return;

    std::wstring input = GetWindowTextStr(s_hInput);
    std::wstringstream iss(input);
    std::wstring line;
    std::wstring outText;
    std::unordered_map<std::wstring, Core::Value> localVars;
    s_lastGoodResult.clear();

    bool groupDigits = s_pSettings ? s_pSettings->groupDigits : true;
    int precision = s_pSettings ? s_pSettings->decimalPrecision : -1;
    bool comma = s_pSettings ? s_pSettings->decimalComma : false;
    int base = s_pSettings ? s_pSettings->inputBase : 0;
    bool seq = s_pSettings ? s_pSettings->sequentialEval : false;

    auto fmtVal = [&](const Core::Value& v) {
        if (v.IsError()) return I18n::TrS(L"Ошибка: ", L"Error: ") + v.errorMsg;
        std::wstring s = v.FormatDec(precision, groupDigits);
        if (comma) {
            for (wchar_t& ch : s) if (ch == L'.') ch = L',';
        }
        return s;
    };

    while (std::getline(iss, line)) {
        std::wstring trimmed = TrimW(line);
        if (trimmed.empty() || trimmed[0] == L'#' || (trimmed.size() >= 2 && trimmed[0] == L'/' && trimmed[1] == L'/')) {
            outText += L"\r\n";
            continue;
        }

        // Check for inline comment '//'
        std::wstring expr = trimmed;
        size_t cm = expr.find(L"//");
        if (cm != std::wstring::npos) expr = TrimW(expr.substr(0, cm));
        if (expr.empty()) {
            outText += L"\r\n";
            continue;
        }

        // Check local variable assignment: name := expr
        std::wstring assignName;
        size_t assignPos = expr.find(L":=");
        if (assignPos != std::wstring::npos) {
            assignName = TrimW(expr.substr(0, assignPos));
            expr = TrimW(expr.substr(assignPos + 2));
        }

        Core::Parser parser(expr, *s_pMath, s_pUdf, base, seq);
        Core::Value val = parser.EvaluateWithContext(localVars);
        if (!val.IsError()) {
            if (!assignName.empty()) {
                std::wstring lowerName = assignName;
                for (wchar_t& ch : lowerName) ch = towlower(ch);
                localVars[lowerName] = val;
            }
            s_lastGoodResult = val.FormatDec(-1, false);
            outText += L"= " + fmtVal(val) + L"\r\n";
        } else {
            outText += L"! " + val.errorMsg + L"\r\n";
        }
    }

    SetWindowTextW(s_hResults, outText.c_str());
}

static std::wstring BuildCombinedText() {
    std::wstring inStr = GetWindowTextStr(s_hInput);
    std::wstring resStr = GetWindowTextStr(s_hResults);
    std::wstringstream iss(inStr);
    std::wstringstream rss(resStr);
    std::wstring il, rl, combined;
    while (std::getline(iss, il)) {
        std::getline(rss, rl);
        il = TrimW(il);
        rl = TrimW(rl);
        if (il.empty()) {
            combined += L"\r\n";
        } else if (!rl.empty() && rl[0] == L'=') {
            combined += il + L"  " + rl + L"\r\n";
        } else {
            combined += il + L"\r\n";
        }
    }
    return combined;
}

static void SaveNotepadFile(HWND hWnd) {
    wchar_t szFile[MAX_PATH] = {};
    wcscpy_s(szFile, I18n::Tr(L"расчёт.txt", L"calculation.txt"));
    OPENFILENAMEW ofn = { sizeof(OPENFILENAMEW) };
    ofn.hwndOwner = hWnd;
    ofn.lpstrFilter = I18n::IsEn()
        ? L"Text files (*.txt)\0*.txt\0All files (*.*)\0*.*\0"
        : L"Текстовые файлы (*.txt)\0*.txt\0Все файлы (*.*)\0*.*\0";
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    ofn.lpstrDefExt = L"txt";
    if (!GetSaveFileNameW(&ofn)) return;

    std::wstring text = GetWindowTextStr(s_hInput);
    HANDLE hFile = CreateFileW(szFile, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE) {
        MessageBoxW(hWnd, I18n::Tr(L"Не удалось сохранить файл.", L"Failed to save file."), I18n::Tr(L"Ошибка", L"Error"), MB_OK | MB_ICONERROR);
        return;
    }
    unsigned char bom[3] = { 0xEF, 0xBB, 0xBF };
    DWORD written = 0;
    WriteFile(hFile, bom, 3, &written, nullptr);
    int len = WideCharToMultiByte(CP_UTF8, 0, text.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (len > 1) {
        std::string utf8(len - 1, 0);
        WideCharToMultiByte(CP_UTF8, 0, text.c_str(), -1, &utf8[0], len - 1, nullptr, nullptr);
        WriteFile(hFile, utf8.data(), (DWORD)utf8.size(), &written, nullptr);
    }
    CloseHandle(hFile);
}

static void LoadNotepadFile(HWND hWnd) {
    wchar_t szFile[MAX_PATH] = L"";
    OPENFILENAMEW ofn = { sizeof(OPENFILENAMEW) };
    ofn.hwndOwner = hWnd;
    ofn.lpstrFilter = I18n::IsEn()
        ? L"Text files (*.txt)\0*.txt\0All files (*.*)\0*.*\0"
        : L"Текстовые файлы (*.txt)\0*.txt\0Все файлы (*.*)\0*.*\0";
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (!GetOpenFileNameW(&ofn)) return;

    std::ifstream f(szFile, std::ios::binary);
    if (!f.is_open()) return;
    std::string bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    if (bytes.size() >= 3 && (unsigned char)bytes[0] == 0xEF && (unsigned char)bytes[1] == 0xBB && (unsigned char)bytes[2] == 0xBF) {
        bytes = bytes.substr(3);
    }
    int wlen = MultiByteToWideChar(CP_UTF8, 0, bytes.data(), (int)bytes.size(), nullptr, 0);
    if (wlen > 0) {
        std::wstring ws(wlen, 0);
        MultiByteToWideChar(CP_UTF8, 0, bytes.data(), (int)bytes.size(), &ws[0], wlen);
        SetWindowTextW(s_hInput, ws.c_str());
        RecalculateNotepad();
    }
}

LRESULT CALLBACK NotepadDialog::NotepadWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    LRESULT colorRes = 0;
    if (DialogTheme::HandleCtlColor(msg, wParam, lParam, colorRes)) return colorRes;

    switch (msg) {
        case WM_CREATE: {
            if (!s_hFontUI) {
                s_hFontUI = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                    CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
                s_hFontMono = CreateFontW(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                    CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
            }

            HWND hHint = CreateWindowExW(0, L"STATIC",
                I18n::Tr(
                    L"Мини-блокнот: 1 строка = 1 расчёт. Переменные задаются через ':=' — меняете число сверху, итог пересчитывается сам.",
                    L"Notepad: 1 line = 1 calculation. Assign variables with ':=' — change any number above and totals recalculate live."),
                WS_CHILD | WS_VISIBLE, 15, 10, 610, 22, hWnd, nullptr, nullptr, nullptr);
            SendMessageW(hHint, WM_SETFONT, (WPARAM)s_hFontUI, TRUE);

            HWND hHelp = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"? Справка", L"? Help"),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 630, 6, 75, 25, hWnd, (HMENU)IDC_NP_BTN_HELP, nullptr, nullptr);
            SendMessageW(hHelp, WM_SETFONT, (WPARAM)s_hFontUI, TRUE);

            s_hInput = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT",
                I18n::Tr(
                    L"цена := 1 200 // цена за штуку\r\nколво := 5 // количество\r\nсумма := цена * колво\r\nсумма - 10% // итог со скидкой 10%",
                    L"price := 1 200 // unit price\r\nqty := 5 // quantity\r\nsubtotal := price * qty\r\nsubtotal - 10% // total with 10% discount"),
                WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL | ES_WANTRETURN | WS_VSCROLL,
                15, 36, 440, 360, hWnd, (HMENU)IDC_NP_EDIT_INPUT, nullptr, nullptr);
            SendMessageW(s_hInput, WM_SETFONT, (WPARAM)s_hFontMono, TRUE);

            s_hResults = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL,
                462, 36, 243, 360, hWnd, (HMENU)IDC_NP_EDIT_RESULTS, nullptr, nullptr);
            SendMessageW(s_hResults, WM_SETFONT, (WPARAM)s_hFontMono, TRUE);

            HWND hCopy = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Копировать всё", L"Copy all"),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 15, 408, 125, 30, hWnd, (HMENU)IDC_NP_BTN_COPY_ALL, nullptr, nullptr);
            SendMessageW(hCopy, WM_SETFONT, (WPARAM)s_hFontUI, TRUE);

            HWND hIns = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"↵ Итог в калькулятор", L"↵ Send result"),
                WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 146, 408, 160, 30, hWnd, (HMENU)IDC_NP_BTN_INSERT_LAST, nullptr, nullptr);
            SendMessageW(hIns, WM_SETFONT, (WPARAM)s_hFontUI, TRUE);

            HWND hSave = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Сохранить...", L"Save..."),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 312, 408, 100, 30, hWnd, (HMENU)IDC_NP_BTN_SAVE, nullptr, nullptr);
            SendMessageW(hSave, WM_SETFONT, (WPARAM)s_hFontUI, TRUE);

            HWND hLoad = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Открыть...", L"Open..."),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 418, 408, 95, 30, hWnd, (HMENU)IDC_NP_BTN_LOAD, nullptr, nullptr);
            SendMessageW(hLoad, WM_SETFONT, (WPARAM)s_hFontUI, TRUE);

            HWND hClear = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Очистить", L"Clear"),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 519, 408, 90, 30, hWnd, (HMENU)IDC_NP_BTN_CLEAR, nullptr, nullptr);
            SendMessageW(hClear, WM_SETFONT, (WPARAM)s_hFontUI, TRUE);

            HWND hClose = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Закрыть", L"Close"),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 615, 408, 90, 30, hWnd, (HMENU)IDC_NP_BTN_CLOSE, nullptr, nullptr);
            SendMessageW(hClose, WM_SETFONT, (WPARAM)s_hFontUI, TRUE);

            RecalculateNotepad();

            s_hNpTip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr,
                WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
                CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
                hWnd, nullptr, nullptr, nullptr);
            if (s_hNpTip) {
                SetWindowPos(s_hNpTip, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
                SendMessageW(s_hNpTip, TTM_SETDELAYTIME, TTDT_INITIAL, 350);
                SendMessageW(s_hNpTip, TTM_SETDELAYTIME, TTDT_AUTOPOP, 15000);
                SendMessageW(s_hNpTip, TTM_SETMAXTIPWIDTH, 0, 320);
                AddNpTip(hWnd, hHelp, I18n::Tr(L"Подробная инструкция и примеры использования мини-блокнота.", L"Detailed instructions and examples for the calculation notepad."));
                AddNpTip(hWnd, s_hInput, I18n::Tr(L"Пишите по одному выражению на строку. Имя переменной задаётся через ':=' (например: цена := 1200). Заметки — после '//'.", L"Write one expression per line. Assign variables with ':=' (e.g. price := 1200). Comments follow '//'."));
                AddNpTip(hWnd, s_hResults, I18n::Tr(L"Автоматически рассчитанные ответы на каждую строку слева (обновляются мгновенно).", L"Live-calculated results for each line on the left."));
                AddNpTip(hWnd, hCopy, I18n::Tr(L"Скопировать все строки вместе с полученными ответами в буфер обмена.", L"Copy all lines together with their results to the clipboard."));
                AddNpTip(hWnd, hIns, I18n::Tr(L"Вставить последний посчитанный ответ обратно в главное окно калькулятора.", L"Send the last calculated result back to the main calculator input."));
                AddNpTip(hWnd, hSave, I18n::Tr(L"Сохранить этот расчёт в текстовый файл (.txt), чтобы использовать снова.", L"Save these calculations to a .txt file for reuse."));
                AddNpTip(hWnd, hLoad, I18n::Tr(L"Загрузить ранее сохранённый расчёт из файла (.txt).", L"Load a saved calculation from a .txt file."));
                AddNpTip(hWnd, hClear, I18n::Tr(L"Очистить весь текст в блокноте.", L"Clear all text in the notepad."));
                AddNpTip(hWnd, hClose, I18n::Tr(L"Закрыть мини-блокнот.", L"Close the calculation notepad."));
            }
            DialogTheme::ApplyWindowTheme(hWnd);
            return 0;
        }

        case WM_COMMAND: {
            int id = LOWORD(wParam);
            int ev = HIWORD(wParam);
            if (id == IDC_NP_EDIT_INPUT && ev == EN_CHANGE) {
                RecalculateNotepad();
                return 0;
            }
            if (id == IDC_NP_BTN_COPY_ALL) {
                Platform::AutoInsert::CopyToClipboard(hWnd, BuildCombinedText());
                return 0;
            }
            if (id == IDC_NP_BTN_INSERT_LAST) {
                if (!s_lastGoodResult.empty() && s_onInsert) {
                    s_onInsert(s_lastGoodResult);
                    DestroyWindow(hWnd);
                }
                return 0;
            }
            if (id == IDC_NP_BTN_SAVE) {
                SaveNotepadFile(hWnd);
                return 0;
            }
            if (id == IDC_NP_BTN_LOAD) {
                LoadNotepadFile(hWnd);
                return 0;
            }
            if (id == IDC_NP_BTN_CLEAR) {
                SetWindowTextW(s_hInput, L"");
                RecalculateNotepad();
                return 0;
            }
            if (id == IDC_NP_BTN_HELP) {
                MessageBoxW(hWnd,
                    I18n::Tr(
                        L"Как пользоваться мини-блокнотом расчётов:\n\n"
                        L"1. Каждая строка считается отдельно сверху вниз.\n"
                        L"2. Можно давать числам имена через ':=' — например:\n"
                        L"     цена := 1 200\n"
                        L"     колво := 5\n"
                        L"     цена * колво\n"
                        L"3. Поменяйте любое число сверху — все строки ниже пересчитаются автоматически!\n"
                        L"4. Всё, что написано после '//', считается заметкой для вас.\n"
                        L"5. Можно использовать все функции из библиотеки (Skidka, LoanPmt, sqrt и др.).",
                        L"How to use the Calculation Notepad:\n\n"
                        L"1. Each line is evaluated from top to bottom.\n"
                        L"2. Name values with ':=' — for example:\n"
                        L"     price := 1 200\n"
                        L"     qty := 5\n"
                        L"     price * qty\n"
                        L"3. Change any number above — all lines below recalculate instantly!\n"
                        L"4. Anything after '//' is treated as a comment.\n"
                        L"5. All library functions are available (Skidka, LoanPmt, sqrt, etc.)."),
                    I18n::Tr(L"Справка — Мини-блокнот расчётов", L"Help — Calculation Notepad"),
                    MB_OK | MB_ICONINFORMATION);
                return 0;
            }
            if (id == IDC_NP_BTN_CLOSE) {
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

void NotepadDialog::Show(HWND hParent, Core::MathEngine& mathEngine, Core::UdfEngine& udfEngine,
                         const Storage::Settings& settings, InsertCallback onInsert) {
    s_pMath = &mathEngine;
    s_pUdf = &udfEngine;
    s_pSettings = &settings;
    s_onInsert = onInsert;

    DialogTheme::SetTheme(settings.theme);

    HINSTANCE hInstance = GetModuleHandle(nullptr);
    HICON hIconBig = (HICON)LoadImageW(hInstance, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR);
    HICON hIconSm = (HICON)LoadImageW(hInstance, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);

    WNDCLASSEXW wc = { sizeof(WNDCLASSEXW) };
    wc.lpfnWndProc = NotepadWndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"ZNumLockNotepadWnd";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = DialogTheme::BgBrush();
    wc.hIcon = hIconBig;
    wc.hIconSm = hIconSm;
    RegisterClassExW(&wc);

    RECT rcWin = { 0, 0, 720, 452 };
    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE;
    DWORD exStyle = WS_EX_DLGMODALFRAME | WS_EX_TOPMOST;
    AdjustWindowRectEx(&rcWin, style, FALSE, exStyle);

    int winW = rcWin.right - rcWin.left;
    int winH = rcWin.bottom - rcWin.top;
    int x = (GetSystemMetrics(SM_CXSCREEN) - winW) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - winH) / 2;

    HWND hWnd = CreateWindowExW(exStyle, L"ZNumLockNotepadWnd",
        I18n::Tr(L"Мини-блокнот расчётов — ZNumLock Calculator", L"Calculation Notepad — ZNumLock Calculator"),
        style, x, y, winW, winH, hParent, nullptr, hInstance, nullptr);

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
}

} // namespace UI
