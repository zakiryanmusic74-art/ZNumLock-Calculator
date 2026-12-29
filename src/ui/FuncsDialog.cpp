#include "FuncsDialog.h"
#include "DialogTheme.h"
#include "../core/I18n.h"
#include "../core/Parser.h"
#include "../platform/AutoInsert.h"
#include "../resources/resource.h"
#include <algorithm>
#include <commctrl.h>
#include <cwctype>
#include <sstream>
#include <vector>
#include <windowsx.h>

namespace UI {

static Core::UdfEngine* s_pUdfEngine = nullptr;
static Core::MathEngine* s_pMathEngine = nullptr;
static Storage::Settings* s_pFuncsSettings = nullptr;
static FuncsDialog::InsertFuncCallback s_onInsertFunc = nullptr;
static HWND s_hBtnFav = nullptr;
static std::wstring s_initialCalcText;
static std::wstring s_lastCalculatedResult;
static std::vector<size_t> s_filteredIndices;

enum {
    IDC_FUNCS_COMBO_CAT = 401,
    IDC_FUNCS_SEARCH = 402,
    IDC_FUNCS_LIST = 403,
    IDC_FUNCS_DESC = 404,
    IDC_FUNCS_PARAM_INPUT = 405,
    IDC_FUNCS_BTN_CALC = 406,
    IDC_FUNCS_RESULT_LBL = 407,
    IDC_FUNCS_BTN_INSERT_CALL = 408,
    IDC_FUNCS_BTN_INSERT_RES = 409,
    IDC_FUNCS_BTN_COPY_RES = 410,
    IDC_FUNCS_BTN_CLOSE = 411,
    IDC_FUNCS_BTN_NEW = 412,
    IDC_FUNCS_BTN_EDIT = 413,
    IDC_FUNCS_BTN_DELETE = 414,
    IDC_FUNCS_BTN_FAV = 415,
    IDC_UE_NAME = 450,
    IDC_UE_PARAMS = 451,
    IDC_UE_FORMULA = 452,
    IDC_UE_DESC = 453,
    IDC_UE_OK = 454,
    IDC_UE_CANCEL = 455
};

struct UdfEditState {
    HWND hName = nullptr, hParams = nullptr, hFormula = nullptr, hDesc = nullptr;
    std::wstring initName, initParams, initFormula, initDesc;
    bool saved = false;
};
static UdfEditState s_ue;

static void PopulateCategories();
static void UpdateFuncsList();
static void UpdateFavButton();

static HFONT s_hFuncsFont = nullptr;
static HFONT s_hFuncsFontBold = nullptr;
static HFONT s_hFuncsFontMono = nullptr;
static HWND s_hFuncsTip = nullptr;

static void AddTipCtrl(HWND hTip, HWND hDlg, HWND hCtrl, const wchar_t* text) {
    if (!hTip || !hCtrl || !text || !text[0]) return;
    TOOLINFOW ti = {};
    ti.cbSize = TTTOOLINFOW_V2_SIZE;
    ti.uFlags = TTF_SUBCLASS | TTF_IDISHWND;
    ti.hwnd = hDlg;
    ti.uId = reinterpret_cast<UINT_PTR>(hCtrl);
    ti.lpszText = const_cast<LPWSTR>(text);
    SendMessageW(hTip, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&ti));
}

static LRESULT CALLBACK UdfEditorProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    LRESULT colorRes = 0;
    if (DialogTheme::HandleCtlColor(msg, wParam, lParam, colorRes)) return colorRes;

    switch (msg) {
        case WM_CREATE: {
            auto lbl = [&](const wchar_t* txt, int y) {
                HWND h = CreateWindowExW(0, L"STATIC", txt, WS_CHILD | WS_VISIBLE, 15, y, 390, 18, hWnd, nullptr, nullptr, nullptr);
                SendMessageW(h, WM_SETFONT, (WPARAM)s_hFuncsFontBold, TRUE);
            };
            lbl(I18n::Tr(L"Имя функции (латиница/цифры, без пробелов):", L"Function name (letters/digits, no spaces):"), 12);
            s_ue.hName = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", s_ue.initName.c_str(),
                WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 15, 32, 390, 24, hWnd, (HMENU)IDC_UE_NAME, nullptr, nullptr);
            SendMessageW(s_ue.hName, WM_SETFONT, (WPARAM)s_hFuncsFont, TRUE);

            lbl(I18n::Tr(L"Параметры через ';' (напр. a; b — пусто для константы):", L"Parameters separated by ';' (e.g. a; b — empty for constant):"), 64);
            s_ue.hParams = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", s_ue.initParams.c_str(),
                WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 15, 84, 390, 24, hWnd, (HMENU)IDC_UE_PARAMS, nullptr, nullptr);
            SendMessageW(s_ue.hParams, WM_SETFONT, (WPARAM)s_hFuncsFont, TRUE);

            lbl(I18n::Tr(L"Формула (напр. sqrt(a^2 + b^2)):", L"Formula (e.g. sqrt(a^2 + b^2)):"), 116);
            s_ue.hFormula = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", s_ue.initFormula.c_str(),
                WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 15, 136, 390, 24, hWnd, (HMENU)IDC_UE_FORMULA, nullptr, nullptr);
            SendMessageW(s_ue.hFormula, WM_SETFONT, (WPARAM)s_hFuncsFontMono, TRUE);

            lbl(I18n::Tr(L"Краткое описание (для чего нужна):", L"Short description (what it calculates):"), 168);
            s_ue.hDesc = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", s_ue.initDesc.c_str(),
                WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 15, 188, 390, 24, hWnd, (HMENU)IDC_UE_DESC, nullptr, nullptr);
            SendMessageW(s_ue.hDesc, WM_SETFONT, (WPARAM)s_hFuncsFont, TRUE);

            HWND hOk = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Сохранить формулу", L"Save formula"), WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                160, 224, 145, 28, hWnd, (HMENU)IDC_UE_OK, nullptr, nullptr);
            SendMessageW(hOk, WM_SETFONT, (WPARAM)s_hFuncsFontBold, TRUE);
            HWND hCancel = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Отмена", L"Cancel"), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                315, 224, 90, 28, hWnd, (HMENU)IDC_UE_CANCEL, nullptr, nullptr);
            SendMessageW(hCancel, WM_SETFONT, (WPARAM)s_hFuncsFont, TRUE);

            HWND hEdTip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr,
                WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
                CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
                hWnd, nullptr, nullptr, nullptr);
            if (hEdTip) {
                SetWindowPos(hEdTip, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
                SendMessageW(hEdTip, TTM_SETDELAYTIME, TTDT_INITIAL, 350);
                SendMessageW(hEdTip, TTM_SETMAXTIPWIDTH, 0, 320);
                AddTipCtrl(hEdTip, hWnd, s_ue.hName, I18n::Tr(L"Короткое имя для вызова в калькуляторе, например: skidka или area_wall.", L"Short identifier used in calculator, e.g. discount or wall_area."));
                AddTipCtrl(hEdTip, hWnd, s_ue.hParams, I18n::Tr(L"Имена аргументов через точку с запятой ';', например: price; pct. Оставьте пустым, если это константа.", L"Argument names separated by ';', e.g. price; pct. Leave empty for a constant."));
                AddTipCtrl(hEdTip, hWnd, s_ue.hFormula, I18n::Tr(L"Математическое выражение с этими параметрами, например: price*(1-pct/100).", L"Math expression using those parameters, e.g. price*(1-pct/100)."));
                AddTipCtrl(hEdTip, hWnd, s_ue.hDesc, I18n::Tr(L"Понятное пояснение своими словами, чтобы потом легко найти формулу поиском.", L"Brief note so you can easily find the formula via search."));
                AddTipCtrl(hEdTip, hWnd, hOk, I18n::Tr(L"Сохранить формулу в Functions\\Пользовательские.udf и сразу сделать её доступной.", L"Save formula to Functions\\Пользовательские.udf and make it available immediately."));
                AddTipCtrl(hEdTip, hWnd, hCancel, I18n::Tr(L"Закрыть редактор без сохранения.", L"Close editor without saving."));
            }
            DialogTheme::ApplyWindowTheme(hWnd);
            return 0;
        }
        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id == IDC_UE_OK) {
                auto getS = [](HWND h) {
                    int n = GetWindowTextLengthW(h);
                    std::wstring s(n + 1, 0);
                    GetWindowTextW(h, &s[0], n + 1);
                    s.pop_back();
                    while (!s.empty() && iswspace(s.front())) s.erase(s.begin());
                    while (!s.empty() && iswspace(s.back())) s.pop_back();
                    return s;
                };
                std::wstring nm = getS(s_ue.hName);
                std::wstring pm = getS(s_ue.hParams);
                std::wstring fm = getS(s_ue.hFormula);
                std::wstring ds = getS(s_ue.hDesc);

                std::vector<std::wstring> params;
                if (!pm.empty()) {
                    std::wstringstream ss(pm);
                    std::wstring tok;
                    while (std::getline(ss, tok, L';')) {
                        while (!tok.empty() && iswspace(tok.front())) tok.erase(tok.begin());
                        while (!tok.empty() && iswspace(tok.back())) tok.pop_back();
                        if (!tok.empty()) params.push_back(tok);
                    }
                }
                std::wstring err;
                if (!s_pUdfEngine || !s_pUdfEngine->SaveUserFunction(nm, params, fm, ds, err)) {
                    MessageBoxW(hWnd, err.empty() ? I18n::Tr(L"Ошибка сохранения формулы.", L"Failed to save formula.") : err.c_str(),
                                I18n::Tr(L"Редактор формул", L"Formula Editor"), MB_OK | MB_ICONWARNING);
                    return 0;
                }
                s_ue.saved = true;
                DestroyWindow(hWnd);
                return 0;
            } else if (id == IDC_UE_CANCEL) {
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

static bool OpenUdfEditor(HWND hParent, const Core::UdfFunction* existing) {
    s_ue = UdfEditState{};
    if (existing) {
        s_ue.initName = existing->name;
        for (size_t i = 0; i < existing->params.size(); ++i) {
            if (i > 0) s_ue.initParams += L"; ";
            s_ue.initParams += existing->params[i];
        }
        s_ue.initFormula = existing->formula;
        s_ue.initDesc = existing->description;
    }
    HINSTANCE hInst = GetModuleHandle(nullptr);
    WNDCLASSEXW wc = { sizeof(WNDCLASSEXW) };
    wc.lpfnWndProc = UdfEditorProc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"ZNumLockUdfEditorWnd";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = DialogTheme::BgBrush();
    RegisterClassExW(&wc);

    RECT rc = { 0, 0, 420, 266 };
    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE;
    DWORD ex = WS_EX_DLGMODALFRAME | WS_EX_TOPMOST;
    AdjustWindowRectEx(&rc, style, FALSE, ex);
    int w = rc.right - rc.left, h = rc.bottom - rc.top;
    int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;

    HWND hDlg = CreateWindowExW(ex, L"ZNumLockUdfEditorWnd",
        existing ? I18n::Tr(L"Редактировать формулу (.udf)", L"Edit Formula (.udf)") : I18n::Tr(L"Новая формула (.udf)", L"New Formula (.udf)"),
        style, x, y, w, h, hParent, nullptr, hInst, nullptr);
    EnableWindow(hParent, FALSE);
    MSG m;
    while (IsWindow(hDlg) && GetMessageW(&m, nullptr, 0, 0)) {
        if (!IsDialogMessageW(hDlg, &m)) { TranslateMessage(&m); DispatchMessageW(&m); }
    }
    EnableWindow(hParent, TRUE);
    SetForegroundWindow(hParent);
    return s_ue.saved;
}

static HWND s_hComboCat = nullptr;
static HWND s_hSearch = nullptr;
static HWND s_hList = nullptr;
static HWND s_hDesc = nullptr;
static HWND s_hParamInput = nullptr;
static HWND s_hResultLbl = nullptr;
static HWND s_hBanner = nullptr;
static HWND s_hLblCat = nullptr;
static HWND s_hLblSearch = nullptr;
static HWND s_hLblCalcBox = nullptr;
static HWND s_hBtnCalc = nullptr;
static HWND s_hBtnInsertCall = nullptr;
static HWND s_hBtnInsertRes = nullptr;
static HWND s_hBtnCopyRes = nullptr;
static HWND s_hBtnNew = nullptr;
static HWND s_hBtnEdit = nullptr;
static HWND s_hBtnDel = nullptr;
static HWND s_hBtnClose = nullptr;
static HBRUSH s_hBannerBrush = nullptr;
static double s_splitRatio = 0.50;
static bool s_draggingSplit = false;
static RECT s_rcSplitter = {};

static void LayoutFuncsDialog(int w, int h) {
    if (w < 400 || h < 350) return;
    const int pad = 15;
    const int gap = 12;
    int innerW = w - pad * 2;
    if (s_hBanner) MoveWindow(s_hBanner, pad, 10, innerW, 52, TRUE);

    int usableW = innerW - gap;
    int leftW = static_cast<int>(usableW * s_splitRatio);
    if (leftW < 220) leftW = 220;
    if (leftW > usableW - 220) leftW = usableW - 220;
    int rightX = pad + leftW + gap;
    int rightW = w - pad - rightX;

    if (s_hLblCat) MoveWindow(s_hLblCat, pad, 68, leftW, 18, TRUE);
    if (s_hComboCat) MoveWindow(s_hComboCat, pad, 88, leftW, 240, TRUE);

    if (s_hLblSearch) MoveWindow(s_hLblSearch, rightX, 68, rightW, 18, TRUE);
    int favW = 37;
    if (s_hSearch) MoveWindow(s_hSearch, rightX, 88, rightW - favW - 6, 25, TRUE);
    if (s_hBtnFav) MoveWindow(s_hBtnFav, rightX + rightW - favW, 87, favW, 26, TRUE);

    int btnRowY = h - pad - 32;
    int calcRowY = btnRowY - 40;
    int calcLblY = calcRowY - 22;
    int listTop = 123;
    int listH = calcLblY - listTop - 10;
    if (listH < 120) listH = 120;

    s_rcSplitter = { pad + leftW, listTop, rightX, listTop + listH };

    if (s_hList) MoveWindow(s_hList, pad, listTop, leftW, listH, TRUE);
    if (s_hDesc) MoveWindow(s_hDesc, rightX, listTop, rightW, listH, TRUE);

    if (s_hLblCalcBox) MoveWindow(s_hLblCalcBox, pad, calcLblY, innerW, 20, TRUE);
    if (s_hParamInput) MoveWindow(s_hParamInput, pad, calcRowY, leftW, 26, TRUE);
    if (s_hBtnCalc) MoveWindow(s_hBtnCalc, rightX, calcRowY - 1, 114, 28, TRUE);
    if (s_hResultLbl) MoveWindow(s_hResultLbl, rightX + 124, calcRowY + 3, rightW - 124, 22, TRUE);

    // Bottom buttons row
    if (s_hBtnInsertCall) MoveWindow(s_hBtnInsertCall, pad, btnRowY, 138, 32, TRUE);
    if (s_hBtnInsertRes) MoveWindow(s_hBtnInsertRes, pad + 143, btnRowY, 112, 32, TRUE);
    if (s_hBtnCopyRes) MoveWindow(s_hBtnCopyRes, pad + 260, btnRowY, 90, 32, TRUE);

    // Right-aligned management + close buttons
    int rx = w - pad;
    if (s_hBtnClose) { rx -= 85; MoveWindow(s_hBtnClose, rx, btnRowY, 85, 32, TRUE); rx -= 8; }
    if (s_hBtnDel) { rx -= 76; MoveWindow(s_hBtnDel, rx, btnRowY, 76, 32, TRUE); rx -= 5; }
    if (s_hBtnEdit) { rx -= 82; MoveWindow(s_hBtnEdit, rx, btnRowY, 82, 32, TRUE); rx -= 5; }
    if (s_hBtnNew) { rx -= 74; MoveWindow(s_hBtnNew, rx, btnRowY, 74, 32, TRUE); }
}

static std::wstring ToLowerStr(const std::wstring& s) {
    std::wstring res = s;
    std::transform(res.begin(), res.end(), res.begin(), ::towlower);
    return res;
}

static std::wstring BuildFunctionDetails(const Core::UdfFunction& fn) {
    std::wstring text;
    text += I18n::TrS(L"📌 ФУНКЦИЯ: ", L"📌 FUNCTION: ") + fn.name;
    if (!fn.params.empty()) {
        text += L"(";
        for (size_t p = 0; p < fn.params.size(); ++p) {
            if (p > 0) text += L"; ";
            text += fn.params[p];
        }
        text += L")";
    }
    std::wstring catDisp = fn.category.empty() ? I18n::TrS(L"Общие", L"General") : I18n::TranslateUdfCategory(fn.category);
    std::wstring descDisp = I18n::TranslateUdfDescription(fn.description);
    text += I18n::TrS(L"\r\n📂 Категория: ", L"\r\n📂 Category: ") + catDisp + L"\r\n";
    text += L"────────────────────────────────────────────────────────\r\n\r\n";

    // Purpose / What it is for
    text += I18n::Tr(L"📝 ДЛЯ ЧЕГО НУЖНА:\r\n", L"📝 PURPOSE:\r\n");
    if (!descDisp.empty()) {
        text += descDisp + L"\r\n\r\n";
    } else {
        text += I18n::Tr(L"Инженерно-математический расчет по заданной формуле.\r\n\r\n", L"Engineering/math calculation using the formula below.\r\n\r\n");
    }

    // Mathematical formula
    text += I18n::Tr(L"📐 МАТЕМАТИЧЕСКАЯ ФОРМУЛА:\r\n", L"📐 FORMULA:\r\n");
    if (fn.isInternal) {
        text += fn.name + I18n::Tr(L" — встроенная оптимизированная функция ядра калькулятора\r\n\r\n", L" — built-in core calculator function\r\n\r\n");
    } else {
        text += fn.name + L" = " + fn.formula + L"\r\n\r\n";
    }

    // Parameters explanation
    if (!fn.params.empty()) {
        text += I18n::Tr(L"⚙️ ВХОДНЫЕ ПАРАМЕТРЫ (разделитель — точка с запятой ';'):\r\n", L"⚙️ PARAMETERS (separated by ';'):\r\n");
        for (const auto& param : fn.params) {
            text += L"  • " + param;
            if (param == L"x" || param == L"x1") text += I18n::Tr(L" — исходное числовое значение", L" — input numeric value");
            else if (param == L"y") text += I18n::Tr(L" — второе числовое значение", L" — second numeric value");
            else if (param == L"dn") text += I18n::Tr(L" — наружный диаметр изделия (мм)", L" — outer diameter (mm)");
            else if (param == L"sst") text += I18n::Tr(L" — толщина стенки (мм)", L" — wall thickness (mm)");
            else if (param == L"l") text += I18n::Tr(L" — длина трубы / балки (мм)", L" — pipe / beam length (mm)");
            else if (param == L"b") text += I18n::Tr(L" — ширина полки / стороны (мм)", L" — width / side (mm)");
            else if (param == L"h") text += I18n::Tr(L" — высота профиля (мм)", L" — height (mm)");
            else if (param == L"s") text += I18n::Tr(L" — толщина стенки / листа (мм)", L" — wall / sheet thickness (mm)");
            else if (param == L"t") text += I18n::Tr(L" — толщина полки (мм)", L" — flange thickness (mm)");
            else if (param == L"r") text += I18n::Tr(L" — радиус (мм)", L" — radius (mm)");
            else if (param == L"a") text += I18n::Tr(L" — сторона / габарит A (мм)", L" — side / dimension A (mm)");
            else text += I18n::Tr(L" — числовой аргумент", L" — numeric argument");
            text += L"\r\n";
        }
        text += L"\r\n";
    }

    // Usage example
    text += I18n::Tr(L"💡 ПРИМЕР ИСПОЛЬЗОВАНИЯ:\r\n", L"💡 EXAMPLE:\r\n");
    if (fn.params.size() == 1) {
        text += L"  " + fn.name + L"(25)\r\n";
        text += I18n::Tr(L"  Введите число в поле параметров ниже и нажмите кнопку «⚡ Рассчитать».\r\n",
                         L"  Enter a number below and click \"⚡ Calculate\".\r\n");
    } else if (fn.params.size() == 2) {
        text += L"  " + fn.name + L"(10; 20)\r\n";
        text += I18n::Tr(L"  Введите два числа через ';' (например: 10; 20) и нажмите «⚡ Рассчитать».\r\n",
                         L"  Enter two numbers separated by ';' (e.g. 10; 20) and click \"⚡ Calculate\".\r\n");
    } else if (fn.params.size() >= 3) {
        text += L"  " + fn.name + L"(100; 5; 1000)\r\n";
        text += I18n::Tr(L"  Введите параметры через ';' в поле ниже и нажмите «⚡ Рассчитать».\r\n",
                         L"  Enter parameters separated by ';' below and click \"⚡ Calculate\".\r\n");
    } else if (fn.params.empty()) {
        text += L"  " + fn.name + I18n::Tr(L" — константа, вставляется как готовое число.\r\n", L" — constant value.\r\n");
    }

    return text;
}

static std::vector<std::wstring> s_catKeys;

static void PopulateCategories() {
    if (!s_hComboCat || !s_pUdfEngine) return;
    SendMessageW(s_hComboCat, CB_RESETCONTENT, 0, 0);
    s_catKeys.clear();
    SendMessageW(s_hComboCat, CB_ADDSTRING, 0, (LPARAM)I18n::Tr(L"★ [Все категории]", L"★ [All categories]"));
    s_catKeys.push_back(L"");
    SendMessageW(s_hComboCat, CB_ADDSTRING, 0, (LPARAM)I18n::Tr(L"⭐ [Избранное]", L"⭐ [Favorites]"));
    s_catKeys.push_back(L"__FAV__");

    std::vector<std::wstring> cats;
    for (const auto& fn : s_pUdfEngine->GetAllFunctions()) {
        if (!fn.category.empty() && std::find(cats.begin(), cats.end(), fn.category) == cats.end()) {
            cats.push_back(fn.category);
        }
    }
    std::sort(cats.begin(), cats.end());

    for (const auto& cat : cats) {
        std::wstring disp = I18n::TranslateUdfCategory(cat);
        SendMessageW(s_hComboCat, CB_ADDSTRING, 0, (LPARAM)disp.c_str());
        s_catKeys.push_back(cat);
    }
    SendMessageW(s_hComboCat, CB_SETCURSEL, 0, 0);
}

static void UpdateFavButton() {
    if (!s_hBtnFav || !s_pFuncsSettings || !s_pUdfEngine) return;
    int sel = static_cast<int>(SendMessageW(s_hList, LB_GETCURSEL, 0, 0));
    if (sel != LB_ERR && sel < static_cast<int>(s_filteredIndices.size())) {
        const auto& fn = s_pUdfEngine->GetAllFunctions()[s_filteredIndices[sel]];
        bool isFav = s_pFuncsSettings->IsFavoriteFunc(fn.name);
        SetWindowTextW(s_hBtnFav, isFav ? L"★" : L"☆");
        EnableWindow(s_hBtnFav, TRUE);
    } else {
        SetWindowTextW(s_hBtnFav, L"☆");
        EnableWindow(s_hBtnFav, FALSE);
    }
}

static void UpdateFuncsList() {
    if (!s_hSearch || !s_hList || !s_pUdfEngine) return;

    wchar_t query[128] = {0};
    GetWindowTextW(s_hSearch, query, 128);
    std::wstring lowerQuery = ToLowerStr(query);

    int catSel = (int)SendMessageW(s_hComboCat, CB_GETCURSEL, 0, 0);
    std::wstring selectedCategory = (catSel > 0 && catSel < (int)s_catKeys.size()) ? s_catKeys[catSel] : L"";

    SendMessageW(s_hList, LB_RESETCONTENT, 0, 0);
    s_filteredIndices.clear();
    int maxTextWidth = 0;
    HDC hdcList = GetDC(s_hList);
    HFONT hOldListFont = (hdcList && s_hFuncsFont) ? (HFONT)SelectObject(hdcList, s_hFuncsFont) : nullptr;

    const auto& funcs = s_pUdfEngine->GetAllFunctions();
    for (size_t i = 0; i < funcs.size(); ++i) {
        const auto& fn = funcs[i];

        if (selectedCategory == L"__FAV__") {
            if (!s_pFuncsSettings || !s_pFuncsSettings->IsFavoriteFunc(fn.name)) continue;
        } else if (!selectedCategory.empty() && fn.category != selectedCategory) {
            continue;
        }

        std::wstring descDisp = I18n::TranslateUdfDescription(fn.description);
        std::wstring catDisp = I18n::TranslateUdfCategory(fn.category);

        if (lowerQuery.empty() || 
            ToLowerStr(fn.name).find(lowerQuery) != std::wstring::npos ||
            ToLowerStr(fn.description).find(lowerQuery) != std::wstring::npos ||
            ToLowerStr(descDisp).find(lowerQuery) != std::wstring::npos ||
            ToLowerStr(fn.category).find(lowerQuery) != std::wstring::npos ||
            ToLowerStr(catDisp).find(lowerQuery) != std::wstring::npos ||
            ToLowerStr(fn.formula).find(lowerQuery) != std::wstring::npos) {
            
            std::wstring itemStr = (s_pFuncsSettings && s_pFuncsSettings->IsFavoriteFunc(fn.name) ? L"★ " : L"") + fn.name;
            if (!fn.params.empty()) {
                itemStr += L"(";
                for (size_t p = 0; p < fn.params.size(); ++p) {
                    if (p > 0) itemStr += L"; ";
                    itemStr += fn.params[p];
                }
                itemStr += L")";
            }
            if (!descDisp.empty()) {
                itemStr += L" — " + descDisp;
            }

            SendMessageW(s_hList, LB_ADDSTRING, 0, (LPARAM)itemStr.c_str());
            s_filteredIndices.push_back(i);
            if (hdcList) {
                HFONT prevF = (HFONT)SelectObject(hdcList, s_hFuncsFontBold ? s_hFuncsFontBold : s_hFuncsFont);
                SIZE sz = {};
                GetTextExtentPoint32W(hdcList, itemStr.c_str(), static_cast<int>(itemStr.size()), &sz);
                if (sz.cx > maxTextWidth) maxTextWidth = sz.cx;
                SelectObject(hdcList, prevF);
            }
        }
    }
    if (hdcList) {
        if (hOldListFont) SelectObject(hdcList, hOldListFont);
        ReleaseDC(s_hList, hdcList);
    }
    SendMessageW(s_hList, LB_SETHORIZONTALEXTENT, static_cast<WPARAM>(maxTextWidth + 24), 0);

    if (!s_filteredIndices.empty()) {
        SendMessageW(s_hList, LB_SETCURSEL, 0, 0);
        const auto& fn = funcs[s_filteredIndices[0]];
        std::wstring descText = BuildFunctionDetails(fn);
        SetWindowTextW(s_hDesc, descText.c_str());

        if (fn.params.size() == 1 && !s_initialCalcText.empty()) {
            SetWindowTextW(s_hParamInput, s_initialCalcText.c_str());
        } else if (fn.params.empty()) {
            SetWindowTextW(s_hParamInput, I18n::Tr(L"(Константа)", L"(Constant)"));
        } else {
            SetWindowTextW(s_hParamInput, L"");
        }
    } else {
        SetWindowTextW(s_hDesc, I18n::Tr(
            L"По вашему запросу ничего не найдено.\r\nПопробуйте изменить категорию или поисковый запрос.",
            L"No functions match your query.\r\nTry changing the category or search text."));
        SetWindowTextW(s_hParamInput, L"");
    }
    s_lastCalculatedResult = L"";
    if (s_hResultLbl) SetWindowTextW(s_hResultLbl, I18n::Tr(L"Результат: —", L"Result: —"));
    UpdateFavButton();
}

static void DoCalculate() {
    int sel = static_cast<int>(SendMessageW(s_hList, LB_GETCURSEL, 0, 0));
    if (sel == LB_ERR || sel >= static_cast<int>(s_filteredIndices.size()) || !s_pUdfEngine || !s_pMathEngine) return;

    const auto& fn = s_pUdfEngine->GetAllFunctions()[s_filteredIndices[sel]];

    if (fn.params.empty()) {
        // Constant evaluation
        Core::Parser parser(fn.name, *s_pMathEngine, s_pUdfEngine);
        Core::Value val = parser.Evaluate();
        if (val.IsError()) {
            SetWindowTextW(s_hResultLbl, (I18n::TrS(L"Ошибка: ", L"Error: ") + val.errorMsg).c_str());
            s_lastCalculatedResult = L"";
        } else {
            s_lastCalculatedResult = val.FormatDec(-1, false);
            SetWindowTextW(s_hResultLbl, (I18n::TrS(L"Значение = ", L"Value = ") + s_lastCalculatedResult).c_str());
        }
        return;
    }

    wchar_t paramBuf[512] = {0};
    GetWindowTextW(s_hParamInput, paramBuf, 510);
    std::wstring pStr(paramBuf);
    while (!pStr.empty() && iswspace(pStr.front())) pStr.erase(pStr.begin());
    while (!pStr.empty() && iswspace(pStr.back())) pStr.pop_back();

    if (pStr.empty()) {
        SetWindowTextW(s_hResultLbl, I18n::Tr(L"⚠️ Введите значение параметра(ов)", L"⚠️ Enter parameter value(s)"));
        return;
    }

    // Split parameters by ';'
    std::vector<Core::Value> args;
    std::wstringstream pss(pStr);
    std::wstring argStr;
    while (std::getline(pss, argStr, L';')) {
        while (!argStr.empty() && iswspace(argStr.front())) argStr.erase(argStr.begin());
        while (!argStr.empty() && iswspace(argStr.back())) argStr.pop_back();
        if (!argStr.empty()) {
            Core::Parser p(argStr, *s_pMathEngine, s_pUdfEngine);
            args.push_back(p.Evaluate());
        }
    }

    if (args.size() != fn.params.size()) {
        std::wstring err = I18n::TrS(L"⚠️ Ожидается аргументов: ", L"⚠️ Expected args: ") + std::to_wstring(fn.params.size()) +
                           I18n::TrS(L", введено: ", L", got: ") + std::to_wstring(args.size());
        SetWindowTextW(s_hResultLbl, err.c_str());
        return;
    }

    Core::Value res = s_pUdfEngine->Execute(fn.name, args);
    if (res.IsError()) {
        SetWindowTextW(s_hResultLbl, (I18n::TrS(L"Ошибка: ", L"Error: ") + res.errorMsg).c_str());
        s_lastCalculatedResult = L"";
    } else {
        s_lastCalculatedResult = res.FormatDec(-1, false);
        SetWindowTextW(s_hResultLbl, (I18n::TrS(L"✅ Результат = ", L"✅ Result = ") + s_lastCalculatedResult).c_str());
    }
}

LRESULT CALLBACK FuncsDialog::FuncsWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    LRESULT colorRes = 0;
    if (DialogTheme::HandleCtlColor(msg, wParam, lParam, colorRes)) return colorRes;

    switch (msg) {
        case WM_CREATE: {
            if (!s_hFuncsFont) {
                s_hFuncsFont = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, 
                                           DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, 
                                           CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
                s_hFuncsFontBold = CreateFontW(15, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, 
                                               DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, 
                                               CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
                s_hFuncsFontMono = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, 
                                               DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, 
                                               CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
            }

            // 1. Top banner explaining what this library is and how to use it
            s_hBanner = CreateWindowExW(0, L"STATIC",
                I18n::Tr(
                    L"ℹ️  Библиотека формул содержит готовые расчёты (бизнес, кредиты, трубы, металлопрокат), перевод мер и мат. функции.\r\n"
                    L"Выберите функцию слева (окно и разделитель между панелями можно растягивать), либо вставьте формулу в калькулятор.",
                    L"ℹ️  The formula library includes ready-to-use business, engineering (pipes, steel), unit conversion, and math functions.\r\n"
                    L"Select a function on the left (window and center divider are resizable), or insert the call into the calculator."),
                WS_CHILD | WS_VISIBLE, 15, 10, 810, 52, hWnd, nullptr, nullptr, nullptr);
            SendMessageW(s_hBanner, WM_SETFONT, (WPARAM)s_hFuncsFont, TRUE);

            // 2. Category selection
            s_hLblCat = CreateWindowExW(0, L"STATIC", I18n::Tr(L"Категория формул:", L"Category:"),
                WS_CHILD | WS_VISIBLE, 15, 68, 350, 18, hWnd, nullptr, nullptr, nullptr);
            SendMessageW(s_hLblCat, WM_SETFONT, (WPARAM)s_hFuncsFontBold, TRUE);

            s_hComboCat = CreateWindowExW(0, L"COMBOBOX", L"",
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
                15, 88, 350, 240, hWnd, (HMENU)IDC_FUNCS_COMBO_CAT, nullptr, nullptr);
            SendMessageW(s_hComboCat, WM_SETFONT, (WPARAM)s_hFuncsFont, TRUE);

            // 3. Search edit
            s_hLblSearch = CreateWindowExW(0, L"STATIC", I18n::Tr(L"Поиск (по названию или описанию):", L"Search (by name or description):"),
                WS_CHILD | WS_VISIBLE, 380, 68, 445, 18, hWnd, nullptr, nullptr, nullptr);
            SendMessageW(s_hLblSearch, WM_SETFONT, (WPARAM)s_hFuncsFontBold, TRUE);

            s_hSearch = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                380, 88, 402, 25, hWnd, (HMENU)IDC_FUNCS_SEARCH, nullptr, nullptr);
            SendMessageW(s_hSearch, WM_SETFONT, (WPARAM)s_hFuncsFont, TRUE);

            s_hBtnFav = CreateWindowExW(0, L"BUTTON", L"☆",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                788, 87, 37, 26, hWnd, (HMENU)IDC_FUNCS_BTN_FAV, nullptr, nullptr);
            SendMessageW(s_hBtnFav, WM_SETFONT, (WPARAM)s_hFuncsFontBold, TRUE);

            // 4. Function list (owner-drawn rows with borders + horizontal scroll)
            s_hList = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
                WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL | LBS_NOTIFY | LBS_HASSTRINGS | LBS_OWNERDRAWFIXED,
                15, 123, 350, 340, hWnd, (HMENU)IDC_FUNCS_LIST, nullptr, nullptr);
            SendMessageW(s_hList, WM_SETFONT, (WPARAM)s_hFuncsFont, TRUE);

            // 5. Card with full function description and formula
            s_hDesc = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | WS_VSCROLL,
                380, 123, 445, 340, hWnd, (HMENU)IDC_FUNCS_DESC, nullptr, nullptr);
            SendMessageW(s_hDesc, WM_SETFONT, (WPARAM)s_hFuncsFont, TRUE);

            // 6. Interactive Calculation Panel
            s_hLblCalcBox = CreateWindowExW(0, L"STATIC",
                I18n::Tr(
                    L"⚡ Быстрый расчет: введите значение(я) параметров через ';' (например: 25 или 100; 5; 1000):",
                    L"⚡ Quick calculate: enter parameter(s) separated by ';' (e.g. 25 or 100; 5; 1000):"),
                WS_CHILD | WS_VISIBLE, 15, 474, 810, 20, hWnd, nullptr, nullptr, nullptr);
            SendMessageW(s_hLblCalcBox, WM_SETFONT, (WPARAM)s_hFuncsFontBold, TRUE);

            s_hParamInput = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                15, 496, 350, 26, hWnd, (HMENU)IDC_FUNCS_PARAM_INPUT, nullptr, nullptr);
            SendMessageW(s_hParamInput, WM_SETFONT, (WPARAM)s_hFuncsFont, TRUE);

            s_hBtnCalc = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"⚡ Рассчитать", L"⚡ Calculate"),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                380, 495, 114, 28, hWnd, (HMENU)IDC_FUNCS_BTN_CALC, nullptr, nullptr);
            SendMessageW(s_hBtnCalc, WM_SETFONT, (WPARAM)s_hFuncsFontBold, TRUE);

            s_hResultLbl = CreateWindowExW(0, L"STATIC", I18n::Tr(L"Результат: —", L"Result: —"),
                WS_CHILD | WS_VISIBLE,
                504, 499, 320, 22, hWnd, (HMENU)IDC_FUNCS_RESULT_LBL, nullptr, nullptr);
            SendMessageW(s_hResultLbl, WM_SETFONT, (WPARAM)s_hFuncsFontBold, TRUE);

            // 7. Action buttons row
            s_hBtnInsertCall = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"↵ Вставить формулу", L"↵ Insert call"),
                WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                15, 536, 138, 32, hWnd, (HMENU)IDC_FUNCS_BTN_INSERT_CALL, nullptr, nullptr);
            SendMessageW(s_hBtnInsertCall, WM_SETFONT, (WPARAM)s_hFuncsFont, TRUE);

            s_hBtnInsertRes = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Вставить ответ", L"Insert result"),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                158, 536, 112, 32, hWnd, (HMENU)IDC_FUNCS_BTN_INSERT_RES, nullptr, nullptr);
            SendMessageW(s_hBtnInsertRes, WM_SETFONT, (WPARAM)s_hFuncsFont, TRUE);

            s_hBtnCopyRes = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Копировать", L"Copy"),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                275, 536, 90, 32, hWnd, (HMENU)IDC_FUNCS_BTN_COPY_RES, nullptr, nullptr);
            SendMessageW(s_hBtnCopyRes, WM_SETFONT, (WPARAM)s_hFuncsFont, TRUE);

            s_hBtnNew = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"+ Новая", L"+ New"),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                492, 536, 74, 32, hWnd, (HMENU)IDC_FUNCS_BTN_NEW, nullptr, nullptr);
            SendMessageW(s_hBtnNew, WM_SETFONT, (WPARAM)s_hFuncsFontBold, TRUE);

            s_hBtnEdit = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Изменить", L"Edit"),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                571, 536, 82, 32, hWnd, (HMENU)IDC_FUNCS_BTN_EDIT, nullptr, nullptr);
            SendMessageW(s_hBtnEdit, WM_SETFONT, (WPARAM)s_hFuncsFont, TRUE);

            s_hBtnDel = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Удалить", L"Delete"),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                658, 536, 76, 32, hWnd, (HMENU)IDC_FUNCS_BTN_DELETE, nullptr, nullptr);
            SendMessageW(s_hBtnDel, WM_SETFONT, (WPARAM)s_hFuncsFont, TRUE);

            s_hBtnClose = CreateWindowExW(0, L"BUTTON", I18n::Tr(L"Закрыть", L"Close"),
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                742, 536, 85, 32, hWnd, (HMENU)IDC_FUNCS_BTN_CLOSE, nullptr, nullptr);
            SendMessageW(s_hBtnClose, WM_SETFONT, (WPARAM)s_hFuncsFont, TRUE);

            RECT rcInit = {};
            GetClientRect(hWnd, &rcInit);
            LayoutFuncsDialog(rcInit.right - rcInit.left, rcInit.bottom - rcInit.top);

            PopulateCategories();
            UpdateFuncsList();

            s_hFuncsTip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr,
                WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
                CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
                hWnd, nullptr, nullptr, nullptr);
            if (s_hFuncsTip) {
                SetWindowPos(s_hFuncsTip, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
                SendMessageW(s_hFuncsTip, TTM_SETDELAYTIME, TTDT_INITIAL, 350);
                SendMessageW(s_hFuncsTip, TTM_SETDELAYTIME, TTDT_AUTOPOP, 15000);
                SendMessageW(s_hFuncsTip, TTM_SETMAXTIPWIDTH, 0, 320);
                AddTipCtrl(s_hFuncsTip, hWnd, s_hComboCat, I18n::Tr(L"Фильтр формул по теме (бизнес, кредиты, строительство, конвертация и др.).", L"Filter formulas by category."));
                AddTipCtrl(s_hFuncsTip, hWnd, s_hSearch, I18n::Tr(L"Поиск по названию формулы или словам из описания (например: скидка, плитка, кредит).", L"Search by name or description keywords."));
                AddTipCtrl(s_hFuncsTip, hWnd, s_hList, I18n::Tr(L"Список доступных формул. Клик — показать описание, двойной клик — вставить в калькулятор.", L"Available formulas. Click for details; double-click to insert."));
                AddTipCtrl(s_hFuncsTip, hWnd, s_hDesc, I18n::Tr(L"Подробная карточка: назначение формулы, сама запись, параметры и пример.", L"Formula details: purpose, definition, parameters, and example."));
                AddTipCtrl(s_hFuncsTip, hWnd, s_hParamInput, I18n::Tr(L"Введите значения параметров через ';' (например: 5000; 15) для проверки расчёта прямо здесь.", L"Enter parameters separated by ';' (e.g. 5000; 15) to test here."));
                AddTipCtrl(s_hFuncsTip, hWnd, s_hBtnCalc, I18n::Tr(L"Посчитать выбранную формулу с введёнными параметрами.", L"Evaluate the selected formula with the entered parameters."));
                AddTipCtrl(s_hFuncsTip, hWnd, s_hBtnInsertCall, I18n::Tr(L"Вставить вызов формулы в строку ввода калькулятора.", L"Insert the formula call into the calculator input."));
                AddTipCtrl(s_hFuncsTip, hWnd, s_hBtnInsertRes, I18n::Tr(L"Вставить готовый числовой результат в строку ввода калькулятора.", L"Insert the calculated result into the calculator input."));
                AddTipCtrl(s_hFuncsTip, hWnd, s_hBtnCopyRes, I18n::Tr(L"Скопировать результат расчёта в буфер обмена.", L"Copy the calculated result to clipboard."));
                AddTipCtrl(s_hFuncsTip, hWnd, s_hBtnNew, I18n::Tr(L"Создать свою собственную формулу и сохранить её в библиотеку.", L"Create and save a custom formula."));
                AddTipCtrl(s_hFuncsTip, hWnd, s_hBtnEdit, I18n::Tr(L"Изменить выбранную пользовательскую формулу (или создать копию готовой).", L"Edit selected user formula (or copy a library formula)."));
                AddTipCtrl(s_hFuncsTip, hWnd, s_hBtnDel, I18n::Tr(L"Удалить выбранную пользовательскую формулу (встроенные защищены).", L"Delete selected user formula (built-in ones are protected)."));
                AddTipCtrl(s_hFuncsTip, hWnd, s_hBtnClose, I18n::Tr(L"Закрыть окно библиотеки функций.", L"Close Function Library."));
                AddTipCtrl(s_hFuncsTip, hWnd, s_hBtnFav, I18n::Tr(L"Закрепить или убрать формулу из избранного. На нижней панели калькулятора отображается до 10 формул (остальные доступны в меню ★).", L"Pin or unpin formula in favorites. Up to 10 appear on the calculator bar (more in the ★ menu)."));
            }
            DialogTheme::ApplyWindowTheme(hWnd);
            return 0;
        }

        case WM_GETMINMAXINFO: {
            auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
            mmi->ptMinTrackSize.x = 740;
            mmi->ptMinTrackSize.y = 540;
            return 0;
        }

        case WM_MEASUREITEM: {
            auto* mis = reinterpret_cast<MEASUREITEMSTRUCT*>(lParam);
            if (mis && mis->CtlID == IDC_FUNCS_LIST) {
                mis->itemHeight = 24;
                return TRUE;
            }
            break;
        }

        case WM_DRAWITEM: {
            auto* dis = reinterpret_cast<DRAWITEMSTRUCT*>(lParam);
            if (dis && dis->CtlID == IDC_FUNCS_LIST && dis->itemID != static_cast<UINT>(-1)) {
                HDC hdc = dis->hDC;
                RECT rc = dis->rcItem;
                bool selected = (dis->itemState & ODS_SELECTED) != 0;
                bool dark = DialogTheme::IsDark();

                COLORREF bg;
                if (selected) {
                    bg = dark ? RGB(42, 96, 168) : GetSysColor(COLOR_HIGHLIGHT);
                } else if (dis->itemID % 2 == 1) {
                    bg = dark ? RGB(38, 43, 53) : RGB(244, 247, 251);
                } else {
                    bg = dark ? DialogTheme::InputBgColor() : RGB(255, 255, 255);
                }
                HBRUSH hBg = CreateSolidBrush(bg);
                FillRect(hdc, &rc, hBg);
                DeleteObject(hBg);

                // Crisp bottom horizontal separator border between formula rows
                COLORREF borderCol = dark ? RGB(64, 72, 86) : RGB(214, 220, 228);
                HPEN hLine = CreatePen(PS_SOLID, 1, borderCol);
                HPEN oLine = (HPEN)SelectObject(hdc, hLine);
                MoveToEx(hdc, rc.left, rc.bottom - 1, nullptr);
                LineTo(hdc, rc.right, rc.bottom - 1);
                SelectObject(hdc, oLine);
                DeleteObject(hLine);

                int textLen = static_cast<int>(SendMessageW(dis->hwndItem, LB_GETTEXTLEN, dis->itemID, 0));
                if (textLen > 0) {
                    std::wstring full(textLen + 1, 0);
                    SendMessageW(dis->hwndItem, LB_GETTEXT, dis->itemID, reinterpret_cast<LPARAM>(&full[0]));
                    full.pop_back();

                    SetBkMode(hdc, TRANSPARENT);
                    RECT rt = rc;
                    rt.left += 6;
                    rt.right -= 6;
                    rt.bottom -= 1;

                    size_t sepPos = full.find(L" — ");
                    std::wstring leftPart = (sepPos != std::wstring::npos) ? full.substr(0, sepPos) : full;
                    std::wstring rightPart = (sepPos != std::wstring::npos) ? full.substr(sepPos) : L"";

                    // Highlight star if pinned favorite
                    if (!leftPart.empty() && leftPart[0] == L'★') {
                        COLORREF starCol = selected ? RGB(255, 230, 120) : (dark ? RGB(255, 205, 65) : RGB(200, 140, 0));
                        SetTextColor(hdc, starCol);
                        HFONT of = (HFONT)SelectObject(hdc, s_hFuncsFontBold ? s_hFuncsFontBold : s_hFuncsFont);
                        SIZE sSz = {};
                        GetTextExtentPoint32W(hdc, L"★ ", 2, &sSz);
                        DrawTextW(hdc, L"★", 1, &rt, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
                        rt.left += sSz.cx;
                        if (leftPart.size() >= 2 && leftPart[1] == L' ') leftPart = leftPart.substr(2);
                        else leftPart = leftPart.substr(1);
                        SelectObject(hdc, of);
                    }

                    // Bold function signature
                    COLORREF nameCol = selected ? RGB(255, 255, 255) : (dark ? RGB(225, 235, 250) : RGB(18, 42, 85));
                    SetTextColor(hdc, nameCol);
                    HFONT oName = (HFONT)SelectObject(hdc, s_hFuncsFontBold ? s_hFuncsFontBold : s_hFuncsFont);
                    SIZE nSz = {};
                    GetTextExtentPoint32W(hdc, leftPart.c_str(), static_cast<int>(leftPart.size()), &nSz);
                    DrawTextW(hdc, leftPart.c_str(), -1, &rt, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
                    rt.left += nSz.cx;
                    SelectObject(hdc, oName);

                    // Regular muted description
                    if (!rightPart.empty()) {
                        COLORREF descCol = selected ? RGB(230, 240, 255) : (dark ? RGB(178, 188, 204) : RGB(65, 72, 84));
                        SetTextColor(hdc, descCol);
                        HFONT oDesc = (HFONT)SelectObject(hdc, s_hFuncsFont);
                        DrawTextW(hdc, rightPart.c_str(), -1, &rt, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
                        SelectObject(hdc, oDesc);
                    }
                }

                if (dis->itemState & ODS_FOCUS) {
                    DrawFocusRect(hdc, &rc);
                }
                return TRUE;
            }
            break;
        }

        case WM_SETCURSOR: {
            if (LOWORD(lParam) == HTCLIENT) {
                POINT pt;
                GetCursorPos(&pt);
                ScreenToClient(hWnd, &pt);
                if (PtInRect(&s_rcSplitter, pt)) {
                    SetCursor(LoadCursor(nullptr, IDC_SIZEWE));
                    return TRUE;
                }
            }
            break;
        }

        case WM_LBUTTONDOWN: {
            POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
            if (PtInRect(&s_rcSplitter, pt)) {
                s_draggingSplit = true;
                SetCapture(hWnd);
                SetCursor(LoadCursor(nullptr, IDC_SIZEWE));
                return 0;
            }
            break;
        }

        case WM_MOUSEMOVE: {
            if (s_draggingSplit) {
                RECT rcC;
                GetClientRect(hWnd, &rcC);
                int w = rcC.right - rcC.left;
                int h = rcC.bottom - rcC.top;
                const int pad = 15, gap = 12;
                int usableW = w - pad * 2 - gap;
                if (usableW > 200) {
                    int x = GET_X_LPARAM(lParam);
                    double ratio = static_cast<double>(x - pad - gap / 2) / static_cast<double>(usableW);
                    if (ratio < 0.22) ratio = 0.22;
                    if (ratio > 0.78) ratio = 0.78;
                    s_splitRatio = ratio;
                    LayoutFuncsDialog(w, h);
                    InvalidateRect(hWnd, nullptr, FALSE);
                }
                return 0;
            }
            break;
        }

        case WM_LBUTTONUP: {
            if (s_draggingSplit) {
                s_draggingSplit = false;
                ReleaseCapture();
                return 0;
            }
            break;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);
            // Subtle draggable grip dots in the splitter gap
            if (s_rcSplitter.right > s_rcSplitter.left && s_rcSplitter.bottom > s_rcSplitter.top) {
                bool dark = DialogTheme::IsDark();
                COLORREF dotCol = dark ? RGB(115, 125, 145) : RGB(150, 158, 170);
                int cx = (s_rcSplitter.left + s_rcSplitter.right) / 2;
                int cy = (s_rcSplitter.top + s_rcSplitter.bottom) / 2;
                HPEN hp = CreatePen(PS_SOLID, 1, dark ? RGB(70, 78, 92) : RGB(210, 214, 222));
                HPEN op = (HPEN)SelectObject(hdc, hp);
                MoveToEx(hdc, cx, s_rcSplitter.top + 8, nullptr);
                LineTo(hdc, cx, s_rcSplitter.bottom - 8);
                SelectObject(hdc, op);
                DeleteObject(hp);
                HBRUSH hb = CreateSolidBrush(dotCol);
                for (int dy = -16; dy <= 16; dy += 8) {
                    RECT rd = { cx - 2, cy + dy - 2, cx + 2, cy + dy + 2 };
                    FillRect(hdc, &rd, hb);
                }
                DeleteObject(hb);
            }
            EndPaint(hWnd, &ps);
            return 0;
        }

        case WM_SIZE: {
            if (wParam != SIZE_MINIMIZED) {
                LayoutFuncsDialog(LOWORD(lParam), HIWORD(lParam));
                InvalidateRect(hWnd, nullptr, TRUE);
            }
            return 0;
        }

        case WM_COMMAND: {
            int wmId = LOWORD(wParam);
            int wmEvent = HIWORD(wParam);

            if (wmId == IDC_FUNCS_COMBO_CAT && wmEvent == CBN_SELCHANGE) {
                UpdateFuncsList();
                return 0;
            }

            if (wmId == IDC_FUNCS_SEARCH && wmEvent == EN_CHANGE) {
                UpdateFuncsList();
                return 0;
            }

            if (wmId == IDC_FUNCS_LIST && wmEvent == LBN_SELCHANGE) {
                int sel = static_cast<int>(SendMessageW(s_hList, LB_GETCURSEL, 0, 0));
                if (sel != LB_ERR && sel < static_cast<int>(s_filteredIndices.size()) && s_pUdfEngine) {
                    const auto& fn = s_pUdfEngine->GetAllFunctions()[s_filteredIndices[sel]];
                    std::wstring descText = BuildFunctionDetails(fn);
                    SetWindowTextW(s_hDesc, descText.c_str());

                    if (fn.params.size() == 1 && !s_initialCalcText.empty()) {
                        SetWindowTextW(s_hParamInput, s_initialCalcText.c_str());
                    } else if (fn.params.empty()) {
                        SetWindowTextW(s_hParamInput, I18n::Tr(L"(Константа)", L"(Constant)"));
                    } else {
                        SetWindowTextW(s_hParamInput, L"");
                    }
                    s_lastCalculatedResult = L"";
                    SetWindowTextW(s_hResultLbl, I18n::Tr(L"Результат: —", L"Result: —"));
                }
                UpdateFavButton();
                return 0;
            }

            if (wmId == IDC_FUNCS_BTN_FAV) {
                int sel = static_cast<int>(SendMessageW(s_hList, LB_GETCURSEL, 0, 0));
                if (sel != LB_ERR && sel < static_cast<int>(s_filteredIndices.size()) && s_pUdfEngine && s_pFuncsSettings) {
                    const auto& fn = s_pUdfEngine->GetAllFunctions()[s_filteredIndices[sel]];
                    std::wstring keepName = fn.name;
                    bool pinned = s_pFuncsSettings->ToggleFavoriteFunc(keepName);
                    s_pFuncsSettings->Save(Storage::Settings::GetDefaultIniPath());
                    size_t totalFav = s_pFuncsSettings->GetFavoriteList().size();
                    UpdateFuncsList();
                    for (size_t k = 0; k < s_filteredIndices.size(); ++k) {
                        if (s_pUdfEngine->GetAllFunctions()[s_filteredIndices[k]].name == keepName) {
                            SendMessageW(s_hList, LB_SETCURSEL, static_cast<WPARAM>(k), 0);
                            break;
                        }
                    }
                    UpdateFavButton();
                    if (s_hResultLbl) {
                        std::wstring msg = (pinned ? I18n::TrS(L"★ В избранном: ", L"★ Pinned: ") : I18n::TrS(L"☆ Убрано. Всего: ", L"☆ Removed. Total: ")) +
                                           std::to_wstring(totalFav) +
                                           I18n::TrS(L" (на панели до 10)", L" (up to 10 on bar)");
                        SetWindowTextW(s_hResultLbl, msg.c_str());
                    }
                }
                return 0;
            }

            if (wmId == IDC_FUNCS_BTN_CALC) {
                DoCalculate();
                return 0;
            }

            if ((wmId == IDC_FUNCS_LIST && wmEvent == LBN_DBLCLK) || wmId == IDC_FUNCS_BTN_INSERT_CALL) {
                int sel = static_cast<int>(SendMessageW(s_hList, LB_GETCURSEL, 0, 0));
                if (sel != LB_ERR && sel < static_cast<int>(s_filteredIndices.size()) && s_pUdfEngine) {
                    const auto& fn = s_pUdfEngine->GetAllFunctions()[s_filteredIndices[sel]];
                    
                    wchar_t pBuf[512] = {0};
                    GetWindowTextW(s_hParamInput, pBuf, 510);
                    std::wstring pStr(pBuf);
                    while (!pStr.empty() && iswspace(pStr.front())) pStr.erase(pStr.begin());
                    while (!pStr.empty() && iswspace(pStr.back())) pStr.pop_back();

                    std::wstring callStr;
                    if (fn.params.empty()) {
                        callStr = fn.name;
                    } else if (!pStr.empty() && pStr != L"(Константа)" && pStr != L"(Constant)") {
                        callStr = fn.name + L"(" + pStr + L")";
                    } else {
                        callStr = fn.name + L"(";
                    }

                    if (s_onInsertFunc) {
                        s_onInsertFunc(callStr);
                    }
                    DestroyWindow(hWnd);
                }
                return 0;
            }

            if (wmId == IDC_FUNCS_BTN_INSERT_RES) {
                if (s_lastCalculatedResult.empty()) {
                    DoCalculate();
                }
                if (!s_lastCalculatedResult.empty() && s_onInsertFunc) {
                    s_onInsertFunc(s_lastCalculatedResult);
                    DestroyWindow(hWnd);
                }
                return 0;
            }

            if (wmId == IDC_FUNCS_BTN_COPY_RES) {
                if (s_lastCalculatedResult.empty()) {
                    DoCalculate();
                }
                if (!s_lastCalculatedResult.empty()) {
                    Platform::AutoInsert::CopyToClipboard(hWnd, s_lastCalculatedResult);
                }
                return 0;
            }

            if (wmId == IDC_FUNCS_BTN_NEW) {
                if (OpenUdfEditor(hWnd, nullptr)) {
                    PopulateCategories();
                    UpdateFuncsList();
                }
                return 0;
            }

            if (wmId == IDC_FUNCS_BTN_EDIT) {
                int sel = static_cast<int>(SendMessageW(s_hList, LB_GETCURSEL, 0, 0));
                if (sel != LB_ERR && sel < static_cast<int>(s_filteredIndices.size()) && s_pUdfEngine) {
                    const auto& fn = s_pUdfEngine->GetAllFunctions()[s_filteredIndices[sel]];
                    if (fn.isInternal) {
                        MessageBoxW(hWnd, I18n::Tr(
                                        L"Встроенную функцию ядра изменить нельзя. Создайте новую формулу с другим именем.",
                                        L"Built-in core functions cannot be modified. Create a new formula with another name."),
                                    I18n::Tr(L"Редактор формул", L"Formula Editor"), MB_OK | MB_ICONINFORMATION);
                    } else if (OpenUdfEditor(hWnd, &fn)) {
                        PopulateCategories();
                        UpdateFuncsList();
                    }
                }
                return 0;
            }

            if (wmId == IDC_FUNCS_BTN_DELETE) {
                int sel = static_cast<int>(SendMessageW(s_hList, LB_GETCURSEL, 0, 0));
                if (sel != LB_ERR && sel < static_cast<int>(s_filteredIndices.size()) && s_pUdfEngine) {
                    const auto& fn = s_pUdfEngine->GetAllFunctions()[s_filteredIndices[sel]];
                    if (!fn.isUserDefined) {
                        MessageBoxW(hWnd, I18n::Tr(
                                        L"Удалять можно только пользовательские формулы (из Пользовательские.udf).",
                                        L"Only user-defined formulas (from Пользовательские.udf) can be deleted."),
                                    I18n::Tr(L"Удаление формулы", L"Delete Formula"), MB_OK | MB_ICONINFORMATION);
                    } else if (MessageBoxW(hWnd, (I18n::TrS(L"Удалить формулу «", L"Delete formula \"") + fn.name + I18n::TrS(L"»?", L"\"?")).c_str(),
                                           I18n::Tr(L"Подтверждение", L"Confirm"), MB_YESNO | MB_ICONQUESTION) == IDYES) {
                        std::wstring err;
                        if (!s_pUdfEngine->DeleteUserFunction(fn.name, err)) {
                            MessageBoxW(hWnd, err.c_str(), I18n::Tr(L"Ошибка", L"Error"), MB_OK | MB_ICONWARNING);
                        } else {
                            PopulateCategories();
                            UpdateFuncsList();
                        }
                    }
                }
                return 0;
            }

            if (wmId == IDC_FUNCS_BTN_CLOSE) {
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

void FuncsDialog::Show(HWND hParent, Core::UdfEngine& udfEngine, Core::MathEngine& mathEngine, 
                       const std::wstring& currentCalcText, InsertFuncCallback onInsert,
                       Storage::Settings* pSettings) {
    s_pUdfEngine = &udfEngine;
    s_pMathEngine = &mathEngine;
    s_pFuncsSettings = pSettings;
    s_initialCalcText = currentCalcText;
    s_lastCalculatedResult = L"";
    s_onInsertFunc = onInsert;
    if (pSettings) DialogTheme::SetTheme(pSettings->theme);

    HINSTANCE hInstance = GetModuleHandle(nullptr);
    HICON hIconBig = (HICON)LoadImageW(hInstance, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR);
    HICON hIconSm = (HICON)LoadImageW(hInstance, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);

    WNDCLASSEXW wc = { sizeof(WNDCLASSEXW) };
    wc.lpfnWndProc = FuncsWndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"ZNumLockFuncsWnd";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = DialogTheme::BgBrush();
    wc.hIcon = hIconBig;
    wc.hIconSm = hIconSm;
    RegisterClassExW(&wc);

    int clientW = 860;
    int clientH = 590;

    RECT rcWin = { 0, 0, clientW, clientH };
    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_MAXIMIZEBOX | WS_VISIBLE;
    DWORD exStyle = WS_EX_TOPMOST;
    AdjustWindowRectEx(&rcWin, style, FALSE, exStyle);

    int winW = rcWin.right - rcWin.left;
    int winH = rcWin.bottom - rcWin.top;
    int x = (GetSystemMetrics(SM_CXSCREEN) - winW) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - winH) / 2;

    HWND hWnd = CreateWindowExW(exStyle, L"ZNumLockFuncsWnd", 
                                I18n::Tr(L"Библиотека формул, конвертеров и функций — ZNumLock Calculator",
                                         L"Function, Converter & Formula Library — ZNumLock Calculator"), 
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
