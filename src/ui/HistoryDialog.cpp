#include "HistoryDialog.h"
#include "../platform/AutoInsert.h"
#include "../resources/resource.h"
#include <commdlg.h>
#include <commctrl.h>
#include <windowsx.h>

#pragma comment(lib, "comdlg32.lib")

namespace UI {

static Storage::History* s_pHistory = nullptr;
static HistoryDialog::InsertCallback s_onInsert = nullptr;
static HistoryDialog::ClearCallback s_onClear = nullptr;

enum {
    IDC_HIST_LIST = 301,
    IDC_HIST_BTN_INSERT = 302,
    IDC_HIST_BTN_COPY = 303,
    IDC_HIST_BTN_EXPORT = 304,
    IDC_HIST_BTN_EXPORT_CSV = 308,
    IDC_HIST_BTN_CLEAR = 305,
    IDC_HIST_BTN_CLOSE = 306,
    IDC_HIST_LBL_COUNT = 307,
    IDC_HIST_SEARCH = 309,
    IDC_HIST_EDIT_COMMENT = 311,
    IDC_HIST_BTN_SAVE_COMMENT = 312,
    IDM_HIST_COPY_FULL = 310
};

static HWND s_hList = nullptr;
static HWND s_hLblCount = nullptr;
static HWND s_hSearch = nullptr;
static HWND s_hCommentEdit = nullptr;
static std::vector<size_t> s_histIndices;
static HFONT s_hHistFont = nullptr;
static HFONT s_hHistFontBold = nullptr;
static HWND s_hHistTip = nullptr;

static void AddHistTip(HWND hDlg, HWND hCtrl, const wchar_t* text) {
    if (!s_hHistTip || !hCtrl || !text || !text[0]) return;
    TOOLINFOW ti = {};
    ti.cbSize = TTTOOLINFOW_V2_SIZE;
    ti.uFlags = TTF_SUBCLASS | TTF_IDISHWND;
    ti.hwnd = hDlg;
    ti.uId = reinterpret_cast<UINT_PTR>(hCtrl);
    ti.lpszText = const_cast<LPWSTR>(text);
    SendMessageW(s_hHistTip, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&ti));
}

static std::wstring LowerHist(const std::wstring& s) {
    std::wstring res = s;
    for (wchar_t& ch : res) ch = towlower(ch);
    return res;
}

static void RefreshHistoryList() {
    if (!s_hList || !s_pHistory) return;
    SendMessageW(s_hList, LB_RESETCONTENT, 0, 0);
    s_histIndices.clear();

    std::wstring query;
    if (s_hSearch) {
        wchar_t qBuf[256] = {};
        GetWindowTextW(s_hSearch, qBuf, 256);
        query = LowerHist(qBuf);
    }

    const auto& items = s_pHistory->GetItems();
    for (int i = static_cast<int>(items.size()) - 1; i >= 0; --i) {
        const auto& it = items[i];
        if (!query.empty()) {
            if (LowerHist(it.expression).find(query) == std::wstring::npos &&
                LowerHist(it.result).find(query) == std::wstring::npos &&
                LowerHist(it.comment).find(query) == std::wstring::npos &&
                LowerHist(it.timestamp).find(query) == std::wstring::npos) {
                continue;
            }
        }
        std::wstring line = L"[" + it.timestamp + L"]   " + it.expression + L"  =  " + it.result;
        if (!it.comment.empty()) line += L"   // " + it.comment;
        SendMessageW(s_hList, LB_ADDSTRING, 0, (LPARAM)line.c_str());
        s_histIndices.push_back(static_cast<size_t>(i));
    }

    if (s_hLblCount) {
        std::wstring countStr = L"Показано записей: " + std::to_wstring(s_histIndices.size()) +
                                L" из " + std::to_wstring(items.size());
        if (items.empty()) countStr = L"История вычислений пуста.";
        SetWindowTextW(s_hLblCount, countStr.c_str());
    }
    if (s_hCommentEdit) SetWindowTextW(s_hCommentEdit, L"");
}

static void DoExportHistory(HWND hWnd) {
    if (!s_pHistory || s_pHistory->Size() == 0) {
        MessageBoxW(hWnd, L"История вычислений пуста — нечего сохранять.", L"Экспорт истории", MB_OK | MB_ICONINFORMATION);
        return;
    }

    wchar_t szFile[MAX_PATH] = L"История_вычислений.txt";
    OPENFILENAMEW ofn = { sizeof(OPENFILENAMEW) };
    ofn.hwndOwner = hWnd;
    ofn.lpstrFilter = L"Текстовые файлы (*.txt)\0*.txt\0Все файлы (*.*)\0*.*\0";
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    ofn.lpstrDefExt = L"txt";
    ofn.lpstrTitle = L"Сохранить историю вычислений в текстовый файл";

    if (GetSaveFileNameW(&ofn)) {
        if (s_pHistory->ExportToFile(szFile)) {
            MessageBoxW(hWnd, (L"История вычислений успешно сохранена в файл:\n\n" + std::wstring(szFile)).c_str(), 
                        L"Экспорт истории", MB_OK | MB_ICONINFORMATION);
        } else {
            MessageBoxW(hWnd, L"Не удалось сохранить файл. Проверьте права доступа к выбранной папке.", 
                        L"Ошибка экспорта", MB_OK | MB_ICONERROR);
        }
    }
}

static void DoExportHistoryCsv(HWND hWnd) {
    if (!s_pHistory || s_pHistory->Size() == 0) {
        MessageBoxW(hWnd, L"История вычислений пуста — нечего сохранять.", L"Экспорт в CSV", MB_OK | MB_ICONINFORMATION);
        return;
    }

    wchar_t szFile[MAX_PATH] = L"История_вычислений.csv";
    OPENFILENAMEW ofn = { sizeof(OPENFILENAMEW) };
    ofn.hwndOwner = hWnd;
    ofn.lpstrFilter = L"CSV для Excel (*.csv)\0*.csv\0Все файлы (*.*)\0*.*\0";
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    ofn.lpstrDefExt = L"csv";
    ofn.lpstrTitle = L"Сохранить историю вычислений в CSV (для Excel)";

    if (GetSaveFileNameW(&ofn)) {
        if (s_pHistory->ExportToCsv(szFile)) {
            MessageBoxW(hWnd, (L"История успешно сохранена в CSV:\n\n" + std::wstring(szFile)).c_str(),
                        L"Экспорт в CSV", MB_OK | MB_ICONINFORMATION);
        } else {
            MessageBoxW(hWnd, L"Не удалось сохранить файл CSV.", L"Ошибка экспорта", MB_OK | MB_ICONERROR);
        }
    }
}

static void DoClearHistory(HWND hWnd) {
    if (!s_pHistory || s_pHistory->Size() == 0) return;

    if (MessageBoxW(hWnd, L"Вы действительно хотите полностью очистить всю историю вычислений?\nЭто действие нельзя будет отменить.", 
                    L"Очистка истории", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES) {
        s_pHistory->Clear();
        s_pHistory->Save(Storage::History::GetDefaultHistoryPath());
        if (s_onClear) {
            s_onClear();
        }
        RefreshHistoryList();
    }
}

LRESULT CALLBACK HistoryDialog::HistoryWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            if (!s_hHistFont) {
                s_hHistFont = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, 
                                          DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, 
                                          CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
                s_hHistFontBold = CreateFontW(15, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, 
                                              DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, 
                                              CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
            }

            HWND hLblInfo = CreateWindowExW(0, L"STATIC", 
                L"Поиск (по выражению, ответу или заметке):", 
                WS_CHILD | WS_VISIBLE, 15, 10, 290, 18, hWnd, nullptr, nullptr, nullptr);
            SendMessageW(hLblInfo, WM_SETFONT, (WPARAM)s_hHistFont, TRUE);

            s_hSearch = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                305, 8, 240, 23, hWnd, (HMENU)IDC_HIST_SEARCH, nullptr, nullptr);
            SendMessageW(s_hSearch, WM_SETFONT, (WPARAM)s_hHistFont, TRUE);

            s_hList = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"", 
                WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY | LBS_HASSTRINGS,
                15, 36, 530, 278, hWnd, (HMENU)IDC_HIST_LIST, nullptr, nullptr);
            SendMessageW(s_hList, WM_SETFONT, (WPARAM)s_hHistFont, TRUE);

            HWND hLblNote = CreateWindowExW(0, L"STATIC", L"Заметка:",
                WS_CHILD | WS_VISIBLE, 15, 324, 65, 20, hWnd, nullptr, nullptr, nullptr);
            SendMessageW(hLblNote, WM_SETFONT, (WPARAM)s_hHistFont, TRUE);

            s_hCommentEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                82, 321, 355, 24, hWnd, (HMENU)IDC_HIST_EDIT_COMMENT, nullptr, nullptr);
            SendMessageW(s_hCommentEdit, WM_SETFONT, (WPARAM)s_hHistFont, TRUE);

            HWND hBtnSaveNote = CreateWindowExW(0, L"BUTTON", L"Сохранить",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                445, 320, 100, 26, hWnd, (HMENU)IDC_HIST_BTN_SAVE_COMMENT, nullptr, nullptr);
            SendMessageW(hBtnSaveNote, WM_SETFONT, (WPARAM)s_hHistFont, TRUE);

            s_hLblCount = CreateWindowExW(0, L"STATIC", L"Всего записей: 0", 
                WS_CHILD | WS_VISIBLE, 15, 355, 340, 20, hWnd, (HMENU)IDC_HIST_LBL_COUNT, nullptr, nullptr);
            SendMessageW(s_hLblCount, WM_SETFONT, (WPARAM)s_hHistFont, TRUE);

            // Action buttons row
            HWND hBtnIns = CreateWindowExW(0, L"BUTTON", L"↵ Вставить", 
                WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 15, 382, 82, 30, hWnd, (HMENU)IDC_HIST_BTN_INSERT, nullptr, nullptr);
            SendMessageW(hBtnIns, WM_SETFONT, (WPARAM)s_hHistFont, TRUE);

            HWND hBtnCopy = CreateWindowExW(0, L"BUTTON", L"Копировать", 
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 101, 382, 88, 30, hWnd, (HMENU)IDC_HIST_BTN_COPY, nullptr, nullptr);
            SendMessageW(hBtnCopy, WM_SETFONT, (WPARAM)s_hHistFont, TRUE);

            HWND hBtnExport = CreateWindowExW(0, L"BUTTON", L"💾 .txt...", 
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 193, 382, 82, 30, hWnd, (HMENU)IDC_HIST_BTN_EXPORT, nullptr, nullptr);
            SendMessageW(hBtnExport, WM_SETFONT, (WPARAM)s_hHistFontBold, TRUE);

            HWND hBtnCsv = CreateWindowExW(0, L"BUTTON", L"📊 Excel (.csv)", 
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 279, 382, 110, 30, hWnd, (HMENU)IDC_HIST_BTN_EXPORT_CSV, nullptr, nullptr);
            SendMessageW(hBtnCsv, WM_SETFONT, (WPARAM)s_hHistFontBold, TRUE);

            HWND hBtnClear = CreateWindowExW(0, L"BUTTON", L"🗑️ Очистить", 
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 393, 382, 85, 30, hWnd, (HMENU)IDC_HIST_BTN_CLEAR, nullptr, nullptr);
            SendMessageW(hBtnClear, WM_SETFONT, (WPARAM)s_hHistFont, TRUE);

            HWND hBtnClose = CreateWindowExW(0, L"BUTTON", L"Закрыть", 
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 482, 382, 63, 30, hWnd, (HMENU)IDC_HIST_BTN_CLOSE, nullptr, nullptr);
            SendMessageW(hBtnClose, WM_SETFONT, (WPARAM)s_hHistFont, TRUE);

            RefreshHistoryList();

            s_hHistTip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr,
                WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
                CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
                hWnd, nullptr, nullptr, nullptr);
            if (s_hHistTip) {
                SetWindowPos(s_hHistTip, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
                SendMessageW(s_hHistTip, TTM_SETDELAYTIME, TTDT_INITIAL, 350);
                SendMessageW(s_hHistTip, TTM_SETDELAYTIME, TTDT_AUTOPOP, 15000);
                SendMessageW(s_hHistTip, TTM_SETMAXTIPWIDTH, 0, 320);

                AddHistTip(hWnd, s_hSearch, L"Введите часть выражения, ответа, даты или заметки для мгновенного поиска.");
                AddHistTip(hWnd, s_hList, L"Список всех вычислений. Клик — показать заметку, двойной клик — вставить выражение в калькулятор.");
                AddHistTip(hWnd, s_hCommentEdit, L"Короткая заметка к выбранной строке (например: доставка, аванс, площадь кухни).");
                AddHistTip(hWnd, hBtnSaveNote, L"Сохранить текст заметки для выбранной записи истории.");
                AddHistTip(hWnd, hBtnIns, L"Подставить выбранное выражение в поле ввода калькулятора.");
                AddHistTip(hWnd, hBtnCopy, L"Скопировать числовой результат выбранной строки в буфер обмена.");
                AddHistTip(hWnd, hBtnExport, L"Сохранить всю историю вычислений в текстовый файл (.txt).");
                AddHistTip(hWnd, hBtnCsv, L"Экспортировать историю (с заметками) в таблицу Excel (.csv).");
                AddHistTip(hWnd, hBtnClear, L"Полностью очистить журнал истории вычислений.");
                AddHistTip(hWnd, hBtnClose, L"Закрыть окно менеджера истории.");
            }
            return 0;
        }

        case WM_CONTEXTMENU: {
            if ((HWND)wParam == s_hList) {
                int sel = static_cast<int>(SendMessageW(s_hList, LB_GETCURSEL, 0, 0));
                HMENU hMenu = CreatePopupMenu();
                if (sel != LB_ERR) {
                    AppendMenuW(hMenu, MF_STRING, IDC_HIST_BTN_INSERT, L"↵ Вставить выражение в калькулятор");
                    AppendMenuW(hMenu, MF_STRING, IDC_HIST_BTN_COPY, L"📋 Копировать числовой результат");
                    AppendMenuW(hMenu, MF_STRING, IDM_HIST_COPY_FULL, L"📋 Копировать строку целиком");
                    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
                }
                AppendMenuW(hMenu, MF_STRING, IDC_HIST_BTN_EXPORT, L"💾 Сохранить историю в файл (.txt)...");
                AppendMenuW(hMenu, MF_STRING, IDC_HIST_BTN_EXPORT_CSV, L"📊 Экспорт в Excel (.csv)...");
                AppendMenuW(hMenu, MF_STRING, IDC_HIST_BTN_CLEAR, L"🗑️ Очистить всю историю...");

                POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
                if (pt.x == -1 && pt.y == -1) {
                    GetCursorPos(&pt);
                }
                SetForegroundWindow(hWnd);
                TrackPopupMenu(hMenu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hWnd, nullptr);
                DestroyMenu(hMenu);
                return 0;
            }
            break;
        }

        case WM_COMMAND: {
            int wmId = LOWORD(wParam);
            int wmEvent = HIWORD(wParam);

            if (wmId == IDC_HIST_SEARCH && wmEvent == EN_CHANGE) {
                RefreshHistoryList();
                return 0;
            }

            if (wmId == IDC_HIST_LIST && wmEvent == LBN_SELCHANGE) {
                int sel = static_cast<int>(SendMessageW(s_hList, LB_GETCURSEL, 0, 0));
                if (sel != LB_ERR && sel < static_cast<int>(s_histIndices.size()) && s_pHistory) {
                    const auto& item = s_pHistory->GetItems()[s_histIndices[sel]];
                    SetWindowTextW(s_hCommentEdit, item.comment.c_str());
                }
                return 0;
            }

            if (wmId == IDC_HIST_BTN_SAVE_COMMENT) {
                int sel = static_cast<int>(SendMessageW(s_hList, LB_GETCURSEL, 0, 0));
                if (sel != LB_ERR && sel < static_cast<int>(s_histIndices.size()) && s_pHistory) {
                    wchar_t cBuf[256] = {};
                    GetWindowTextW(s_hCommentEdit, cBuf, 256);
                    s_pHistory->SetComment(s_histIndices[sel], cBuf);
                    s_pHistory->Save(Storage::History::GetDefaultHistoryPath());
                    RefreshHistoryList();
                    SendMessageW(s_hList, LB_SETCURSEL, sel, 0);
                    SetWindowTextW(s_hCommentEdit, cBuf);
                }
                return 0;
            }

            if ((wmId == IDC_HIST_LIST && wmEvent == LBN_DBLCLK) || wmId == IDC_HIST_BTN_INSERT) {
                int sel = static_cast<int>(SendMessageW(s_hList, LB_GETCURSEL, 0, 0));
                if (sel != LB_ERR && sel < static_cast<int>(s_histIndices.size()) && s_pHistory) {
                    const auto& items = s_pHistory->GetItems();
                    size_t realIdx = s_histIndices[sel];
                    if (s_onInsert) {
                        s_onInsert(items[realIdx].expression);
                    }
                    DestroyWindow(hWnd);
                }
                return 0;
            } else if (wmId == IDC_HIST_BTN_COPY) {
                int sel = static_cast<int>(SendMessageW(s_hList, LB_GETCURSEL, 0, 0));
                if (sel != LB_ERR && sel < static_cast<int>(s_histIndices.size()) && s_pHistory) {
                    const auto& items = s_pHistory->GetItems();
                    Platform::AutoInsert::CopyToClipboard(hWnd, items[s_histIndices[sel]].result);
                }
                return 0;
            } else if (wmId == IDM_HIST_COPY_FULL) {
                int sel = static_cast<int>(SendMessageW(s_hList, LB_GETCURSEL, 0, 0));
                if (sel != LB_ERR && sel < static_cast<int>(s_histIndices.size()) && s_pHistory) {
                    const auto& it = s_pHistory->GetItems()[s_histIndices[sel]];
                    std::wstring full = it.expression + L" = " + it.result;
                    if (!it.comment.empty()) full += L" // " + it.comment;
                    Platform::AutoInsert::CopyToClipboard(hWnd, full);
                }
                return 0;
            } else if (wmId == IDC_HIST_BTN_EXPORT) {
                DoExportHistory(hWnd);
                return 0;
            } else if (wmId == IDC_HIST_BTN_EXPORT_CSV) {
                DoExportHistoryCsv(hWnd);
                return 0;
            } else if (wmId == IDC_HIST_BTN_CLEAR) {
                DoClearHistory(hWnd);
                return 0;
            } else if (wmId == IDC_HIST_BTN_CLOSE) {
                DestroyWindow(hWnd);
                return 0;
            }
            break;
        }

        case WM_CLOSE:
            DestroyWindow(hWnd);
            return 0;

        default:
            break;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

void HistoryDialog::Show(HWND hParent, Storage::History& history, InsertCallback onInsert, ClearCallback onClear) {
    s_pHistory = &history;
    s_onInsert = onInsert;
    s_onClear = onClear;

    HINSTANCE hInstance = GetModuleHandle(nullptr);
    HICON hIconBig = (HICON)LoadImageW(hInstance, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR);
    HICON hIconSm = (HICON)LoadImageW(hInstance, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);

    WNDCLASSEXW wc = { sizeof(WNDCLASSEXW) };
    wc.lpfnWndProc = HistoryWndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"ZNumLockHistoryWnd";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.hIcon = hIconBig;
    wc.hIconSm = hIconSm;
    RegisterClassExW(&wc);

    int clientW = 560;
    int clientH = 425;

    RECT rcWin = { 0, 0, clientW, clientH };
    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE;
    DWORD exStyle = WS_EX_DLGMODALFRAME | WS_EX_TOPMOST;
    AdjustWindowRectEx(&rcWin, style, FALSE, exStyle);

    int winW = rcWin.right - rcWin.left;
    int winH = rcWin.bottom - rcWin.top;
    int x = (GetSystemMetrics(SM_CXSCREEN) - winW) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - winH) / 2;

    HWND hWnd = CreateWindowExW(exStyle, L"ZNumLockHistoryWnd", 
                                L"История вычислений — ZNumLock Calculator", 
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
