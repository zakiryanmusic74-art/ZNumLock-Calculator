#include "MainWindow.h"
#include "../core/AppVersion.h"
#include "../core/I18n.h"
#include "../platform/CurrencyRates.h"
#include "../platform/Updater.h"
#include "UpdateDialog.h"
#include <thread>
#include "SettingsDialog.h"

static constexpr UINT WM_APP_UPDATE_FOUND = WM_APP + 55;
#include "HistoryDialog.h"
#include "FuncsDialog.h"
#include "NotepadDialog.h"
#include "CurrencyDialog.h"
#include "DialogTheme.h"
#include "AboutDialog.h"
#include "DateTimeDialog.h"
#include "SplitDialog.h"
#include "../core/Parser.h"
#include "../core/OfficeTools.h"
#include "../platform/KeyboardHook.h"
#include "../platform/AutoInsert.h"
#include "../resources/resource.h"
#include <windowsx.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shlwapi.h>
#include <cmath>

#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "comdlg32.lib")

namespace UI {

MainWindow& MainWindow::Instance() {
    static MainWindow inst;
    return inst;
}

MainWindow::MainWindow() : m_udfEngine(m_engine) {}

MainWindow::~MainWindow() {
    if (m_hToolTip) DestroyWindow(m_hToolTip);
    if (m_hFontTitle) DeleteObject(m_hFontTitle);
    if (m_hFontNormal) DeleteObject(m_hFontNormal);
    if (m_hFontEdit) DeleteObject(m_hFontEdit);
    if (m_hFontResult) DeleteObject(m_hFontResult);
    if (m_hFontSmall) DeleteObject(m_hFontSmall);
    if (m_hFontHistory) DeleteObject(m_hFontHistory);
    if (m_hEditBrush) DeleteObject(m_hEditBrush);
    if (m_hHistoryBrush) DeleteObject(m_hHistoryBrush);
    if (m_hIconBig) DestroyIcon(m_hIconBig);
    if (m_hIconSm) DestroyIcon(m_hIconSm);
}

void MainWindow::GetBaseSize(int& baseW, int& baseH) const {
    if (m_miniBar) {
        baseW = 370;
        baseH = 82;
        return;
    }
    baseW = 370;
    baseH = 316;
    if (m_settings.viewMode == Storage::ViewMode::Engineering ||
        m_settings.viewMode == Storage::ViewMode::Statistical ||
        m_settings.viewMode == Storage::ViewMode::Financial ||
        m_settings.viewMode == Storage::ViewMode::Converter) {
        baseH = 264;
    } else if (m_settings.viewMode == Storage::ViewMode::Programmer) {
        baseH = 284;
    } else if (m_settings.viewMode == Storage::ViewMode::Simple) {
        baseW = 241;
        baseH = 236;
    }
    // Extra height for 2-row pinned favorite formulas bar (up to 10 buttons)
    baseH += 52;
}

bool MainWindow::HasAnyMemoryValue() const {
    for (int i = 0; i <= 9; ++i) {
        if (!m_engine.IsMemoryEmpty(i)) return true;
    }
    return false;
}

void MainWindow::EnsureWindowOnScreen(int& winX, int& winY, int winW, int winH) {
    RECT rc = { winX, winY, winX + winW, winY + winH };
    HMONITOR hMon = MonitorFromRect(&rc, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi = { sizeof(MONITORINFO) };
    if (GetMonitorInfoW(hMon, &mi)) {
        const RECT& work = mi.rcWork;
        if (winX + winW > work.right) winX = work.right - winW;
        if (winY + winH > work.bottom) winY = work.bottom - winH;
        if (winX < work.left) winX = work.left;
        if (winY < work.top) winY = work.top;
    }
}

void MainWindow::RecreateFonts() {
    if (m_hFontTitle) DeleteObject(m_hFontTitle);
    if (m_hFontNormal) DeleteObject(m_hFontNormal);
    if (m_hFontEdit) DeleteObject(m_hFontEdit);
    if (m_hFontSmall) DeleteObject(m_hFontSmall);
    if (m_hFontHistory) DeleteObject(m_hFontHistory);

    int hTitle = Scaled(14);
    int hNormal = Scaled(13);
    int hEdit = Scaled(16);
    int hSmall = Scaled(11);
    int hHist = Scaled(12);

    m_hFontTitle = CreateFontW(hTitle, 0, 0, 0, FW_BOLD, TRUE, FALSE, FALSE, 
                               DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, 
                               CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Times New Roman");
    m_hFontNormal = CreateFontW(hNormal, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, 
                                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, 
                                CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    m_hFontEdit = CreateFontW(hEdit, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, 
                              DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, 
                              CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    m_hFontHistory = CreateFontW(hHist, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, 
                                 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, 
                                 CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    m_hFontSmall = CreateFontW(hSmall, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, 
                               DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, 
                               CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

    if (m_hEdit) SendMessageW(m_hEdit, WM_SETFONT, (WPARAM)m_hFontEdit, TRUE);
    if (m_hHistory) SendMessageW(m_hHistory, WM_SETFONT, (WPARAM)m_hFontHistory, TRUE);
}

bool MainWindow::Initialize(HINSTANCE hInstance, int nCmdShow) {
    m_hInstance = hInstance;

    // Load icons
    m_hIconBig = (HICON)LoadImageW(m_hInstance, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR);
    m_hIconSm = (HICON)LoadImageW(m_hInstance, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);
    if (!m_hIconBig) m_hIconBig = LoadIconW(nullptr, IDI_APPLICATION);
    if (!m_hIconSm) m_hIconSm = m_hIconBig;

    // Load settings & history
    m_settings.Load(Storage::Settings::GetDefaultIniPath());
    DialogTheme::SetTheme(m_settings.theme);
    m_history.Load(Storage::History::GetDefaultHistoryPath());

    // Load UDF Functions
    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    std::wstring basePath = exePath;
    size_t lastSlash = basePath.rfind(L'\\');
    if (lastSlash != std::wstring::npos) {
        basePath = basePath.substr(0, lastSlash);
    }
    std::wstring funcsDir = basePath + L"\\Functions";
    if (GetFileAttributesW(funcsDir.c_str()) == INVALID_FILE_ATTRIBUTES) {
        funcsDir = basePath + L"\\Функции";
    }
    m_udfEngine.LoadDirectory(funcsDir);

    // Synchronize engine modes
    m_engine.trigMode = static_cast<Core::TrigMode>(m_settings.trigMode);

    // Register Window Class
    WNDCLASSEXW wc = { sizeof(WNDCLASSEXW) };
    wc.lpfnWndProc = MainWindow::WndProc;
    wc.hInstance = m_hInstance;
    wc.lpszClassName = L"ZNumLockCalcMainWindow";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr; // Double buffered
    wc.hIcon = m_hIconBig;
    wc.hIconSm = m_hIconSm;
    RegisterClassExW(&wc);

    m_currentScale = m_settings.uiScalePercent / 100.0f;
    // Create Fonts
    RecreateFonts();

    int baseW = 370, baseH = 316;
    GetBaseSize(baseW, baseH);

    int clientW = (int)std::round(baseW * m_currentScale);
    int clientH = (int)std::round(baseH * m_currentScale);

    DWORD style = WS_POPUP | WS_BORDER | WS_SYSMENU | WS_CLIPCHILDREN;
    DWORD exStyle = WS_EX_APPWINDOW;
    if (m_settings.alwaysOnTop) exStyle |= WS_EX_TOPMOST;

    RECT rcWin = { 0, 0, clientW, clientH };
    AdjustWindowRectEx(&rcWin, style, FALSE, exStyle);
    int winW = rcWin.right - rcWin.left;
    int winH = rcWin.bottom - rcWin.top;

    int winX = (m_settings.windowX >= 0) ? m_settings.windowX : (GetSystemMetrics(SM_CXSCREEN) - winW) / 2;
    int winY = (m_settings.windowY >= 0) ? m_settings.windowY : (GetSystemMetrics(SM_CYSCREEN) - winH) / 2;
    EnsureWindowOnScreen(winX, winY, winW, winH);

    m_hWnd = CreateWindowExW(exStyle, L"ZNumLockCalcMainWindow", L"ZNumLock Calculator", 
                             style, winX, winY, winW, winH, nullptr, nullptr, m_hInstance, this);

    if (!m_hWnd) return false;

    if (m_hIconBig) SendMessageW(m_hWnd, WM_SETICON, ICON_BIG, (LPARAM)m_hIconBig);
    if (m_hIconSm) SendMessageW(m_hWnd, WM_SETICON, ICON_SMALL, (LPARAM)m_hIconSm);

    // Rounded window region
    HRGN hRgn = CreateRoundRectRgn(0, 0, winW, winH, 6, 6);
    SetWindowRgn(m_hWnd, hRgn, TRUE);

    // Create History Memo Control (eHistory)
    m_hHistory = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", 
                                 WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | WS_VSCROLL, 
                                 Scaled(8), Scaled(32), Scaled(311), Scaled(66), m_hWnd, (HMENU)102, m_hInstance, nullptr);
    SendMessageW(m_hHistory, WM_SETFONT, (WPARAM)m_hFontHistory, TRUE);

    // Subclass History Control to detect double clicks and load calculations
    SetWindowLongPtrW(m_hHistory, GWLP_USERDATA, (LONG_PTR)this);
    m_pOrigHistoryProc = (WNDPROC)SetWindowLongPtrW(m_hHistory, GWLP_WNDPROC, (LONG_PTR)MainWindow::HistorySubclassProc);

    // Populate history from stored history
    const auto& items = m_history.GetItems();
    std::wstring histText;
    for (const auto& item : items) {
        histText += item.expression + L" = " + item.result + L"\r\n";
    }
    if (!histText.empty()) {
        SetWindowTextW(m_hHistory, histText.c_str());
        SendMessageW(m_hHistory, EM_SETSEL, (WPARAM)histText.length(), (LPARAM)histText.length());
        SendMessageW(m_hHistory, EM_SCROLLCARET, 0, 0);
    }

    // Create Edit Control (eExpression)
    m_hEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", 
                              WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | ES_LEFT, 
                              Scaled(8), Scaled(106), Scaled(350), Scaled(22), m_hWnd, (HMENU)101, m_hInstance, nullptr);
    SendMessageW(m_hEdit, WM_SETFONT, (WPARAM)m_hFontEdit, TRUE);

    // Subclass Edit Control
    SetWindowLongPtrW(m_hEdit, GWLP_USERDATA, (LONG_PTR)this);
    m_pOrigEditProc = (WNDPROC)SetWindowLongPtrW(m_hEdit, GWLP_WNDPROC, (LONG_PTR)MainWindow::EditSubclassProc);

    // Tray Icon
    m_tray.Create(m_hWnd, m_hIconSm ? m_hIconSm : m_hIconBig, L"ZNumLock Calculator");

    // Install Keyboard Hook
    Platform::KeyboardHook::Instance().Install(m_hWnd, [this]() {
        this->OnHotkeyTriggered();
    });
    Platform::KeyboardHook::Instance().UpdateSettings(m_settings);

    // Initial Layout & View
    m_skinNames = SkinLoader::ListSkins();
    if (!m_settings.skinFile.empty()) {
        m_skinLoader.Load(m_settings.skinFile);
    }
    ApplyOpacity();
    ApplyLayoutForClient(clientW, clientH, winW, winH);

    // If first run: prompt settings dialog first
    if (m_settings.isFirstRun) {
        ShowWindow(m_hWnd, SW_SHOW);
        SetForegroundWindow(m_hWnd);
        SetFocus(m_hEdit);
        SettingsDialog::Show(m_hWnd, m_settings, [this](const Storage::Settings& s) {
            this->ApplySettings(s);
        });
    } else if (!m_settings.startHidden) {
        ShowWindow(m_hWnd, SW_SHOW);
        SetForegroundWindow(m_hWnd);
        SetFocus(m_hEdit);
    }

    if (m_settings.checkUpdates && Platform::Updater::ShouldCheckDaily(m_settings.lastUpdateCheck)) {
        StartUpdateCheck(false);
    }

    return true;
}

void MainWindow::Run() {
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
}

void MainWindow::OnHotkeyTriggered() {
    if (IsWindowVisible(m_hWnd) && GetForegroundWindow() == m_hWnd) {
        HideCalculator();
    } else {
        Platform::AutoInsert::Instance().RecordTargetWindow();
        ShowCalculator();
    }
}

void MainWindow::ShowCalculator() {
    HWND hForeground = GetForegroundWindow();
    DWORD fgThread = hForeground ? GetWindowThreadProcessId(hForeground, nullptr) : 0;
    DWORD curThread = GetCurrentThreadId();

    if (fgThread != 0 && fgThread != curThread) {
        AttachThreadInput(curThread, fgThread, TRUE);
    }

    if (IsIconic(m_hWnd)) {
        ShowWindow(m_hWnd, SW_RESTORE);
    } else {
        ShowWindow(m_hWnd, SW_SHOW);
    }

    SetForegroundWindow(m_hWnd);
    BringWindowToTop(m_hWnd);

    if (fgThread != 0 && fgThread != curThread) {
        AttachThreadInput(curThread, fgThread, FALSE);
    }

    if (m_settings.alwaysOnTop) {
        SetWindowPos(m_hWnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
    } else {
        SetWindowPos(m_hWnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
    }

    SetFocus(m_hEdit);
    int editLen = GetWindowTextLengthW(m_hEdit);
    SendMessageW(m_hEdit, EM_SETSEL, (WPARAM)editLen, (LPARAM)editLen);
}

void MainWindow::HideCalculator() {
    HideAutoComplete();
    ShowWindow(m_hWnd, SW_HIDE);
}

void MainWindow::ToggleVisibility() {
    if (IsWindowVisible(m_hWnd)) {
        HideCalculator();
    } else {
        Platform::AutoInsert::Instance().RecordTargetWindow();
        ShowCalculator();
    }
}

void MainWindow::ApplyLayoutForClient(int clientW, int clientH, int winW, int winH) {
    if (m_inApplyLayout) return;
    if (clientW <= 0 || clientH <= 0) return;
    m_inApplyLayout = true;

    int baseW = 370, baseH = 316;
    GetBaseSize(baseW, baseH);

    m_currentScale = (float)clientW / (float)baseW;
    if (m_currentScale < 0.5f) m_currentScale = 0.5f;
    if (m_currentScale > 4.0f) m_currentScale = 4.0f;

    RecreateFonts();

    if (m_hEdit && m_hFontEdit) {
        SendMessageW(m_hEdit, WM_SETFONT, (WPARAM)m_hFontEdit, TRUE);
    }
    if (m_hHistory && m_hFontHistory) {
        SendMessageW(m_hHistory, WM_SETFONT, (WPARAM)m_hFontHistory, TRUE);
    }

    m_keypad.SetView(m_settings.viewMode, m_currentScale);
    UpdateLayout(clientW, clientH);

    if (winW > 0 && winH > 0 && m_hWnd) {
        int rgnRadius = Scaled(6);
        if (rgnRadius < 3) rgnRadius = 3;
        HRGN hRgn = CreateRoundRectRgn(0, 0, winW, winH, rgnRadius, rgnRadius);
        SetWindowRgn(m_hWnd, hRgn, TRUE);
    }

    InvalidateRect(m_hWnd, nullptr, TRUE);
    m_inApplyLayout = false;
}

void MainWindow::UpdateLayout(int width, int height) {
    auto S = [this](int v) -> int {
        return Scaled(v);
    };

    if (m_miniBar) {
        m_rcBtnMenu = { S(8), S(8), S(8) + S(18), S(8) + S(18) };
        m_rcBtnClose = { width - S(8) - S(18), S(8), width - S(8), S(8) + S(18) };
        m_rcBtnPin = { m_rcBtnClose.left - S(3) - S(18), S(8), m_rcBtnClose.left - S(3), S(8) + S(18) };
        m_rcBtnHelp = { m_rcBtnPin.left - S(3) - S(18), S(8), m_rcBtnPin.left - S(3), S(8) + S(18) };
        m_rcMemBadge = { m_rcBtnHelp.left - S(3) - S(28), S(8), m_rcBtnHelp.left - S(3), S(8) + S(18) };
        m_rcBtnTheme = { m_rcMemBadge.left - S(3) - S(20), S(8), m_rcMemBadge.left - S(3), S(8) + S(18) };
        m_rcTitle = { S(32), S(5), m_rcBtnTheme.left - S(4), S(5) + S(24) };

        if (m_hHistory) ShowWindow(m_hHistory, SW_HIDE);
        m_rcExpFormat = { 0, 0, 0, 0 };
        m_rcTrigFormat = { 0, 0, 0, 0 };
        m_rcResFormat = { 0, 0, 0, 0 };
        m_rcProgStrip = { 0, 0, 0, 0 };
        m_rcFavMenuBtn = { 0, 0, 0, 0 };
        m_rcFavEditBtn = { 0, 0, 0, 0 };
        m_favChips.clear();

        m_rcEdit = { S(8), S(32), width - S(8), S(32) + S(22) };
        m_rcPreview = { S(8), S(57), width - S(8), S(57) + S(18) };

        if (m_hEdit) {
            MoveWindow(m_hEdit, m_rcEdit.left, m_rcEdit.top,
                       m_rcEdit.right - m_rcEdit.left, m_rcEdit.bottom - m_rcEdit.top, TRUE);
        }
        UpdateToolTips();
        return;
    }

    if (m_settings.viewMode == Storage::ViewMode::Simple) {
        // Simple view header
        m_rcBtnMenu = { S(7), S(7), S(7) + S(20), S(7) + S(20) };
        m_rcBtnClose = { width - S(7) - S(20), S(7), width - S(7), S(7) + S(20) };
        m_rcBtnPin = { m_rcBtnClose.left - S(3) - S(20), S(7), m_rcBtnClose.left - S(3), S(7) + S(20) };
        m_rcBtnHelp = { m_rcBtnPin.left - S(3) - S(20), S(7), m_rcBtnPin.left - S(3), S(7) + S(20) };
        m_rcMemBadge = { m_rcBtnHelp.left - S(3) - S(22), S(7), m_rcBtnHelp.left - S(3), S(7) + S(20) };
        m_rcBtnTheme = { m_rcMemBadge.left - S(3) - S(19), S(7), m_rcMemBadge.left - S(3), S(7) + S(20) };
        m_rcTitle = { S(32), S(5), m_rcBtnTheme.left - S(4), S(5) + S(22) };

        if (m_hHistory) ShowWindow(m_hHistory, SW_HIDE);

        // eExpression at Top=36, Left=10, Width=221, Height=20
        m_rcEdit = { S(10), S(36), S(10) + S(221), S(36) + S(20) };
        m_rcPreview = { S(10), S(58), S(10) + S(221), S(58) + S(16) };

        // Format buttons at Top=76 (shifted +18)
        m_rcExpFormat = { S(7), S(76), S(7) + S(44), S(76) + S(22) };
        m_rcTrigFormat = { 0, 0, 0, 0 };
        m_rcResFormat = { S(55), S(76), S(55) + S(44), S(76) + S(22) };
    } else {
        // Engineering views header
        m_rcBtnMenu = { S(8), S(8), S(8) + S(18), S(8) + S(18) };
        m_rcBtnClose = { width - S(8) - S(18), S(8), width - S(8), S(8) + S(18) };
        m_rcBtnPin = { m_rcBtnClose.left - S(3) - S(18), S(8), m_rcBtnClose.left - S(3), S(8) + S(18) };
        m_rcBtnHelp = { m_rcBtnPin.left - S(3) - S(18), S(8), m_rcBtnPin.left - S(3), S(8) + S(18) };
        m_rcMemBadge = { m_rcBtnHelp.left - S(3) - S(28), S(8), m_rcBtnHelp.left - S(3), S(8) + S(18) };
        m_rcBtnTheme = { m_rcMemBadge.left - S(3) - S(20), S(8), m_rcMemBadge.left - S(3), S(8) + S(18) };
        m_rcTitle = { S(32), S(5), m_rcBtnTheme.left - S(4), S(5) + S(24) };

        if (m_settings.viewMode == Storage::ViewMode::EngineeringWithHistory) {
            // eHistory at Top=32, Left=8, Width=311, Height=66
            m_rcHistory = { S(8), S(32), S(8) + S(311), S(32) + S(66) };
            if (m_hHistory) {
                ShowWindow(m_hHistory, SW_SHOW);
                MoveWindow(m_hHistory, m_rcHistory.left, m_rcHistory.top, 
                           m_rcHistory.right - m_rcHistory.left, m_rcHistory.bottom - m_rcHistory.top, TRUE);
            }

            // Format buttons stacked vertically to the right of history (Left=320, Width=38, Height=22)
            m_rcExpFormat = { S(320), S(30), S(320) + S(38), S(30) + S(22) };
            m_rcTrigFormat = { S(320), S(55), S(320) + S(38), S(55) + S(22) };
            m_rcResFormat = { S(320), S(80), S(320) + S(38), S(80) + S(22) };

            // eExpression at Top=106, Left=8, Width=350, Height=22
            m_rcEdit = { S(8), S(106), S(8) + S(350), S(106) + S(22) };
            m_rcPreview = { S(8), S(130), S(8) + S(350), S(130) + S(16) };
        } else {
            // Engineering without history
            if (m_hHistory) ShowWindow(m_hHistory, SW_HIDE);

            // Format buttons horizontal row (Top=30)
            m_rcExpFormat = { S(8), S(30), S(8) + S(38), S(30) + S(22) };
            m_rcTrigFormat = { S(150), S(30), S(150) + S(40), S(30) + S(22) };
            m_rcResFormat = { S(320), S(30), S(320) + S(38), S(30) + S(22) };

            // Edit control at Top=55, Left=8, Width=350, Height=22
            m_rcEdit = { S(8), S(55), S(8) + S(350), S(55) + S(22) };
            m_rcPreview = { S(8), S(79), S(8) + S(350), S(79) + S(16) };
            if (m_settings.viewMode == Storage::ViewMode::Programmer) {
                m_rcProgStrip = { S(8), S(97), S(8) + S(350), S(97) + S(20) };
            } else {
                m_rcProgStrip = { 0, 0, 0, 0 };
            }
        }
    }
    if (m_settings.viewMode == Storage::ViewMode::Simple || m_settings.viewMode == Storage::ViewMode::EngineeringWithHistory) {
        m_rcProgStrip = { 0, 0, 0, 0 };
    }

    if (m_hEdit) {
        MoveWindow(m_hEdit, m_rcEdit.left, m_rcEdit.top, 
                   m_rcEdit.right - m_rcEdit.left, m_rcEdit.bottom - m_rcEdit.top, TRUE);
    }

    UpdateFavBarLayout(width, height);
    UpdateToolTips();
}

void MainWindow::UpdateFavBarLayout(int width, int height) {
    m_favChips.clear();
    if (m_miniBar || width <= 0 || height <= 0) {
        m_rcFavMenuBtn = { 0, 0, 0, 0 };
        m_rcFavEditBtn = { 0, 0, 0, 0 };
        return;
    }

    auto S = [this](int v) -> int { return Scaled(v); };
    int padX = (m_settings.viewMode == Storage::ViewMode::Simple) ? S(7) : S(8);
    int rowH = S(21);
    int rowGap = S(4);
    int barTop = height - S(52);
    int starW = S(22);
    int gap = S(4);

    // Stacked Star (menu) + Pencil (edit/remove mode) buttons beside the 2 rows
    m_rcFavMenuBtn = { padX, barTop, padX + starW, barTop + rowH };
    m_rcFavEditBtn = { padX, barTop + rowH + rowGap, padX + starW, barTop + rowH * 2 + rowGap };

    auto favNames = m_settings.GetFavoriteList();
    size_t perRow = (m_settings.viewMode == Storage::ViewMode::Simple) ? 3 : 5;
    size_t maxChips = perRow * 2;
    size_t count = (favNames.size() < maxChips) ? favNames.size() : maxChips;
    if (count == 0) return;

    int areaLeft = m_rcFavMenuBtn.right + gap;
    int areaRight = width - padX;
    int availW = areaRight - areaLeft;
    if (availW <= 10) return;

    int totalGap = gap * static_cast<int>(perRow - 1);
    int chipW = (availW - totalGap) / static_cast<int>(perRow);
    int maxChipW = S(110);
    if (chipW > maxChipW) chipW = maxChipW;
    if (chipW < S(30)) chipW = S(30);

    for (size_t i = 0; i < count; ++i) {
        size_t row = i / perRow;
        size_t col = i % perRow;
        int y = barTop + static_cast<int>(row) * (rowH + rowGap);
        int x = areaLeft + static_cast<int>(col) * (chipW + gap);
        int right = (col + 1 == perRow && availW - totalGap <= maxChipW * static_cast<int>(perRow))
                        ? areaRight
                        : (x + chipW);
        if (right > areaRight) right = areaRight;
        FavChip fc;
        fc.name = favNames[i];
        fc.rect = { x, y, right, y + rowH };
        m_favChips.push_back(fc);
    }
}

void MainWindow::InsertFavoriteFunc(const std::wstring& name) {
    std::wstring call = name;
    bool hasParams = true;
    for (const auto& fn : m_udfEngine.GetAllFunctions()) {
        if (_wcsicmp(fn.name.c_str(), name.c_str()) == 0) {
            hasParams = !fn.params.empty();
            call = fn.name;
            break;
        }
    }
    InsertTextToEdit(hasParams ? (call + L"(") : call);
}

void MainWindow::ShowFavoritesMenu() {
    auto favNames = m_settings.GetFavoriteList();
    HMENU hFavSub = CreatePopupMenu();
    for (size_t i = 0; i < favNames.size() && i < 30; ++i) {
        std::wstring label = L"★ " + favNames[i];
        for (const auto& fn : m_udfEngine.GetAllFunctions()) {
            if (_wcsicmp(fn.name.c_str(), favNames[i].c_str()) == 0 && !fn.description.empty()) {
                label += L" — " + I18n::TranslateUdfDescription(fn.description);
                break;
            }
        }
        AppendMenuW(hFavSub, MF_STRING, 7001 + static_cast<UINT>(i), label.c_str());
    }
    if (!favNames.empty()) AppendMenuW(hFavSub, MF_SEPARATOR, 0, nullptr);
    {
        size_t maxBar = (m_settings.viewMode == Storage::ViewMode::Simple) ? 6 : 10;
        std::wstring info = I18n::TrS(L"На панели калькулятора: ", L"On calculator bar: ") +
                            std::to_wstring((favNames.size() < maxBar) ? favNames.size() : maxBar) +
                            L" / " + std::to_wstring(maxBar) +
                            (favNames.size() > maxBar ? (I18n::TrS(L" (всего ", L" (total ") + std::to_wstring(favNames.size()) + L")") : L"");
        AppendMenuW(hFavSub, MF_STRING | MF_GRAYED, 0, info.c_str());
    }
    AppendMenuW(hFavSub, MF_STRING, 7000, I18n::Tr(L"Управлять избранным / Библиотека...", L"Manage favorites / Library..."));

    POINT pt;
    GetCursorPos(&pt);
    SetForegroundWindow(m_hWnd);
    int cmd = TrackPopupMenu(hFavSub, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, m_hWnd, nullptr);
    DestroyMenu(hFavSub);

    if (cmd == 7000) ShowFuncsDialog();
    else if (cmd >= 7001 && cmd <= 7030) {
        size_t idx = static_cast<size_t>(cmd - 7001);
        if (idx < favNames.size()) InsertFavoriteFunc(favNames[idx]);
    }
}

void MainWindow::CycleTheme() {
    Storage::ThemeType next = Storage::ThemeType::ClassicAuthentic;
    if (m_skinLoader.IsActive()) {
        next = Storage::ThemeType::DarkEngineering;
    } else if (m_settings.theme == Storage::ThemeType::ClassicAuthentic) {
        next = Storage::ThemeType::DarkEngineering;
    } else if (m_settings.theme == Storage::ThemeType::DarkEngineering) {
        next = Storage::ThemeType::SlateBlue;
    } else {
        next = Storage::ThemeType::ClassicAuthentic;
    }
    SwitchTheme(next);
}

void MainWindow::UpdateToolTips() {
    if (m_hToolTip) {
        DestroyWindow(m_hToolTip);
        m_hToolTip = nullptr;
    }

    m_hToolTip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASS, nullptr,
                                 WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
                                 CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
                                 m_hWnd, nullptr, m_hInstance, nullptr);
    if (!m_hToolTip) return;

    SetWindowPos(m_hToolTip, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    SendMessageW(m_hToolTip, TTM_SETDELAYTIME, TTDT_INITIAL, (LPARAM)500); // 500 ms hover
    SendMessageW(m_hToolTip, TTM_SETDELAYTIME, TTDT_AUTOPOP, (LPARAM)12000); // 12 seconds visible
    SendMessageW(m_hToolTip, TTM_SETDELAYTIME, TTDT_RESHOW, (LPARAM)200);
    SendMessageW(m_hToolTip, TTM_SETMAXTIPWIDTH, 0, 320); // Multi-line word wrap

    auto addTool = [&](UINT_PTR id, const RECT& rc) {
        if (rc.right <= rc.left || rc.bottom <= rc.top) return;
        TOOLINFOW ti = { 0 };
        ti.cbSize = TTTOOLINFOW_V2_SIZE;
        ti.uFlags = TTF_SUBCLASS;
        ti.hwnd = m_hWnd;
        ti.uId = id;
        ti.rect = rc;
        ti.lpszText = LPSTR_TEXTCALLBACKW;
        SendMessageW(m_hToolTip, TTM_ADDTOOLW, 0, (LPARAM)&ti);
    };

    // Header buttons
    addTool(10001, m_rcBtnMenu);
    addTool(10010, m_rcBtnTheme);
    addTool(10008, m_rcMemBadge);
    addTool(10002, m_rcBtnHelp);
    addTool(10003, m_rcBtnPin);
    addTool(10004, m_rcBtnClose);

    // Favorites bar buttons
    if (!m_miniBar) {
        addTool(10100, m_rcFavMenuBtn);
        addTool(10120, m_rcFavEditBtn);
        for (size_t i = 0; i < m_favChips.size() && i < 12; ++i) {
            addTool(10101 + i, m_favChips[i].rect);
        }
    }

    // Format buttons
    if (!m_miniBar) {
        if (m_settings.viewMode != Storage::ViewMode::Simple) {
            addTool(10005, m_rcExpFormat);
            addTool(10006, m_rcTrigFormat);
            addTool(10007, m_rcResFormat);
        } else {
            addTool(10005, m_rcExpFormat);
            addTool(10007, m_rcResFormat);
        }

        // Keypad buttons
        for (const auto& btn : m_keypad.GetButtons()) {
            addTool(btn.id, btn.rect);
        }
    }

    // Input, preview, and history areas
    addTool(10009, m_rcPreview);
    if (m_hEdit) {
        TOOLINFOW ti = {};
        ti.cbSize = TTTOOLINFOW_V2_SIZE;
        ti.uFlags = TTF_SUBCLASS | TTF_IDISHWND;
        ti.hwnd = m_hWnd;
        ti.uId = reinterpret_cast<UINT_PTR>(m_hEdit);
        ti.lpszText = LPSTR_TEXTCALLBACKW;
        SendMessageW(m_hToolTip, TTM_ADDTOOLW, 0, (LPARAM)&ti);
    }
    if (m_hHistory) {
        TOOLINFOW ti = {};
        ti.cbSize = TTTOOLINFOW_V2_SIZE;
        ti.uFlags = TTF_SUBCLASS | TTF_IDISHWND;
        ti.hwnd = m_hWnd;
        ti.uId = reinterpret_cast<UINT_PTR>(m_hHistory);
        ti.lpszText = LPSTR_TEXTCALLBACKW;
        SendMessageW(m_hToolTip, TTM_ADDTOOLW, 0, (LPARAM)&ti);
    }
}

std::wstring MainWindow::GetTooltipForId(UINT_PTR id) const {
    // Header buttons
    if (id == 10001) return I18n::Tr(L"Главное меню калькулятора — выбор обложек, вида интерфейса, масштаба, языка и настроек", L"Main menu — themes, skins, views, scale, language, and settings");
    if (id == 10010) {
        const wchar_t* cur = m_skinLoader.IsActive()
            ? m_settings.skinFile.c_str()
            : (m_settings.theme == Storage::ThemeType::DarkEngineering
                ? I18n::Tr(L"Тёмная инженерная", L"Dark Engineering")
                : (m_settings.theme == Storage::ThemeType::SlateBlue
                    ? I18n::Tr(L"Грифельно-синяя", L"Slate Blue")
                    : I18n::Tr(L"Классическая", L"Classic")));
        return I18n::TrS(L"Тема: ", L"Theme: ") + cur + I18n::TrS(L" — нажмите для переключения (Классическая → Тёмная → Грифельная)", L" — click to switch (Classic → Dark → Slate)");
    }
    if (id == 10100) {
        size_t total = m_settings.GetFavoriteList().size();
        size_t maxBar = (m_settings.viewMode == Storage::ViewMode::Simple) ? 6 : 10;
        return I18n::TrS(L"Избранные формулы (.udf): закреплено ", L"Favorite formulas (.udf): ") +
               std::to_wstring(total) + I18n::TrS(L" шт. (на панели калькулятора отображается до ", L" pinned (up to ") +
               std::to_wstring(maxBar) + I18n::TrS(L", остальные — в этом меню)", L" shown on bar; rest in this menu)");
    }
    if (id == 10120) {
        return m_favEditMode
            ? I18n::Tr(L"Режим удаления включён: нажмите на любую кнопку формулы, чтобы убрать её с панели. Нажмите снова, чтобы выйти.",
                       L"Remove mode ON: click any formula chip to unpin it from the bar. Click again to finish.")
            : I18n::Tr(L"Редактировать панель избранного — быстро убрать ненужные формулы с панели в 1 клик",
                       L"Edit favorites bar — quickly remove formulas from the bar in 1 click");
    }
    if (id >= 10101 && id < 10101 + m_favChips.size()) {
        const std::wstring& fname = m_favChips[id - 10101].name;
        if (m_favEditMode) {
            return I18n::TrS(L"✕ Нажмите, чтобы убрать «", L"✕ Click to remove \"") + fname +
                   I18n::TrS(L"» из избранного и с панели", L"\" from favorites bar");
        }
        for (const auto& fn : m_udfEngine.GetAllFunctions()) {
            if (_wcsicmp(fn.name.c_str(), fname.c_str()) == 0 && !fn.description.empty()) {
                return L"★ " + fn.name + L" — " + I18n::TranslateUdfDescription(fn.description) +
                       I18n::TrS(L" (ПКМ — убрать)", L" (right-click to remove)");
            }
        }
        return L"★ " + fname + I18n::TrS(L" — вставить формулу (ПКМ — убрать)", L" — insert formula (right-click to remove)");
    }
    if (id == 10008) {
        int c = m_settings.activeMemoryCell;
        std::wstring cellLabel = (c == 0) ? L"M" : (L"M" + std::to_wstring(c));
        if (!m_engine.IsMemoryEmpty(c)) {
            return I18n::TrS(L"Память ", L"Memory ") + cellLabel + L" = " + FormatCurrentValue(m_engine.GetMemory(c)) + I18n::TrS(L" (клик — выбрать ячейку M0–M9)", L" (click to select cell M0–M9)");
        }
        return I18n::TrS(L"Ячейка памяти ", L"Memory cell ") + cellLabel + I18n::TrS(L" пуста (клик — выбрать ячейку M0–M9)", L" is empty (click to select cell M0–M9)");
    }
    if (id == 10002) return I18n::Tr(L"Справка — каталог доступных математических функций, констант и пользовательских формул .udf", L"Help — browse math functions, constants, and custom .udf formulas");
    if (id == 10009) return I18n::Tr(L"Предпросмотр результата в реальном времени (до нажатия Enter)", L"Live result preview (before pressing Enter)");
    if (reinterpret_cast<HWND>(id) == m_hEdit) return I18n::Tr(L"Поле ввода выражения: Enter — посчитать, Esc — очистить, ↑/↓ — история, Ctrl+Space — подсказки функций, правый клик — меню Excel/Docs/НДС", L"Expression input: Enter — calculate, Esc — clear, ↑/↓ — history, Ctrl+Space — autocomplete, right-click — Excel/Docs/VAT menu");
    if (reinterpret_cast<HWND>(id) == m_hHistory) return I18n::Tr(L"Журнал последних расчётов: двойной клик по строке — вставить в поле ввода, правый клик — копировать/сохранить/очистить", L"Calculation history: double-click a line to insert, right-click to copy/export/clear");
    if (id == 10003) return m_settings.alwaysOnTop ? I18n::Tr(L"Окно закреплено поверх всех окон (нажмите для открепления)", L"Always on Top enabled (click to disable)") : I18n::Tr(L"Закрепить окно поверх всех остальных окон", L"Pin window above other windows");
    if (id == 10004) return I18n::Tr(L"Скрыть калькулятор в трей (быстрый вызов по клавише Insert или NumLock)", L"Hide to system tray (press Insert/NumLock to restore)");

    // Format indicators
    if (id == 10005) {
        static const wchar_t* baseNamesRu[] = { L"DEC (десятичная)", L"HEX (16-ричная)", L"BIN (двоичная)", L"OCT (8-ричная)" };
        static const wchar_t* baseNamesEn[] = { L"DEC (decimal)", L"HEX (hexadecimal)", L"BIN (binary)", L"OCT (octal)" };
        int bi = (m_settings.inputBase >= 0 && m_settings.inputBase <= 3) ? m_settings.inputBase : 0;
        return I18n::TrS(L"Формат ввода чисел: ", L"Input number base: ") + (I18n::IsEn() ? baseNamesEn[bi] : baseNamesRu[bi]) + I18n::TrS(L" — нажмите для переключения", L" — click to switch");
    }
    if (id == 10006) {
        if (m_settings.trigMode == 0) return I18n::Tr(L"Режим углов: DEG (градусы, 360° в круге) — нажмите для переключения", L"Angle mode: DEG (degrees, 360°/circle) — click to switch");
        if (m_settings.trigMode == 1) return I18n::Tr(L"Режим углов: RAD (радианы, 2π в круге) — нажмите для переключения", L"Angle mode: RAD (radians, 2π/circle) — click to switch");
        return I18n::Tr(L"Режим углов: GRAD (грады, 400 в круге) — нажмите для переключения", L"Angle mode: GRAD (gradians, 400/circle) — click to switch");
    }
    if (id == 10007) return I18n::Tr(L"Формат ответа: DEC (число), HEX (16-ричный), BIN (двоичный), SCI (научный), TIME (время), ROM (римский)", L"Result format: DEC, HEX, BIN, OCT, SCI, TIME, ROM");

    // Keypad buttons
    for (const auto& btn : m_keypad.GetButtons()) {
        if (btn.id == id) {
            if (btn.caption == L"&cos") {
                if (m_inv && m_hyp) return I18n::Tr(L"arccosh(x) — гиперболический арккосинус", L"arccosh(x) — inverse hyperbolic cosine");
                if (m_inv) return I18n::Tr(L"arccos(x) — арккосинус: находит угол по значению его косинуса", L"arccos(x) — inverse cosine");
                if (m_hyp) return I18n::Tr(L"cosh(x) — гиперболический косинус", L"cosh(x) — hyperbolic cosine");
                return I18n::Tr(L"cos(x) — косинус угла", L"cos(x) — cosine of angle");
            }
            if (btn.caption == L"&sin") {
                if (m_inv && m_hyp) return I18n::Tr(L"arcsinh(x) — гиперболический арксинус", L"arcsinh(x) — inverse hyperbolic sine");
                if (m_inv) return I18n::Tr(L"arcsin(x) — арксинус: находит угол по значению его синуса", L"arcsin(x) — inverse sine");
                if (m_hyp) return I18n::Tr(L"sinh(x) — гиперболический синус", L"sinh(x) — hyperbolic sine");
                return I18n::Tr(L"sin(x) — синус угла", L"sin(x) — sine of angle");
            }
            if (btn.caption == L"&tan") {
                if (m_inv && m_hyp) return I18n::Tr(L"arctanh(x) — гиперболический арктангенс", L"arctanh(x) — inverse hyperbolic tangent");
                if (m_inv) return I18n::Tr(L"arctan(x) — арктангенс: находит угол по значению его тангенса", L"arctan(x) — inverse tangent");
                if (m_hyp) return I18n::Tr(L"tanh(x) — гиперболический тангенс", L"tanh(x) — hyperbolic tangent");
                return I18n::Tr(L"tan(x) — тангенс угла", L"tan(x) — tangent of angle");
            }
            if (btn.caption == L"s&ec") {
                if (m_inv) return I18n::Tr(L"arcsec(x) — арксеканс (обратный секанс)", L"arcsec(x) — inverse secant");
                return I18n::Tr(L"sec(x) — секанс угла (величина 1 / cos(x))", L"sec(x) — secant (1 / cos(x))");
            }
            if (btn.caption == L"c&osec") {
                if (m_inv) return I18n::Tr(L"arccosec(x) — арккосеканс (обратный косеканс)", L"arccosec(x) — inverse cosecant");
                return I18n::Tr(L"cosec(x) — косеканс угла (величина 1 / sin(x))", L"cosec(x) — cosecant (1 / sin(x))");
            }
            if (btn.caption == L"s&qrt") {
                if (m_inv) return I18n::Tr(L"sqr(x) — возведение в квадрат: x² (умножение числа само на себя)", L"sqr(x) — square (x²)");
                return I18n::Tr(L"sqrt(x) — квадратный корень из числа: √x", L"sqrt(x) — square root (√x)");
            }
            if (btn.caption == L"e&xp") {
                if (m_inv) return I18n::Tr(L"ln(x) — натуральный логарифм (по основанию e)", L"ln(x) — natural logarithm (base e)");
                return I18n::Tr(L"exp(x) — экспонента: математическая константа e в степени x (eˣ)", L"exp(x) — exponential function (eˣ)");
            }
            if (btn.caption == L"&10^X") {
                if (m_inv) return I18n::Tr(L"log10(x) — десятичный логарифм (по основанию 10)", L"log10(x) — base-10 logarithm");
                return I18n::Tr(L"10^x — число 10, возведенное в степень x", L"10^x — ten to the power of x");
            }
            if (btn.caption == L"&pi") {
                if (m_inv) return I18n::Tr(L"e ≈ 2.71828 — основание натурального логарифма (число Эйлера)", L"e ≈ 2.71828 — Euler's number");
                return I18n::Tr(L"π ≈ 3.14159 — число Пи (отношение длины окружности к ее диаметру)", L"π ≈ 3.14159 — Pi constant");
            }
            if (btn.caption == L"&degtorad") {
                if (m_inv) return I18n::Tr(L"radtodeg(x) — перевести угол из радиан в градусы", L"radtodeg(x) — convert radians to degrees");
                return I18n::Tr(L"degtorad(x) — перевести угол из градусов в радианы", L"degtorad(x) — convert degrees to radians");
            }
            if (btn.caption == L"gr&adtorad") {
                if (m_inv) return I18n::Tr(L"radtograd(x) — перевести угол из радиан в грады", L"radtograd(x) — convert radians to gradians");
                return I18n::Tr(L"gradtorad(x) — перевести угол из градов в радианы", L"gradtorad(x) — convert gradians to radians");
            }
            if (btn.caption == L"dmstode&g") {
                if (m_inv) return I18n::Tr(L"degtodms(x) — перевести десятичные градусы в градусы, минуты и секунды", L"degtodms(x) — convert decimal degrees to DMS");
                return I18n::Tr(L"dmstodeg(x) — перевести градусы.минутыСекунды в десятичные градусы", L"dmstodeg(x) — convert DMS to decimal degrees");
            }

            if (btn.actionText == L"CMD_INV") {
                return m_inv ? I18n::Tr(L"Inv* включен — нажмите, чтобы вернуться к прямым функциям", L"Inv* active — click for normal functions")
                             : I18n::Tr(L"Inv — переключить кнопки на обратные функции (arccos, arcsin, ln, sqr...)", L"Inv — toggle inverse functions (arccos, arcsin, ln, sqr...)");
            }
            if (btn.actionText == L"CMD_HYP") {
                return m_hyp ? I18n::Tr(L"Hyp* включен — нажмите, чтобы вернуться к обычным функциям", L"Hyp* active — click for standard trig functions")
                             : I18n::Tr(L"Hyp — переключить тригонометрические кнопки на гиперболические (cosh, sinh, tanh)", L"Hyp — toggle hyperbolic functions (cosh, sinh, tanh)");
            }
            if (btn.actionText == L"CMD_MC") return I18n::Tr(L"MC (Memory Clear) — очистить память калькулятора (сбросить в 0)", L"MC — clear memory cell");
            if (btn.actionText == L"CMD_MR") return I18n::Tr(L"MR (Memory Recall) — вставить сохраненное число из памяти в формулу", L"MR — recall stored value from memory");
            if (btn.actionText == L"CMD_MS") return I18n::Tr(L"MS (Memory Store) — записать текущий результат в память калькулятора", L"MS — store current value in memory");
            if (btn.actionText == L"CMD_MPLUS") return I18n::Tr(L"M+ (Memory Add) — прибавить текущее число к сохраненному в памяти", L"M+ — add current value to memory");
            if (btn.actionText == L"CMD_MMINUS") return I18n::Tr(L"M- (Memory Subtract) — вычесть текущее число из сохраненного в памяти", L"M- — subtract current value from memory");

            if (btn.actionText == L"CMD_PASTE") return I18n::Tr(L"Вставить (Paste) — вставить скопированный текст или формулу из буфера обмена", L"Paste from clipboard");
            if (btn.actionText == L"CMD_COPY") return I18n::Tr(L"Копировать (Copy) — скопировать текущий текст поля ввода в буфер обмена", L"Copy current expression/result to clipboard");
            if (btn.actionText == L"CMD_ACLIP") {
                return m_settings.autoCopyClipboard
                    ? I18n::Tr(L"Автобуфер включен — каждый результат сразу копируется в буфер обмена", L"Auto-copy enabled — results are copied automatically")
                    : I18n::Tr(L"Автобуфер (Clip) — включить автоматическое копирование каждого результата в буфер обмена", L"Clip — toggle automatic copy of results to clipboard");
            }
            if (btn.actionText == L"CMD_AINSERT") {
                return m_settings.autoInsert
                    ? I18n::Tr(L"Автовставка включена — результат сразу впечатывается в ваш документ", L"Auto-insert enabled — results type directly into active app")
                    : I18n::Tr(L"Автовставка (Ins) — включить автоматическую вставку результата в активное окно/документ", L"Ins — toggle auto-inserting results into the active app");
            }
            if (btn.actionText == L"CMD_AEXEC") {
                return m_settings.autoExecute
                    ? I18n::Tr(L"Автовычисление включено — при нажатии функции результат сразу считается", L"Auto-execute enabled — functions evaluate immediately")
                    : I18n::Tr(L"Автовычисление (Auto) — включить немедленный расчет функций без нажатия Enter", L"Auto — toggle instant function evaluation on click");
            }
            if (btn.actionText == L"CMD_EXPFORMAT") return I18n::Tr(L"Формат ввода чисел: DEC — десятичные (обычные числа), HEX, BIN, OCT", L"Input base: DEC, HEX, BIN, OCT");
            if (btn.actionText == L"CMD_RESFORMAT") return I18n::Tr(L"Формат ответа: DEC (число), HEX (16-ричный), BIN (двоичный), SCI (научный), TIME (время), ROM (римский)", L"Result format: DEC, HEX, BIN, OCT, SCI, TIME, ROM");

            if (btn.actionText == L"CMD_BACKSPACE") return I18n::Tr(L"BS (Backspace) — стереть последний введенный символ", L"Backspace — delete last character");
            if (btn.actionText == L"CMD_CLEAR") return I18n::Tr(L"C (Clear / Esc) — полностью очистить строку ввода", L"Clear (Esc) — clear input field");
            if (btn.actionText == L"CMD_ENTER") return I18n::Tr(L"= (Enter) — вычислить математическое выражение и записать в историю", L"= (Enter) — evaluate expression and save to history");

            if (btn.actionText == L"/") return I18n::Tr(L"Деление ( / )", L"Divide ( / )");
            if (btn.actionText == L"*") return I18n::Tr(L"Умножение ( * )", L"Multiply ( * )");
            if (btn.actionText == L"-") return I18n::Tr(L"Вычитание ( - )", L"Subtract ( - )");
            if (btn.actionText == L"+") return I18n::Tr(L"Сложение ( + )", L"Add ( + )");
            if (btn.actionText == L"^") return I18n::Tr(L"Возведение в степень: x^y", L"Power: x^y");
            if (btn.actionText == L"\'") return I18n::Tr(L"Минуты и секунды для углов и времени: градусы'минуты'секунды", L"Minutes / seconds for DMS angles and time");
            if (btn.actionText == L"D") return I18n::Tr(L"Символ градусов для угловых вычислений: 45D", L"Degrees symbol for angle input: 45D");
            if (btn.actionText == L"(") return I18n::Tr(L"Открывающая круглая скобка", L"Left parenthesis");
            if (btn.actionText == L")") return I18n::Tr(L"Закрывающая круглая скобка", L"Right parenthesis");
            if (btn.actionText == L".") return I18n::Tr(L"Десятичная точка (разделитель целой и дробной части)", L"Decimal point");
            if (btn.actionText == L"%") return I18n::Tr(L"Процент (%) — вычисление процентов от числа", L"Percent (%)");
            if (btn.actionText == L"1/") return I18n::Tr(L"1/x — обратная величина (деление единицы на число)", L"1/x — reciprocal");

            if (btn.type == ButtonType::Numeric) {
                return I18n::TrS(L"Цифра ", L"Digit ") + btn.caption;
            }

            if (!btn.tooltip.empty()) return btn.tooltip;
            return btn.caption;
        }
    }
    return L"";
}

std::wstring MainWindow::GetEditText() const {
    int len = GetWindowTextLengthW(m_hEdit);
    if (len <= 0) return L"";
    std::wstring text(len + 1, 0);
    GetWindowTextW(m_hEdit, &text[0], len + 1);
    text.pop_back();
    return text;
}

void MainWindow::SetEditText(const std::wstring& text) {
    SetWindowTextW(m_hEdit, text.c_str());
    SendMessageW(m_hEdit, EM_SETSEL, (WPARAM)text.length(), (LPARAM)text.length());
    EvaluateExpression(false);
}

void MainWindow::InsertTextToEdit(const std::wstring& text) {
    SendMessageW(m_hEdit, EM_REPLACESEL, TRUE, (LPARAM)text.c_str());
    SetFocus(m_hEdit);
    EvaluateExpression(false);
}

std::wstring MainWindow::FormatCurrentValue(const Core::Value& val) const {
    if (val.IsError()) return val.errorMsg;

    std::wstring formatted;
    switch (m_settings.resultFormat) {
        case 1: return val.FormatHex();
        case 2: return val.FormatBin();
        case 3: return val.FormatOct();
        case 4:
            formatted = val.FormatSci();
            break;
        case 5: return val.FormatTime();
        case 6: return val.FormatRoman();
        case 0:
        default:
            formatted = val.FormatDec(m_settings.decimalPrecision, m_settings.groupDigits);
            break;
    }
    if (m_settings.decimalComma) {
        for (wchar_t& ch : formatted) {
            if (ch == L'.') ch = L',';
        }
    }
    return formatted;
}

void MainWindow::EvaluateExpression(bool executeEnter) {
    std::wstring expr = GetEditText();
    if (expr.empty()) {
        m_currentResultStr = L"0";
        m_lastValue = Core::Value(0.0);
        if (m_hWnd) {
            InvalidateRect(m_hWnd, &m_rcPreview, FALSE);
            if (m_rcProgStrip.bottom > m_rcProgStrip.top) InvalidateRect(m_hWnd, &m_rcProgStrip, FALSE);
        }
        return;
    }

    try {
        Core::Parser parser(expr, m_engine, &m_udfEngine, m_settings.inputBase, m_settings.sequentialEval);
        m_lastValue = parser.Evaluate();
        m_currentResultStr = FormatCurrentValue(m_lastValue);
        if (m_hWnd) {
            InvalidateRect(m_hWnd, &m_rcPreview, FALSE);
            if (m_rcProgStrip.bottom > m_rcProgStrip.top) InvalidateRect(m_hWnd, &m_rcProgStrip, FALSE);
        }

        if (executeEnter) {
            if (m_lastValue.IsError()) {
                MessageBeep(MB_ICONWARNING);
                return;
            }

            // Save to history list
            m_history.Add(expr, m_currentResultStr);
            m_history.Save(Storage::History::GetDefaultHistoryPath());

            // Append to on-screen history control (eHistory)
            if (m_hHistory) {
                std::wstring line = expr + L" = " + m_currentResultStr + L"\r\n";
                int len = GetWindowTextLengthW(m_hHistory);
                SendMessageW(m_hHistory, EM_SETSEL, (WPARAM)len, (LPARAM)len);
                SendMessageW(m_hHistory, EM_REPLACESEL, FALSE, (LPARAM)line.c_str());
                SendMessageW(m_hHistory, EM_SCROLLCARET, 0, 0);
            }

            // Auto copy to clipboard
            if (m_settings.autoCopyClipboard) {
                Platform::AutoInsert::CopyToClipboard(m_hWnd, m_currentResultStr);
            }

            // Auto insert into active target window
            if (m_settings.autoInsert) {
                std::wstring outStr = m_currentResultStr;
                if (!m_settings.insertSuffix.empty()) outStr += L" " + m_settings.insertSuffix;
                Platform::AutoInsert::Instance().PasteTextToTarget(outStr, m_hWnd);
                HideCalculator();
            }

            // Replace edit text with clean result and place caret at the end
            SetWindowTextW(m_hEdit, m_currentResultStr.c_str());
            LPARAM len = static_cast<LPARAM>(m_currentResultStr.length());
            SendMessageW(m_hEdit, EM_SETSEL, (WPARAM)len, len);
        }
    } catch (...) {
        m_currentResultStr = I18n::Tr(L"Ошибка", L"Error");
        if (executeEnter) {
            MessageBeep(MB_ICONWARNING);
        }
    }
}

void MainWindow::CycleExpFormat() {
    m_settings.inputBase = (m_settings.inputBase + 1) % 4;
    m_settings.Save(Storage::Settings::GetDefaultIniPath());
    EvaluateExpression(false);
    InvalidateRect(m_hWnd, nullptr, FALSE);
}

void MainWindow::CycleTrigFormat() {
    m_settings.trigMode = (m_settings.trigMode + 1) % 3;
    m_engine.trigMode = static_cast<Core::TrigMode>(m_settings.trigMode);
    m_settings.Save(Storage::Settings::GetDefaultIniPath());
    InvalidateRect(m_hWnd, nullptr, FALSE);
}

void MainWindow::CycleResFormat() {
    m_settings.resultFormat = (m_settings.resultFormat + 1) % 7;
    m_settings.Save(Storage::Settings::GetDefaultIniPath());
    EvaluateExpression(false);
    InvalidateRect(m_hWnd, nullptr, FALSE);
}

void MainWindow::ClearHistoryDisplay() {
    if (m_hHistory) {
        SetWindowTextW(m_hHistory, L"");
    }
}

void MainWindow::ClearHistory() {
    if (m_history.Size() == 0) return;
    if (MessageBoxW(m_hWnd,
                    I18n::Tr(L"Вы действительно хотите полностью очистить всю историю вычислений?\nЭто действие нельзя будет отменить.",
                             L"Clear the entire calculation history?\nThis action cannot be undone."),
                    I18n::Tr(L"Очистка истории", L"Clear History"),
                    MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES) {
        m_history.Clear();
        m_history.Save(Storage::History::GetDefaultHistoryPath());
        ClearHistoryDisplay();
    }
}

void MainWindow::ExportHistoryToFile() {
    if (m_history.Size() == 0) {
        MessageBoxW(m_hWnd, I18n::Tr(L"История вычислений пуста — нечего сохранять.", L"History is empty — nothing to export."),
                    I18n::Tr(L"Экспорт истории", L"Export History"), MB_OK | MB_ICONINFORMATION);
        return;
    }

    wchar_t szFile[MAX_PATH] = {};
    wcscpy_s(szFile, I18n::Tr(L"История_вычислений.txt", L"calculation_history.txt"));
    OPENFILENAMEW ofn = { sizeof(OPENFILENAMEW) };
    ofn.hwndOwner = m_hWnd;
    ofn.lpstrFilter = I18n::IsEn()
        ? L"Text files (*.txt)\0*.txt\0All files (*.*)\0*.*\0"
        : L"Текстовые файлы (*.txt)\0*.txt\0Все файлы (*.*)\0*.*\0";
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    ofn.lpstrDefExt = L"txt";
    ofn.lpstrTitle = I18n::Tr(L"Сохранить историю вычислений в текстовый файл", L"Save calculation history to text file");

    if (GetSaveFileNameW(&ofn)) {
        if (m_history.ExportToFile(szFile)) {
            MessageBoxW(m_hWnd, (I18n::TrS(L"История вычислений успешно сохранена в файл:\n\n", L"History saved to:\n\n") + std::wstring(szFile)).c_str(),
                        I18n::Tr(L"Экспорт истории", L"Export History"), MB_OK | MB_ICONINFORMATION);
        } else {
            MessageBoxW(m_hWnd, I18n::Tr(L"Не удалось записать файл. Проверьте права доступа к выбранной папке.", L"Failed to save file. Check folder permissions."),
                        I18n::Tr(L"Ошибка экспорта", L"Export Error"), MB_OK | MB_ICONERROR);
        }
    }
}

void MainWindow::ExportHistoryToCsv() {
    if (m_history.Size() == 0) {
        MessageBoxW(m_hWnd, I18n::Tr(L"История вычислений пуста — нечего сохранять.", L"History is empty — nothing to export."),
                    I18n::Tr(L"Экспорт в CSV", L"Export to CSV"), MB_OK | MB_ICONINFORMATION);
        return;
    }

    wchar_t szFile[MAX_PATH] = {};
    wcscpy_s(szFile, I18n::Tr(L"История_вычислений.csv", L"calculation_history.csv"));
    OPENFILENAMEW ofn = { sizeof(OPENFILENAMEW) };
    ofn.hwndOwner = m_hWnd;
    ofn.lpstrFilter = I18n::IsEn()
        ? L"CSV for Excel (*.csv)\0*.csv\0All files (*.*)\0*.*\0"
        : L"CSV для Excel (*.csv)\0*.csv\0Все файлы (*.*)\0*.*\0";
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    ofn.lpstrDefExt = L"csv";
    ofn.lpstrTitle = I18n::Tr(L"Сохранить историю вычислений в CSV (для Excel)", L"Save calculation history as CSV (for Excel)");

    if (GetSaveFileNameW(&ofn)) {
        if (m_history.ExportToCsv(szFile)) {
            MessageBoxW(m_hWnd, (I18n::TrS(L"История успешно сохранена в CSV:\n\n", L"History saved to CSV:\n\n") + std::wstring(szFile)).c_str(),
                        I18n::Tr(L"Экспорт в CSV", L"Export to CSV"), MB_OK | MB_ICONINFORMATION);
        } else {
            MessageBoxW(m_hWnd, I18n::Tr(L"Не удалось сохранить файл CSV.", L"Failed to save CSV file."),
                        I18n::Tr(L"Ошибка экспорта", L"Export Error"), MB_OK | MB_ICONERROR);
        }
    }
}

void MainWindow::ApplyOpacity() {
    if (!m_hWnd) return;
    int pct = m_settings.opacityPercent;
    if (pct < 30) pct = 30;
    if (pct > 100) pct = 100;
    LONG_PTR ex = GetWindowLongPtrW(m_hWnd, GWL_EXSTYLE);
    if (pct < 100) {
        SetWindowLongPtrW(m_hWnd, GWL_EXSTYLE, ex | WS_EX_LAYERED);
        BYTE alpha = static_cast<BYTE>((pct * 255) / 100);
        SetLayeredWindowAttributes(m_hWnd, 0, alpha, LWA_ALPHA);
    } else if (ex & WS_EX_LAYERED) {
        SetLayeredWindowAttributes(m_hWnd, 0, 255, LWA_ALPHA);
        SetWindowLongPtrW(m_hWnd, GWL_EXSTYLE, ex & ~WS_EX_LAYERED);
    }
}

HMENU MainWindow::BuildOfficeSubmenu() const {
    HMENU hSub = CreatePopupMenu();
    wchar_t rateBuf[32];
    swprintf_s(rateBuf, L"%g", m_settings.vatRate);
    std::wstring addVat = I18n::TrS(L"+НДС (", L"+VAT (") + std::wstring(rateBuf) + L"%)";
    std::wstring subVat = I18n::TrS(L"−НДС (выделить ", L"−VAT (extract ") + std::wstring(rateBuf) + L"%)";
    AppendMenuW(hSub, MF_STRING, 5001, addVat.c_str());
    AppendMenuW(hSub, MF_STRING, 5002, subVat.c_str());
    AppendMenuW(hSub, MF_STRING, 5003, I18n::Tr(L"Копировать таблицу НДС (без НДС → в буфер)", L"Copy VAT table (excl. VAT → clipboard)"));
    AppendMenuW(hSub, MF_STRING, 5004, I18n::Tr(L"Копировать таблицу НДС (с НДС → в буфер)", L"Copy VAT table (incl. VAT → clipboard)"));
    AppendMenuW(hSub, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hSub, MF_STRING, 5010, I18n::Tr(L"Копировать для Excel (без пробелов)", L"Copy for Excel (no spaces)"));
    AppendMenuW(hSub, MF_STRING, 5011, I18n::Tr(L"Копировать как формулу (=(...))", L"Copy as formula (=(...))"));
    AppendMenuW(hSub, MF_STRING, 5012, I18n::Tr(L"Копировать денежный формат (+ суффикс)", L"Copy money format (+ suffix)"));
    AppendMenuW(hSub, MF_STRING, 5013, I18n::Tr(L"Копировать число прописью", L"Copy amount in words"));
    AppendMenuW(hSub, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hSub, MF_STRING, 5020, I18n::Tr(L"Рассчитать столбец чисел из буфера (Excel)...", L"Analyze column from clipboard (Excel)..."));
    return hSub;
}

void MainWindow::HandleOfficeCommand(int cmd) {
    if (cmd == 5001) {
        double v = m_lastValue.AsDouble();
        double res = v * (1.0 + m_settings.vatRate / 100.0);
        SetEditText(Core::Value(res).FormatDec(2, false));
    } else if (cmd == 5002) {
        double v = m_lastValue.AsDouble();
        double res = v / (1.0 + m_settings.vatRate / 100.0);
        SetEditText(Core::Value(res).FormatDec(2, false));
    } else if (cmd == 5003 || cmd == 5004) {
        std::wstring tsv = Core::OfficeTools::BuildVatTableTsv(
            m_lastValue.AsDouble(), m_settings.vatRate, cmd == 5004, m_settings.decimalComma);
        Platform::AutoInsert::CopyToClipboard(m_hWnd, tsv);
        MessageBoxW(m_hWnd, (I18n::TrS(L"Таблица НДС скопирована в буфер (для Excel/Word):\n\n", L"VAT table copied to clipboard (for Excel/Word):\n\n") + tsv).c_str(),
                    I18n::Tr(L"Таблица НДС", L"VAT Table"), MB_OK | MB_ICONINFORMATION);
    } else if (cmd == 5010) {
        Platform::AutoInsert::CopyToClipboard(m_hWnd,
            Core::OfficeTools::FormatForExcel(m_lastValue, m_settings.decimalComma));
    } else if (cmd == 5011) {
        std::wstring formula = Core::OfficeTools::FormatAsFormula(GetEditText());
        if (!formula.empty()) Platform::AutoInsert::CopyToClipboard(m_hWnd, formula);
    } else if (cmd == 5012) {
        Platform::AutoInsert::CopyToClipboard(m_hWnd,
            Core::OfficeTools::FormatMoney(m_lastValue, m_settings.decimalComma, m_settings.insertSuffix));
    } else if (cmd == 5013) {
        auto cur = static_cast<Core::WordsCurrency>(m_settings.wordsCurrency);
        std::wstring words = Core::OfficeTools::NumberToWords(m_lastValue.AsDouble(), cur);
        Platform::AutoInsert::CopyToClipboard(m_hWnd, words);
        MessageBoxW(m_hWnd, (I18n::TrS(L"Скопировано в буфер обмена:\n\n", L"Copied to clipboard:\n\n") + words).c_str(),
                    I18n::Tr(L"Число прописью", L"Amount in Words"), MB_OK | MB_ICONINFORMATION);
    } else if (cmd == 5020) {
        std::wstring clip = Platform::AutoInsert::GetClipboardText(m_hWnd);
        auto nums = Core::OfficeTools::ParseNumbersColumn(clip);
        auto st = Core::OfficeTools::ComputeColumnStats(nums);
        if (!st.valid) {
            MessageBoxW(m_hWnd,
                        I18n::Tr(L"В буфере обмена не найдено чисел.\nСкопируйте столбец чисел в Excel и попробуйте снова.",
                                 L"No numbers found in clipboard.\nCopy a column of numbers in Excel and try again."),
                        I18n::Tr(L"Анализ столбца Excel", L"Excel Column Analysis"), MB_OK | MB_ICONINFORMATION);
            return;
        }
        auto fmt = [&](double v) {
            Core::Value cv(v);
            std::wstring s = cv.FormatDec(m_settings.decimalPrecision, m_settings.groupDigits);
            if (m_settings.decimalComma) for (wchar_t& ch : s) if (ch == L'.') ch = L',';
            return s;
        };
        std::wstring msg = I18n::TrS(L"Количество чисел: ", L"Count: ") + std::to_wstring(st.count) +
                           I18n::TrS(L"\nСумма: ", L"\nSum: ") + fmt(st.sum) +
                           I18n::TrS(L"\nСреднее: ", L"\nAverage: ") + fmt(st.avg) +
                           I18n::TrS(L"\nМедиана: ", L"\nMedian: ") + fmt(st.median) +
                           I18n::TrS(L"\nМинимум: ", L"\nMin: ") + fmt(st.minVal) +
                           I18n::TrS(L"\nМаксимум: ", L"\nMax: ") + fmt(st.maxVal) +
                           I18n::Tr(L"\n\nНажмите «Да», чтобы вставить сумму в калькулятор и скопировать её.",
                                    L"\n\nClick Yes to insert and copy the sum.");
        if (MessageBoxW(m_hWnd, msg.c_str(), I18n::Tr(L"Анализ столбца чисел из Excel", L"Excel Column Analysis"), MB_YESNO | MB_ICONINFORMATION) == IDYES) {
            std::wstring sumForEdit = Core::Value(st.sum).FormatDec(-1, false);
            SetEditText(sumForEdit);
            Platform::AutoInsert::CopyToClipboard(m_hWnd,
                Core::OfficeTools::FormatForExcel(Core::Value(st.sum), m_settings.decimalComma));
        }
    }
}

void MainWindow::PasteLastAnswerToTarget() {
    std::wstring ans = FormatCurrentValue(m_engine.GetAns());
    if (ans.empty()) return;
    if (!m_settings.insertSuffix.empty()) ans += L" " + m_settings.insertSuffix;
    Platform::AutoInsert::Instance().RecordTargetWindow();
    Platform::AutoInsert::Instance().PasteTextToTarget(ans, nullptr);
}

void MainWindow::CalculateSelectedText() {
    std::wstring prevClip = Platform::AutoInsert::GetClipboardText(m_hWnd);
    Platform::AutoInsert::SendCtrlC();
    Sleep(90);
    std::wstring sel = Platform::AutoInsert::GetClipboardText(m_hWnd);
    if (sel.empty() || sel == prevClip) {
        // Fallback: still evaluate clipboard if non-empty
        if (sel.empty()) return;
    }
    // Trim whitespace/newlines
    while (!sel.empty() && (sel.back() == L'\r' || sel.back() == L'\n' || sel.back() == L' ' || sel.back() == L'\t')) sel.pop_back();
    size_t start = 0;
    while (start < sel.size() && (sel[start] == L' ' || sel[start] == L'\t')) start++;
    sel = sel.substr(start);
    if (sel.empty()) return;

    ShowCalculator();
    SetEditText(sel);
    EvaluateExpression(true);
    Platform::AutoInsert::CopyToClipboard(m_hWnd, m_currentResultStr);
}

void MainWindow::ShowHistoryDialog() {
    HistoryDialog::Show(m_hWnd, m_history, 
        [this](const std::wstring& expr) { this->SetEditText(expr); },
        [this]() { this->ClearHistoryDisplay(); }
    );
}

void MainWindow::ShowFuncsDialog() {
    HideAutoComplete();
    FuncsDialog::Show(m_hWnd, m_udfEngine, m_engine, GetEditText(), [this](const std::wstring& text) {
        this->InsertTextToEdit(text);
    }, &m_settings);
    RECT rcClient;
    GetClientRect(m_hWnd, &rcClient);
    UpdateFavBarLayout(rcClient.right - rcClient.left, rcClient.bottom - rcClient.top);
    UpdateToolTips();
    InvalidateRect(m_hWnd, nullptr, FALSE);
}

void MainWindow::ShowDateTimeDialog() {
    HideAutoComplete();
    DateTimeDialog::Show(m_hWnd, m_settings, [this](const std::wstring& text) {
        this->SetEditText(text);
    });
}

void MainWindow::ShowSplitDialog() {
    HideAutoComplete();
    std::wstring initAmt = m_lastValue.IsError() ? L"1000" : m_lastValue.FormatDec(2, false);
    SplitDialog::Show(m_hWnd, m_settings, initAmt, [this](const std::wstring& text) {
        this->SetEditText(text);
    });
}

void MainWindow::ShowAboutDialog() {
    HideAutoComplete();
    AboutDialog::Show(m_hWnd, m_settings, m_udfEngine.GetAllFunctions().size(), [this]() {
        this->StartUpdateCheck(true);
    });
}

void MainWindow::ToggleMiniBar() {
    HideAutoComplete();
    bool wasHidden = !IsWindowVisible(m_hWnd);
    if (wasHidden) {
        m_miniBar = true;
    } else {
        m_miniBar = !m_miniBar;
    }

    int baseW = 370, baseH = 316;
    GetBaseSize(baseW, baseH);
    int clientW = (int)std::round(baseW * m_currentScale);
    int clientH = (int)std::round(baseH * m_currentScale);

    DWORD style = WS_POPUP | WS_BORDER | WS_SYSMENU | WS_CLIPCHILDREN;
    DWORD exStyle = WS_EX_APPWINDOW;
    if (m_settings.alwaysOnTop) exStyle |= WS_EX_TOPMOST;

    RECT rcWin = { 0, 0, clientW, clientH };
    AdjustWindowRectEx(&rcWin, style, FALSE, exStyle);
    int winW = rcWin.right - rcWin.left;
    int winH = rcWin.bottom - rcWin.top;

    RECT cur;
    GetWindowRect(m_hWnd, &cur);
    int x = cur.left, y = cur.top;
    EnsureWindowOnScreen(x, y, winW, winH);

    SetWindowPos(m_hWnd, m_settings.alwaysOnTop ? HWND_TOPMOST : HWND_TOP,
                 x, y, winW, winH, SWP_FRAMECHANGED);
    ApplyLayoutForClient(clientW, clientH, winW, winH);

    if (wasHidden) {
        Platform::AutoInsert::Instance().RecordTargetWindow();
        ShowCalculator();
    } else {
        SetFocus(m_hEdit);
    }
}

void MainWindow::ShowNotepadDialog() {
    HideAutoComplete();
    NotepadDialog::Show(m_hWnd, m_engine, m_udfEngine, m_settings, [this](const std::wstring& text) {
        this->SetEditText(text);
    });
}

void MainWindow::ShowCurrencyDialog() {
    HideAutoComplete();
    std::wstring initAmt = m_lastValue.IsError() ? L"100" : m_lastValue.FormatDec(2, false);
    CurrencyDialog::Show(m_hWnd, initAmt, [this](const std::wstring& text) {
        this->SetEditText(text);
    });
}

void MainWindow::StartUpdateCheck(bool manual) {
    if (m_updateChecking || !m_hWnd) return;
    m_updateChecking = true;
    HWND target = m_hWnd;
    std::thread([target, manual]() {
        if (!manual) Sleep(2500);
        auto* info = new Platform::UpdateInfo(Platform::Updater::CheckLatest());
        if (!PostMessageW(target, WM_APP_UPDATE_FOUND, manual ? 1 : 0, reinterpret_cast<LPARAM>(info))) {
            delete info;
        }
    }).detach();
}

void MainWindow::ApplySkin(const std::wstring& skinName) {
    m_settings.skinFile = skinName;
    m_settings.Save(Storage::Settings::GetDefaultIniPath());
    if (skinName.empty()) {
        m_skinLoader.Unload();
    } else {
        m_skinLoader.Load(skinName);
    }
    if (m_hEditBrush) { DeleteObject(m_hEditBrush); m_hEditBrush = nullptr; }
    if (m_hHistoryBrush) { DeleteObject(m_hHistoryBrush); m_hHistoryBrush = nullptr; }
    RedrawWindow(m_hWnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

void MainWindow::HideAutoComplete() {
    if (m_hAutoComplete && IsWindowVisible(m_hAutoComplete)) {
        ShowWindow(m_hAutoComplete, SW_HIDE);
    }
}

void MainWindow::UpdateAutoComplete(bool forceShow) {
    if (!m_hEdit || !m_hWnd || m_acUpdating) return;

    std::wstring text = GetEditText();
    DWORD selStart = 0, selEnd = 0;
    SendMessageW(m_hEdit, EM_GETSEL, (WPARAM)&selStart, (LPARAM)&selEnd);
    if (selStart != selEnd || selEnd > text.size()) {
        HideAutoComplete();
        return;
    }

    size_t wordEnd = selEnd;
    size_t wordStart = wordEnd;
    while (wordStart > 0 && (iswalnum(text[wordStart - 1]) || text[wordStart - 1] == L'_')) {
        wordStart--;
    }
    std::wstring prefix = text.substr(wordStart, wordEnd - wordStart);
    if (!forceShow && prefix.size() < 2) {
        HideAutoComplete();
        return;
    }
    // Skip pure numbers
    bool hasLetter = false;
    for (wchar_t ch : prefix) if (iswalpha(ch) || ch == L'_') { hasLetter = true; break; }
    if (!forceShow && !hasLetter) {
        HideAutoComplete();
        return;
    }

    std::wstring lowerPref = prefix;
    for (wchar_t& ch : lowerPref) ch = towlower(ch);

    struct AcItem { std::wstring label; std::wstring insert; };
    std::vector<AcItem> matches;
    auto addMatch = [&](const std::wstring& name, bool isFunc, const std::wstring& hint) {
        std::wstring ln = name;
        for (wchar_t& ch : ln) ch = towlower(ch);
        if (!lowerPref.empty() && ln.find(lowerPref) != 0) return;
        for (const auto& ex : matches) {
            std::wstring le = ex.insert;
            for (wchar_t& ch : le) ch = towlower(ch);
            std::wstring cand = isFunc ? (name + L"(") : name;
            std::wstring lc = cand;
            for (wchar_t& ch : lc) ch = towlower(ch);
            if (le == lc) return;
        }
        std::wstring lbl = isFunc ? (name + L"()") : name;
        if (!hint.empty()) lbl += L"  — " + hint;
        matches.push_back({ lbl, isFunc ? (name + L"(") : name });
    };

    static const wchar_t* builtins[] = {
        L"sin", L"cos", L"tan", L"cotan", L"sec", L"cosec",
        L"arcsin", L"arccos", L"arctan", L"sinh", L"cosh", L"tanh",
        L"sqrt", L"sqr", L"cbrt", L"exp", L"ln", L"log2", L"log10", L"log",
        L"abs", L"round", L"trunc", L"frac", L"fact", L"hypot",
        L"sum", L"avg", L"min", L"max", L"std", L"stdp",
        L"degtorad", L"radtodeg", L"dmstodeg", L"degtodms",
        L"sln", L"ddb", L"syd", L"fval", L"pval", L"npv", L"nper", L"paymt", L"ipaymt", L"ppaymt", L"irr", L"irate"
    };
    for (const wchar_t* b : builtins) addMatch(b, true, I18n::Tr(L"встроенная", L"built-in"));
    addMatch(L"pi", false, L"3.14159...");
    addMatch(L"ans", false, I18n::Tr(L"прошлый ответ", L"last result"));

    for (const auto& fn : m_udfEngine.GetAllFunctions()) {
        std::wstring hint = fn.description.empty()
            ? I18n::TranslateUdfCategory(fn.category)
            : I18n::TranslateUdfDescription(fn.description);
        addMatch(fn.name, !fn.params.empty(), hint);
    }

    if (matches.empty()) {
        HideAutoComplete();
        return;
    }

    if (!m_hAutoComplete) {
        m_hAutoComplete = CreateWindowExW(
            WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
            L"LISTBOX", nullptr,
            WS_POPUP | WS_BORDER | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
            0, 0, 260, 140, m_hWnd, nullptr, m_hInstance, nullptr);
        if (m_hFontHistory) SendMessageW(m_hAutoComplete, WM_SETFONT, (WPARAM)m_hFontHistory, TRUE);
    }

    SendMessageW(m_hAutoComplete, LB_RESETCONTENT, 0, 0);
    m_acValues.clear();
    size_t limit = (matches.size() > 12) ? 12 : matches.size();
    for (size_t i = 0; i < limit; ++i) {
        SendMessageW(m_hAutoComplete, LB_ADDSTRING, 0, (LPARAM)matches[i].label.c_str());
        m_acValues.push_back(matches[i].insert);
    }
    SendMessageW(m_hAutoComplete, LB_SETCURSEL, 0, 0);

    RECT rcEditScreen;
    GetWindowRect(m_hEdit, &rcEditScreen);
    int itemH = (int)SendMessageW(m_hAutoComplete, LB_GETITEMHEIGHT, 0, 0);
    if (itemH <= 0) itemH = 18;
    int popW = rcEditScreen.right - rcEditScreen.left;
    int popH = static_cast<int>(limit) * itemH + 6;
    if (popH > 180) popH = 180;
    SetWindowPos(m_hAutoComplete, HWND_TOPMOST, rcEditScreen.left, rcEditScreen.bottom, popW, popH, SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

bool MainWindow::AcceptAutoComplete() {
    if (!m_hAutoComplete || !IsWindowVisible(m_hAutoComplete)) return false;
    int sel = (int)SendMessageW(m_hAutoComplete, LB_GETCURSEL, 0, 0);
    if (sel == LB_ERR || sel >= static_cast<int>(m_acValues.size())) {
        HideAutoComplete();
        return false;
    }

    std::wstring text = GetEditText();
    DWORD selStart = 0, selEnd = 0;
    SendMessageW(m_hEdit, EM_GETSEL, (WPARAM)&selStart, (LPARAM)&selEnd);
    size_t wordEnd = selEnd;
    size_t wordStart = wordEnd;
    while (wordStart > 0 && (iswalnum(text[wordStart - 1]) || text[wordStart - 1] == L'_')) {
        wordStart--;
    }

    m_acUpdating = true;
    SendMessageW(m_hEdit, EM_SETSEL, (WPARAM)wordStart, (LPARAM)wordEnd);
    SendMessageW(m_hEdit, EM_REPLACESEL, TRUE, (LPARAM)m_acValues[sel].c_str());
    m_acUpdating = false;
    HideAutoComplete();
    EvaluateExpression(false);
    return true;
}

void MainWindow::SetScale(int percent) {
    m_settings.uiScalePercent = percent;
    m_settings.Save(Storage::Settings::GetDefaultIniPath());

    m_currentScale = m_settings.uiScalePercent / 100.0f;
    int baseW = 370, baseH = 316;
    GetBaseSize(baseW, baseH);

    int clientW = (int)std::round(baseW * m_currentScale);
    int clientH = (int)std::round(baseH * m_currentScale);

    DWORD style = WS_POPUP | WS_BORDER | WS_SYSMENU | WS_CLIPCHILDREN;
    DWORD exStyle = WS_EX_APPWINDOW;
    if (m_settings.alwaysOnTop) exStyle |= WS_EX_TOPMOST;

    RECT rcWin = { 0, 0, clientW, clientH };
    AdjustWindowRectEx(&rcWin, style, FALSE, exStyle);
    int winW = rcWin.right - rcWin.left;
    int winH = rcWin.bottom - rcWin.top;

    SetWindowPos(m_hWnd, nullptr, 0, 0, winW, winH, SWP_NOMOVE | SWP_NOZORDER | SWP_FRAMECHANGED);
    ApplyLayoutForClient(clientW, clientH, winW, winH);
}

void MainWindow::SwitchView(Storage::ViewMode view) {
    m_miniBar = false;
    m_settings.viewMode = view;
    m_settings.Save(Storage::Settings::GetDefaultIniPath());

    int baseW = 370, baseH = 316;
    GetBaseSize(baseW, baseH);

    int clientW = (int)std::round(baseW * m_currentScale);
    int clientH = (int)std::round(baseH * m_currentScale);

    DWORD style = WS_POPUP | WS_BORDER | WS_SYSMENU | WS_CLIPCHILDREN;
    DWORD exStyle = WS_EX_APPWINDOW;
    if (m_settings.alwaysOnTop) exStyle |= WS_EX_TOPMOST;

    RECT rcWin = { 0, 0, clientW, clientH };
    AdjustWindowRectEx(&rcWin, style, FALSE, exStyle);
    int winW = rcWin.right - rcWin.left;
    int winH = rcWin.bottom - rcWin.top;

    SetWindowPos(m_hWnd, nullptr, 0, 0, winW, winH, SWP_NOMOVE | SWP_NOZORDER | SWP_FRAMECHANGED);
    ApplyLayoutForClient(clientW, clientH, winW, winH);
}

void MainWindow::SwitchTheme(Storage::ThemeType theme) {
    m_settings.theme = theme;
    DialogTheme::SetTheme(theme);
    m_settings.skinFile.clear();
    m_skinLoader.Unload();
    m_settings.Save(Storage::Settings::GetDefaultIniPath());
    if (m_hEditBrush) {
        DeleteObject(m_hEditBrush);
        m_hEditBrush = nullptr;
    }
    if (m_hHistoryBrush) {
        DeleteObject(m_hHistoryBrush);
        m_hHistoryBrush = nullptr;
    }
    RedrawWindow(m_hWnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

void MainWindow::ShowMainMenu() {
    HMENU hMenu = CreatePopupMenu();

    // 1. View submenu
    HMENU hViewSub = CreatePopupMenu();
    AppendMenuW(hViewSub, MF_STRING | (m_settings.viewMode == Storage::ViewMode::EngineeringWithHistory ? MF_CHECKED : 0), 1001, I18n::Tr(L"Инженерный с историей (как в оригинале)", L"Engineering with History (classic)"));
    AppendMenuW(hViewSub, MF_STRING | (m_settings.viewMode == Storage::ViewMode::Engineering ? MF_CHECKED : 0), 1002, I18n::Tr(L"Инженерный (без истории)", L"Engineering (no history)"));
    AppendMenuW(hViewSub, MF_STRING | (m_settings.viewMode == Storage::ViewMode::Simple ? MF_CHECKED : 0), 1003, I18n::Tr(L"Простой (компактный)", L"Simple (compact)"));
    AppendMenuW(hViewSub, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hViewSub, MF_STRING | (m_settings.viewMode == Storage::ViewMode::Programmer ? MF_CHECKED : 0), 1004, I18n::Tr(L"Программистский (HEX/DEC/OCT/BIN)", L"Programmer (HEX/DEC/OCT/BIN)"));
    AppendMenuW(hViewSub, MF_STRING | (m_settings.viewMode == Storage::ViewMode::Statistical ? MF_CHECKED : 0), 1005, I18n::Tr(L"Статистический", L"Statistical"));
    AppendMenuW(hViewSub, MF_STRING | (m_settings.viewMode == Storage::ViewMode::Financial ? MF_CHECKED : 0), 1006, I18n::Tr(L"Финансовый (НДС, кредиты, валюты)", L"Financial (VAT, loans, currencies)"));
    AppendMenuW(hViewSub, MF_STRING | (m_settings.viewMode == Storage::ViewMode::Converter ? MF_CHECKED : 0), 1007, I18n::Tr(L"Перевод величин", L"Unit Converter"));
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hViewSub, I18n::Tr(L"Вид интерфейса", L"View"));
    AppendMenuW(hMenu, MF_STRING | (m_miniBar ? MF_CHECKED : 0), 1039, I18n::Tr(L"Компактная строка (Mini Bar)\tCtrl+Alt+K", L"Compact Mini Bar\tCtrl+Alt+K"));

    // 2. Scale submenu
    HMENU hScaleSub = CreatePopupMenu();
    AppendMenuW(hScaleSub, MF_STRING | (m_settings.uiScalePercent == 100 ? MF_CHECKED : 0), 1031, I18n::Tr(L"100% (Компактный)", L"100% (Compact)"));
    AppendMenuW(hScaleSub, MF_STRING | (m_settings.uiScalePercent == 125 ? MF_CHECKED : 0), 1032, I18n::Tr(L"125% (По умолчанию / как в оригинале)", L"125% (Default / classic)"));
    AppendMenuW(hScaleSub, MF_STRING | (m_settings.uiScalePercent == 150 ? MF_CHECKED : 0), 1033, I18n::Tr(L"150% (Крупный)", L"150% (Large)"));
    AppendMenuW(hScaleSub, MF_STRING | (m_settings.uiScalePercent == 175 ? MF_CHECKED : 0), 1034, I18n::Tr(L"175% (Очень крупный)", L"175% (Extra large)"));
    AppendMenuW(hScaleSub, MF_STRING | (m_settings.uiScalePercent == 200 ? MF_CHECKED : 0), 1035, I18n::Tr(L"200% (4K мониторы)", L"200% (4K displays)"));
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hScaleSub, I18n::Tr(L"Масштаб окна", L"Scale"));

    // 3. Theme submenu
    HMENU hThemeSub = CreatePopupMenu();
    AppendMenuW(hThemeSub, MF_STRING | (!m_skinLoader.IsActive() && m_settings.theme == Storage::ThemeType::ClassicAuthentic ? MF_CHECKED : 0), 1011, I18n::Tr(L"Классическая Windows (Authentic)", L"Classic Windows (Authentic)"));
    AppendMenuW(hThemeSub, MF_STRING | (!m_skinLoader.IsActive() && m_settings.theme == Storage::ThemeType::DarkEngineering ? MF_CHECKED : 0), 1012, I18n::Tr(L"Темная инженерная", L"Dark Engineering"));
    AppendMenuW(hThemeSub, MF_STRING | (!m_skinLoader.IsActive() && m_settings.theme == Storage::ThemeType::SlateBlue ? MF_CHECKED : 0), 1013, I18n::Tr(L"Грифельно-синяя", L"Slate Blue"));
    if (!m_skinNames.empty()) {
        AppendMenuW(hThemeSub, MF_SEPARATOR, 0, nullptr);
        HMENU hAprSub = CreatePopupMenu();
        AppendMenuW(hAprSub, MF_STRING | (!m_skinLoader.IsActive() ? MF_CHECKED : 0), 6000, I18n::Tr(L"(Без обложки — встроенная тема)", L"(No skin — built-in theme)"));
        AppendMenuW(hAprSub, MF_SEPARATOR, 0, nullptr);
        for (size_t i = 0; i < m_skinNames.size() && i < 80; ++i) {
            UINT fl = MF_STRING | (m_skinLoader.IsActive() && m_settings.skinFile == m_skinNames[i] ? MF_CHECKED : 0);
            AppendMenuW(hAprSub, fl, 6001 + (UINT)i, m_skinNames[i].c_str());
        }
        AppendMenuW(hThemeSub, MF_POPUP, (UINT_PTR)hAprSub, I18n::Tr(L"Оригинальные обложки (.apr)", L"Original skins (.apr)"));
    }
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hThemeSub, I18n::Tr(L"Обложки / Тема", L"Skins / Theme"));

    // 4. Opacity submenu
    HMENU hOpacSub = CreatePopupMenu();
    const int opacList[] = { 100, 90, 80, 70, 60, 50, 40, 30 };
    for (int i = 0; i < 8; ++i) {
        std::wstring lbl = std::to_wstring(opacList[i]) + L"%";
        if (opacList[i] == 100) lbl += I18n::Tr(L" (непрозрачное)", L" (opaque)");
        AppendMenuW(hOpacSub, MF_STRING | (m_settings.opacityPercent == opacList[i] ? MF_CHECKED : 0), 1040 + i, lbl.c_str());
    }
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hOpacSub, I18n::Tr(L"Прозрачность окна", L"Opacity"));

    // 5. Language submenu
    HMENU hLangSub = CreatePopupMenu();
    AppendMenuW(hLangSub, MF_STRING | (!I18n::IsEn() ? MF_CHECKED : 0), 1050, L"Русский (Russian)");
    AppendMenuW(hLangSub, MF_STRING | (I18n::IsEn() ? MF_CHECKED : 0), 1051, L"English (Английский)");
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hLangSub, I18n::Tr(L"Язык / Language", L"Language / Язык"));

    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    // Favorites submenu
    std::vector<std::wstring> favNames = m_settings.GetFavoriteList();
    HMENU hFavSub = CreatePopupMenu();
    for (size_t i = 0; i < favNames.size() && i < 30; ++i) {
        std::wstring label = L"★ " + favNames[i];
        const auto& allFns = m_udfEngine.GetAllFunctions();
        for (const auto& fn : allFns) {
            if (_wcsicmp(fn.name.c_str(), favNames[i].c_str()) == 0 && !fn.description.empty()) {
                label += L" — " + I18n::TranslateUdfDescription(fn.description);
                break;
            }
        }
        AppendMenuW(hFavSub, MF_STRING, 7001 + static_cast<UINT>(i), label.c_str());
    }
    if (!favNames.empty()) AppendMenuW(hFavSub, MF_SEPARATOR, 0, nullptr);
    {
        size_t maxBar = (m_settings.viewMode == Storage::ViewMode::Simple) ? 6 : 10;
        std::wstring info = I18n::TrS(L"На панели калькулятора: ", L"On calculator bar: ") +
                            std::to_wstring((favNames.size() < maxBar) ? favNames.size() : maxBar) +
                            L" / " + std::to_wstring(maxBar) +
                            (favNames.size() > maxBar ? (I18n::TrS(L" (всего ", L" (total ") + std::to_wstring(favNames.size()) + L")") : L"");
        AppendMenuW(hFavSub, MF_STRING | MF_GRAYED, 0, info.c_str());
    }
    AppendMenuW(hFavSub, MF_STRING, 7000, I18n::Tr(L"Управлять избранным / Библиотека...", L"Manage favorites / Library..."));
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hFavSub, I18n::Tr(L"⭐ Избранное (.udf)", L"⭐ Favorites (.udf)"));

    HMENU hOfficeSub = BuildOfficeSubmenu();
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hOfficeSub, I18n::Tr(L"Excel / Docs / НДС", L"Excel / Docs / VAT"));
    AppendMenuW(hMenu, MF_STRING, 1021, I18n::Tr(L"Библиотека функций и конвертеров (.udf)...", L"Function & Converter Library (.udf)..."));
    AppendMenuW(hMenu, MF_STRING, 1029, I18n::Tr(L"Мини-блокнот расчётов...", L"Calculation Notepad..."));
    AppendMenuW(hMenu, MF_STRING, 1030, I18n::Tr(L"Курсы валют и конвертер...", L"Currency Rates & Converter..."));
    AppendMenuW(hMenu, MF_STRING, 1037, I18n::Tr(L"Калькулятор дат и времени...", L"Date & Time Calculator..."));
    AppendMenuW(hMenu, MF_STRING, 1038, I18n::Tr(L"Сплит счёта и чаевые...", L"Bill Split & Tip..."));
    AppendMenuW(hMenu, MF_STRING, 1022, I18n::Tr(L"История вычислений (Менеджер)...", L"Calculation History (Manager)..."));
    AppendMenuW(hMenu, MF_STRING, 1026, I18n::Tr(L"💾 Сохранить историю в .txt...", L"💾 Save history to .txt..."));
    AppendMenuW(hMenu, MF_STRING, 1028, I18n::Tr(L"📊 Экспорт истории в Excel (.csv)...", L"📊 Export history to Excel (.csv)..."));
    AppendMenuW(hMenu, MF_STRING, 1027, I18n::Tr(L"🗑️ Очистить историю вычислений", L"🗑️ Clear calculation history"));
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING, 1023, I18n::Tr(L"Настройки горячих клавиш...", L"Settings & Hotkeys..."));
    AppendMenuW(hMenu, MF_STRING, 1036, I18n::Tr(L"Проверить обновления...", L"Check for Updates..."));
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING, 1024, I18n::Tr(L"О программе ZNumLock Calculator...", L"About ZNumLock Calculator..."));
    AppendMenuW(hMenu, MF_STRING, 1025, I18n::Tr(L"Выход", L"Exit"));

    POINT pt;
    GetCursorPos(&pt);
    SetForegroundWindow(m_hWnd);
    int cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, m_hWnd, nullptr);
    DestroyMenu(hMenu);

    if (cmd >= 5000 && cmd <= 5099) HandleOfficeCommand(cmd);
    else if (cmd == 6000) ApplySkin(L"");
    else if (cmd >= 6001 && cmd <= 6080) {
        size_t idx = static_cast<size_t>(cmd - 6001);
        if (idx < m_skinNames.size()) ApplySkin(m_skinNames[idx]);
    }
    else if (cmd == 1001) SwitchView(Storage::ViewMode::EngineeringWithHistory);
    else if (cmd == 1002) SwitchView(Storage::ViewMode::Engineering);
    else if (cmd == 1003) SwitchView(Storage::ViewMode::Simple);
    else if (cmd == 1004) SwitchView(Storage::ViewMode::Programmer);
    else if (cmd == 1005) SwitchView(Storage::ViewMode::Statistical);
    else if (cmd == 1006) SwitchView(Storage::ViewMode::Financial);
    else if (cmd == 1007) SwitchView(Storage::ViewMode::Converter);
    else if (cmd == 1031) SetScale(100);
    else if (cmd == 1032) SetScale(125);
    else if (cmd == 1033) SetScale(150);
    else if (cmd == 1034) SetScale(175);
    else if (cmd == 1035) SetScale(200);
    else if (cmd == 1011) SwitchTheme(Storage::ThemeType::ClassicAuthentic);
    else if (cmd == 1012) SwitchTheme(Storage::ThemeType::DarkEngineering);
    else if (cmd == 1013) SwitchTheme(Storage::ThemeType::SlateBlue);
    else if (cmd >= 1040 && cmd <= 1047) {
        const int opacList[] = { 100, 90, 80, 70, 60, 50, 40, 30 };
        m_settings.opacityPercent = opacList[cmd - 1040];
        m_settings.Save(Storage::Settings::GetDefaultIniPath());
        ApplyOpacity();
    }
    else if (cmd == 1050 || cmd == 1051) {
        m_settings.language = (cmd == 1051) ? 1 : 0;
        I18n::SetLang(m_settings.language == 1 ? I18n::Lang::En : I18n::Lang::Ru);
        m_settings.Save(Storage::Settings::GetDefaultIniPath());
        Platform::CurrencyRates::Instance().RebuildList();
        m_keypad.SetView(m_settings.viewMode, m_currentScale);
        EvaluateExpression(false);
        InvalidateRect(m_hWnd, nullptr, TRUE);
    }
    else if (cmd == 7000) ShowFuncsDialog();
    else if (cmd >= 7001 && cmd <= 7030) {
        size_t idx = static_cast<size_t>(cmd - 7001);
        if (idx < favNames.size()) {
            std::wstring call = favNames[idx];
            bool hasParams = true;
            for (const auto& fn : m_udfEngine.GetAllFunctions()) {
                if (_wcsicmp(fn.name.c_str(), call.c_str()) == 0) {
                    hasParams = !fn.params.empty();
                    call = fn.name;
                    break;
                }
            }
            InsertTextToEdit(hasParams ? (call + L"(") : call);
        }
    }
    else if (cmd == 1021) ShowFuncsDialog();
    else if (cmd == 1029) ShowNotepadDialog();
    else if (cmd == 1030) ShowCurrencyDialog();
    else if (cmd == 1037) ShowDateTimeDialog();
    else if (cmd == 1038) ShowSplitDialog();
    else if (cmd == 1039) ToggleMiniBar();
    else if (cmd == 1022) ShowHistoryDialog();
    else if (cmd == 1026) ExportHistoryToFile();
    else if (cmd == 1028) ExportHistoryToCsv();
    else if (cmd == 1027) ClearHistory();
    else if (cmd == 1023) SettingsDialog::Show(m_hWnd, m_settings, [this](const Storage::Settings& s) { this->ApplySettings(s); });
    else if (cmd == 1036) StartUpdateCheck(true);
    else if (cmd == 1024) ShowAboutDialog();
    else if (cmd == 1025) DestroyWindow(m_hWnd);
}

void MainWindow::ApplySettings(const Storage::Settings& newSettings) {
    bool themeChanged = (newSettings.theme != m_settings.theme);
    m_settings = newSettings;
    DialogTheme::SetTheme(m_settings.theme);
    I18n::SetLang(m_settings.language == 1 ? I18n::Lang::En : I18n::Lang::Ru);
    Platform::CurrencyRates::Instance().RebuildList();
    if (themeChanged) {
        m_settings.skinFile.clear();
        m_skinLoader.Unload();
    }
    m_engine.trigMode = static_cast<Core::TrigMode>(m_settings.trigMode);
    m_keypad.SetView(m_settings.viewMode, m_currentScale);
    Platform::KeyboardHook::Instance().UpdateSettings(m_settings);

    // Reset cached brushes so child edit/history controls adopt new theme colors cleanly
    if (m_hEditBrush) {
        DeleteObject(m_hEditBrush);
        m_hEditBrush = nullptr;
    }
    if (m_hHistoryBrush) {
        DeleteObject(m_hHistoryBrush);
        m_hHistoryBrush = nullptr;
    }

    // Apply always on top & opacity
    SetWindowPos(m_hWnd, m_settings.alwaysOnTop ? HWND_TOPMOST : HWND_NOTOPMOST, 
                 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
    ApplyOpacity();

    // Apply scale & view
    SetScale(m_settings.uiScalePercent);
    EvaluateExpression(false);
    RedrawWindow(m_hWnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

void MainWindow::ExecuteCommand(const std::wstring& cmd) {
    if (cmd == L"CMD_ENTER") {
        EvaluateExpression(true);
    } else if (cmd == L"CMD_CLEAR") {
        SetEditText(L"");
    } else if (cmd == L"CMD_BACKSPACE") {
        std::wstring s = GetEditText();
        if (!s.empty()) {
            s.pop_back();
            SetEditText(s);
        }
    } else if (cmd == L"CMD_INV") {
        m_inv = !m_inv;
        InvalidateRect(m_hWnd, nullptr, FALSE);
    } else if (cmd == L"CMD_HYP") {
        m_hyp = !m_hyp;
        InvalidateRect(m_hWnd, nullptr, FALSE);
    } else if (cmd == L"CMD_PASTE") {
        if (OpenClipboard(m_hWnd)) {
            HANDLE hData = GetClipboardData(CF_UNICODETEXT);
            if (hData) {
                wchar_t* pText = (wchar_t*)GlobalLock(hData);
                if (pText) {
                    InsertTextToEdit(pText);
                    GlobalUnlock(hData);
                }
            }
            CloseClipboard();
        }
    } else if (cmd == L"CMD_COPY") {
        Platform::AutoInsert::CopyToClipboard(m_hWnd, GetEditText());
    } else if (cmd == L"CMD_AINSERT") {
        m_settings.autoInsert = !m_settings.autoInsert;
        m_settings.Save(Storage::Settings::GetDefaultIniPath());
        InvalidateRect(m_hWnd, nullptr, FALSE);
    } else if (cmd == L"CMD_ACLIP") {
        m_settings.autoCopyClipboard = !m_settings.autoCopyClipboard;
        m_settings.Save(Storage::Settings::GetDefaultIniPath());
        InvalidateRect(m_hWnd, nullptr, FALSE);
    } else if (cmd == L"CMD_AEXEC") {
        m_settings.autoExecute = !m_settings.autoExecute;
        m_settings.Save(Storage::Settings::GetDefaultIniPath());
        InvalidateRect(m_hWnd, nullptr, FALSE);
    } else if (cmd == L"CMD_MC") {
        m_engine.ClearMemory(m_settings.activeMemoryCell);
        InvalidateRect(m_hWnd, &m_rcMemBadge, FALSE);
    } else if (cmd == L"CMD_MR") {
        SetEditText(FormatCurrentValue(m_engine.GetMemory(m_settings.activeMemoryCell)));
    } else if (cmd == L"CMD_MS") {
        m_engine.SetMemory(m_settings.activeMemoryCell, m_lastValue);
        InvalidateRect(m_hWnd, &m_rcMemBadge, FALSE);
    } else if (cmd == L"CMD_MPLUS") {
        m_engine.SetMemory(m_settings.activeMemoryCell, m_engine.GetMemory(m_settings.activeMemoryCell) + m_lastValue);
        InvalidateRect(m_hWnd, &m_rcMemBadge, FALSE);
    } else if (cmd == L"CMD_MMINUS") {
        m_engine.SetMemory(m_settings.activeMemoryCell, m_engine.GetMemory(m_settings.activeMemoryCell) - m_lastValue);
        InvalidateRect(m_hWnd, &m_rcMemBadge, FALSE);
    } else if (cmd == L"CMD_EXPFORMAT") {
        CycleExpFormat();
    } else if (cmd == L"CMD_RESFORMAT") {
        CycleResFormat();
    } else if (cmd == L"CMD_CURRENCY") {
        ShowCurrencyDialog();
    } else if (cmd == L"CMD_FUNCS") {
        ShowFuncsDialog();
    } else if (cmd == L"CMD_NOTEPAD") {
        ShowNotepadDialog();
    } else if (cmd == L"CMD_VAT_ADD") {
        HandleOfficeCommand(5001);
    } else if (cmd == L"CMD_VAT_SUB") {
        HandleOfficeCommand(5002);
    } else if (cmd == L"CMD_OFFICE_COL") {
        HandleOfficeCommand(5020);
    }
}

void MainWindow::ShowMemoryMenu() {
    HMENU hMenu = CreatePopupMenu();
    for (int i = 0; i <= 9; ++i) {
        std::wstring label = L"M" + std::to_wstring(i) + L": ";
        if (m_engine.IsMemoryEmpty(i)) {
            label += I18n::Tr(L"(пусто)", L"(empty)");
        } else {
            label += FormatCurrentValue(m_engine.GetMemory(i));
        }
        UINT flags = MF_STRING | (m_settings.activeMemoryCell == i ? MF_CHECKED : 0);
        AppendMenuW(hMenu, flags, 4000 + i, label.c_str());
    }
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING, 4020, I18n::Tr(L"Вставить активную ячейку (MR)", L"Recall active cell (MR)"));
    AppendMenuW(hMenu, MF_STRING, 4021, I18n::Tr(L"Очистить активную ячейку (MC)", L"Clear active cell (MC)"));
    AppendMenuW(hMenu, MF_STRING, 4022, I18n::Tr(L"Очистить все ячейки (M0–M9)", L"Clear all cells (M0–M9)"));

    POINT pt;
    GetCursorPos(&pt);
    SetForegroundWindow(m_hWnd);
    int cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, m_hWnd, nullptr);
    DestroyMenu(hMenu);

    if (cmd >= 4000 && cmd <= 4009) {
        m_settings.activeMemoryCell = cmd - 4000;
        m_settings.Save(Storage::Settings::GetDefaultIniPath());
        InvalidateRect(m_hWnd, &m_rcMemBadge, FALSE);
    } else if (cmd == 4020) {
        ExecuteCommand(L"CMD_MR");
    } else if (cmd == 4021) {
        ExecuteCommand(L"CMD_MC");
    } else if (cmd == 4022) {
        m_engine.ClearAllMemory();
        InvalidateRect(m_hWnd, &m_rcMemBadge, FALSE);
    }
}

void MainWindow::OnPaint(HDC hdc) {
    RECT rcClient;
    GetClientRect(m_hWnd, &rcClient);
    int width = rcClient.right - rcClient.left;
    int height = rcClient.bottom - rcClient.top;

    // Double buffer
    HDC hdcMem = CreateCompatibleDC(hdc);
    HBITMAP hbmMem = CreateCompatibleBitmap(hdc, width, height);
    HBITMAP hbmOld = (HBITMAP)SelectObject(hdcMem, hbmMem);

    ThemeColors colors = Theme::GetColors(m_settings.theme);
    bool hasSkin = m_skinLoader.IsActive();
    if (hasSkin) {
        const auto& sk = m_skinLoader.GetData();
        auto blend = [](COLORREF a, COLORREF b, int pctA) -> COLORREF {
            int pctB = 100 - pctA;
            return RGB(
                (GetRValue(a) * pctA + GetRValue(b) * pctB) / 100,
                (GetGValue(a) * pctA + GetGValue(b) * pctB) / 100,
                (GetBValue(a) * pctA + GetBValue(b) * pctB) / 100
            );
        };
        auto lum = [](COLORREF c) {
            return (GetRValue(c) * 299 + GetGValue(c) * 587 + GetBValue(c) * 114) / 1000;
        };

        colors.bgMain = sk.avgBg;
        colors.bgPanel = sk.isDarkSkin ? blend(sk.avgBg, RGB(15, 18, 26), 45)
                                       : blend(sk.avgBg, RGB(255, 255, 255), 30);
        colors.bgEdit = sk.editBg;
        colors.btnNormal = sk.isDarkSkin ? blend(sk.shadowLight, sk.avgBg, 40)
                                         : blend(sk.shadowLight, RGB(255, 255, 255), 60);
        colors.btnFunction = sk.isDarkSkin ? blend(sk.shadowDark, sk.avgBg, 50)
                                           : blend(sk.shadowLight, sk.avgBg, 70);
        colors.btnOperator = blend(sk.shadowLight, sk.shadowDark, sk.isDarkSkin ? 35 : 55);
        colors.btnHover = blend(colors.btnNormal, RGB(255, 255, 255), 72);
        colors.btnPress = blend(colors.btnNormal, sk.shadowDark, 55);
        colors.btnEnter = blend(sk.shadowDark, sk.isDarkSkin ? RGB(0, 120, 95) : RGB(25, 70, 130), 50);
        colors.border = sk.shadowDark;

        int btnLum = lum(colors.btnNormal);
        colors.textPrimary = (btnLum < 135) ? RGB(248, 248, 252) : RGB(15, 15, 20);
        int panelLum = lum(colors.bgPanel);
        colors.textAccent = (panelLum < 135) ? RGB(248, 248, 252) : RGB(0, 35, 110);
        colors.textResult = colors.textAccent;
    }
    bool isClassic = !hasSkin && (colors.bgMain == RGB(236, 233, 216));

    // Fill background (smart tile for textures, smooth HALFTONE stretch for strips/full skins)
    HBRUSH hBgBrush = CreateSolidBrush(colors.bgMain);
    FillRect(hdcMem, &rcClient, hBgBrush);
    DeleteObject(hBgBrush);
    if (hasSkin && m_skinLoader.GetData().hBgBitmap) {
        const auto& sk = m_skinLoader.GetData();
        int bw = sk.bmpWidth, bh = sk.bmpHeight;
        if (bw > 0 && bh > 0) {
            HDC hdcSkin = CreateCompatibleDC(hdcMem);
            HBITMAP hOldSkin = (HBITMAP)SelectObject(hdcSkin, sk.hBgBitmap);
            if (sk.tileBg) {
                for (int y = 0; y < height; y += bh) {
                    for (int x = 0; x < width; x += bw) {
                        BitBlt(hdcMem, x, y, bw, bh, hdcSkin, 0, 0, SRCCOPY);
                    }
                }
            } else {
                SetStretchBltMode(hdcMem, HALFTONE);
                SetBrushOrgEx(hdcMem, 0, 0, nullptr);
                StretchBlt(hdcMem, 0, 0, width, height, hdcSkin, 0, 0, bw, bh, SRCCOPY);
            }
            SelectObject(hdcSkin, hOldSkin);
            DeleteDC(hdcSkin);
        }
    }

    SetBkMode(hdcMem, TRANSPARENT);

    // Draw standard header/format buttons
    auto drawBtn = [&](const RECT& r, const wchar_t* txt, bool active = false) {
        if (r.right <= r.left || r.bottom <= r.top) return;

        RECT rc = r;
        if (isClassic) {
            HBRUSH hb = CreateSolidBrush(colors.btnNormal);
            FillRect(hdcMem, &rc, hb);
            DeleteObject(hb);

            UINT edge = active ? (BDR_SUNKENINNER | BDR_SUNKENOUTER) : (BDR_RAISEDINNER | BDR_RAISEDOUTER);
            DrawEdge(hdcMem, &rc, edge, BF_RECT);
        } else {
            COLORREF bg = active ? colors.btnEnter : colors.btnNormal;
            HBRUSH hb = CreateSolidBrush(bg);
            HPEN hp = CreatePen(PS_SOLID, 1, colors.border);
            HBRUSH ob = (HBRUSH)SelectObject(hdcMem, hb);
            HPEN op = (HPEN)SelectObject(hdcMem, hp);
            RoundRect(hdcMem, rc.left, rc.top, rc.right, rc.bottom, 3, 3);
            SelectObject(hdcMem, ob);
            SelectObject(hdcMem, op);
            DeleteObject(hb);
            DeleteObject(hp);
        }

        COLORREF bgForLum = active ? colors.btnEnter : colors.btnNormal;
        int btnLum = (GetRValue(bgForLum) * 299 + GetGValue(bgForLum) * 587 + GetBValue(bgForLum) * 114) / 1000;
        COLORREF tc = isClassic ? colors.textPrimary : ((btnLum < 135) ? RGB(250, 250, 255) : RGB(15, 15, 20));
        SetTextColor(hdcMem, tc);
        HFONT of = (HFONT)SelectObject(hdcMem, m_hFontNormal);
        RECT rt = rc;
        if (isClassic && active) OffsetRect(&rt, 1, 1);
        DrawTextW(hdcMem, txt, -1, &rt, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(hdcMem, of);
    };

    // Header buttons
    drawBtn(m_rcBtnMenu, L"▼");
    drawBtn(m_rcBtnTheme, L"");
    // Draw crisp theme icon (Sun / Moon / Half)
    if (m_rcBtnTheme.right > m_rcBtnTheme.left) {
        int cx = (m_rcBtnTheme.left + m_rcBtnTheme.right) / 2;
        int cy = (m_rcBtnTheme.top + m_rcBtnTheme.bottom) / 2;
        int r = Scaled(4);
        if (r < 3) r = 3;
        COLORREF iconCol = colors.textPrimary;
        if (!isClassic) {
            int btnLum = (GetRValue(colors.btnNormal) * 299 + GetGValue(colors.btnNormal) * 587 + GetBValue(colors.btnNormal) * 114) / 1000;
            iconCol = (btnLum < 135) ? RGB(255, 220, 120) : RGB(30, 50, 100);
        }
        HPEN hIconPen = CreatePen(PS_SOLID, 1, iconCol);
        HBRUSH hIconBrush = CreateSolidBrush(iconCol);
        HPEN oPen = (HPEN)SelectObject(hdcMem, hIconPen);
        HBRUSH oBr = (HBRUSH)SelectObject(hdcMem, hIconBrush);
        if (!hasSkin && m_settings.theme == Storage::ThemeType::ClassicAuthentic) {
            // Sun: center dot + 8 rays
            Ellipse(hdcMem, cx - r + 1, cy - r + 1, cx + r - 1, cy + r - 1);
            int rIn = r + 1;
            int rOut = r + 2;
            MoveToEx(hdcMem, cx, cy - rOut, nullptr); LineTo(hdcMem, cx, cy - rIn + 1);
            MoveToEx(hdcMem, cx, cy + rIn, nullptr); LineTo(hdcMem, cx, cy + rOut + 1);
            MoveToEx(hdcMem, cx - rOut, cy, nullptr); LineTo(hdcMem, cx - rIn + 1, cy);
            MoveToEx(hdcMem, cx + rIn, cy, nullptr); LineTo(hdcMem, cx + rOut + 1, cy);
            MoveToEx(hdcMem, cx - rOut + 1, cy - rOut + 1, nullptr); LineTo(hdcMem, cx - rIn + 1, cy - rIn + 1);
            MoveToEx(hdcMem, cx + rIn, cy - rIn, nullptr); LineTo(hdcMem, cx + rOut, cy - rOut);
            MoveToEx(hdcMem, cx - rOut + 1, cy + rOut - 1, nullptr); LineTo(hdcMem, cx - rIn + 1, cy + rIn - 1);
            MoveToEx(hdcMem, cx + rIn, cy + rIn, nullptr); LineTo(hdcMem, cx + rOut, cy + rOut);
        } else if (!hasSkin && m_settings.theme == Storage::ThemeType::DarkEngineering) {
            // Crescent moon
            Ellipse(hdcMem, cx - r, cy - r, cx + r, cy + r);
            HBRUSH hCut = CreateSolidBrush(colors.btnNormal);
            HPEN hCutPen = CreatePen(PS_SOLID, 1, colors.btnNormal);
            SelectObject(hdcMem, hCut);
            SelectObject(hdcMem, hCutPen);
            int off = r / 2;
            if (off < 2) off = 2;
            Ellipse(hdcMem, cx - r + off, cy - r - 1, cx + r + off, cy + r - 1);
            SelectObject(hdcMem, hIconBrush);
            SelectObject(hdcMem, hIconPen);
            DeleteObject(hCut);
            DeleteObject(hCutPen);
        } else {
            // Half-moon / slate contrast circle
            SelectObject(hdcMem, GetStockObject(HOLLOW_BRUSH));
            Ellipse(hdcMem, cx - r, cy - r, cx + r, cy + r);
            SelectObject(hdcMem, hIconBrush);
            Pie(hdcMem, cx - r, cy - r, cx + r, cy + r, cx, cy - r, cx, cy + r);
        }
        SelectObject(hdcMem, oPen);
        SelectObject(hdcMem, oBr);
        DeleteObject(hIconPen);
        DeleteObject(hIconBrush);
    }
    {
        int memCell = m_settings.activeMemoryCell;
        bool hasMem = !m_engine.IsMemoryEmpty(memCell);
        std::wstring memTxt = (memCell == 0) ? L"M" : (L"M" + std::to_wstring(memCell));
        drawBtn(m_rcMemBadge, memTxt.c_str(), hasMem);
    }
    drawBtn(m_rcBtnHelp, L"?");
    drawBtn(m_rcBtnPin, L"^", m_settings.alwaysOnTop);
    drawBtn(m_rcBtnClose, L"✕");

    // Title (subtle panel pill behind title when a .apr skin is active so text never merges into bitmap)
    if (hasSkin) {
        HBRUSH hbT = CreateSolidBrush(colors.bgPanel);
        FillRect(hdcMem, &m_rcTitle, hbT);
        DeleteObject(hbT);
    }
    int iconSize = Scaled(16);
    if (m_hIconSm) {
        DrawIconEx(hdcMem, m_rcTitle.left + 2, m_rcTitle.top + Scaled(2), m_hIconSm, iconSize, iconSize, 0, nullptr, DI_NORMAL);
    }
    HFONT oldFont = (HFONT)SelectObject(hdcMem, m_hFontTitle);
    SetTextColor(hdcMem, colors.textAccent);
    const wchar_t* titleStr = I18n::Tr(L"Инженерный калькулятор", L"Engineering Calculator");
    if (m_miniBar) titleStr = I18n::Tr(L"Мини-строка — ZNumLock", L"Mini Bar — ZNumLock");
    else if (m_settings.viewMode == Storage::ViewMode::Simple) titleStr = I18n::Tr(L"Простой калькулятор", L"Simple Calculator");
    else if (m_settings.viewMode == Storage::ViewMode::Programmer) titleStr = I18n::Tr(L"Программистский", L"Programmer");
    else if (m_settings.viewMode == Storage::ViewMode::Statistical) titleStr = I18n::Tr(L"Статистический", L"Statistical");
    else if (m_settings.viewMode == Storage::ViewMode::Financial) titleStr = I18n::Tr(L"Финансовый", L"Financial");
    else if (m_settings.viewMode == Storage::ViewMode::Converter) titleStr = I18n::Tr(L"Перевод величин", L"Unit Converter");
    RECT rcTitleText = { m_rcTitle.left + iconSize + Scaled(5), m_rcTitle.top, m_rcTitle.right, m_rcTitle.bottom };
    DrawTextW(hdcMem, titleStr, -1, &rcTitleText, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    SelectObject(hdcMem, oldFont);

    // Format buttons (DEC, DEG, RES)
    std::wstring resStr = L"DEC";
    if (m_settings.resultFormat == 1) resStr = L"HEX";
    else if (m_settings.resultFormat == 2) resStr = L"BIN";
    else if (m_settings.resultFormat == 3) resStr = L"OCT";
    else if (m_settings.resultFormat == 4) resStr = L"SCI";
    else if (m_settings.resultFormat == 5) resStr = L"TIME";
    else if (m_settings.resultFormat == 6) resStr = L"ROM";

    static const wchar_t* inputBaseStrs[] = { L"DEC", L"HEX", L"BIN", L"OCT" };
    int ib = (m_settings.inputBase >= 0 && m_settings.inputBase <= 3) ? m_settings.inputBase : 0;
    const wchar_t* expStr = inputBaseStrs[ib];

    if (!m_miniBar) {
        if (m_settings.viewMode != Storage::ViewMode::Simple) {
            std::wstring trigStr = (m_settings.trigMode == 0) ? L"DEG" : ((m_settings.trigMode == 1) ? L"RAD" : L"GRAD");
            drawBtn(m_rcExpFormat, expStr);
            drawBtn(m_rcTrigFormat, trigStr.c_str());
            drawBtn(m_rcResFormat, resStr.c_str());
        } else {
            drawBtn(m_rcExpFormat, expStr);
            drawBtn(m_rcResFormat, resStr.c_str());
        }
    }

    // Live preview strip below edit control
    if (m_rcPreview.bottom > m_rcPreview.top) {
        std::wstring expr = GetEditText();
        std::wstring previewTxt;
        COLORREF previewColor = colors.textAccent;
        if (!expr.empty() && !m_currentResultStr.empty()) {
            if (hasSkin) {
                HBRUSH hbPr = CreateSolidBrush(colors.bgPanel);
                FillRect(hdcMem, &m_rcPreview, hbPr);
                DeleteObject(hbPr);
            }
            if (m_lastValue.IsError()) {
                previewTxt = m_currentResultStr;
                previewColor = hasSkin && m_skinLoader.GetData().isDarkSkin ? RGB(255, 110, 110) : RGB(200, 40, 40);
            } else {
                previewTxt = L"= " + m_currentResultStr;
            }
        }
        HFONT oldPrevFont = (HFONT)SelectObject(hdcMem, m_hFontSmall);
        SetTextColor(hdcMem, previewColor);
        DrawTextW(hdcMem, previewTxt.c_str(), -1, &m_rcPreview, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        SelectObject(hdcMem, oldPrevFont);
    }

    // Live programmer multi-base strip
    if (m_rcProgStrip.bottom > m_rcProgStrip.top) {
        HBRUSH hbP = CreateSolidBrush(colors.bgPanel);
        FillRect(hdcMem, &m_rcProgStrip, hbP);
        DeleteObject(hbP);
        std::wstring progLine = L"HEX: " + m_lastValue.FormatHex() +
                                L"  |  DEC: " + m_lastValue.FormatDec(0, false) +
                                L"  |  OCT: " + m_lastValue.FormatOct() +
                                L"  |  BIN: " + m_lastValue.FormatBin();
        HFONT oldPF = (HFONT)SelectObject(hdcMem, m_hFontSmall);
        int plLum = (GetRValue(colors.bgPanel) * 299 + GetGValue(colors.bgPanel) * 587 + GetBValue(colors.bgPanel) * 114) / 1000;
        SetTextColor(hdcMem, (plLum < 135) ? RGB(248, 248, 252) : RGB(15, 15, 20));
        RECT rcPT = m_rcProgStrip;
        rcPT.left += Scaled(4);
        rcPT.right -= Scaled(4);
        DrawTextW(hdcMem, progLine.c_str(), -1, &rcPT, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        SelectObject(hdcMem, oldPF);
    }

    // Keypad controls
    if (!m_miniBar) {
        m_keypad.Draw(hdcMem, colors, m_hFontNormal, m_inv, m_hyp, 
                      m_settings.autoInsert, m_settings.autoCopyClipboard, m_settings.autoExecute);

        // Bottom pinned favorite formulas bar
        if (m_rcFavMenuBtn.right > m_rcFavMenuBtn.left) {
            // Draw crisp separator line above favorites bar
            int sepY = m_rcFavMenuBtn.top - Scaled(4);
            HPEN hSep = CreatePen(PS_SOLID, 1, colors.border);
            HPEN oSep = (HPEN)SelectObject(hdcMem, hSep);
            MoveToEx(hdcMem, m_rcFavMenuBtn.left, sepY, nullptr);
            LineTo(hdcMem, width - m_rcFavMenuBtn.left, sepY);
            SelectObject(hdcMem, oSep);
            DeleteObject(hSep);

            auto drawFavBtn = [&](const RECT& rc, const wchar_t* txt, bool hovered, bool pressed, int iconKind) {
                COLORREF bg = pressed ? colors.btnPress : (hovered ? colors.btnHover : colors.btnFunction);
                if (iconKind == 2 && m_favEditMode) {
                    bg = isClassic ? RGB(255, 224, 185) : RGB(145, 70, 50);
                } else if (iconKind == 0 && m_favEditMode && hovered) {
                    bg = isClassic ? RGB(255, 215, 215) : RGB(130, 55, 55);
                }
                if (isClassic) {
                    HBRUSH hb = CreateSolidBrush(bg);
                    FillRect(hdcMem, &rc, hb);
                    DeleteObject(hb);
                    UINT edge = (pressed || (iconKind == 2 && m_favEditMode))
                        ? (BDR_SUNKENINNER | BDR_SUNKENOUTER)
                        : (BDR_RAISEDINNER | BDR_RAISEDOUTER);
                    RECT rCopy = rc;
                    DrawEdge(hdcMem, &rCopy, edge, BF_RECT);
                } else {
                    HBRUSH hb = CreateSolidBrush(bg);
                    HPEN hp = CreatePen(PS_SOLID, 1, (iconKind == 2 && m_favEditMode) ? RGB(240, 140, 90) : colors.border);
                    HBRUSH ob = (HBRUSH)SelectObject(hdcMem, hb);
                    HPEN op = (HPEN)SelectObject(hdcMem, hp);
                    RoundRect(hdcMem, rc.left, rc.top, rc.right, rc.bottom, 3, 3);
                    SelectObject(hdcMem, ob);
                    SelectObject(hdcMem, op);
                    DeleteObject(hb);
                    DeleteObject(hp);
                }
                if (iconKind == 1) {
                    // Draw crisp 5-point star icon via GDI polygon
                    int cx = (rc.left + rc.right) / 2 + (isClassic && pressed ? 1 : 0);
                    int cy = (rc.top + rc.bottom) / 2 + (isClassic && pressed ? 1 : 0);
                    double rOut = Scaled(6);
                    if (rOut < 5) rOut = 5;
                    double rIn = rOut * 0.45;
                    POINT pts[10];
                    for (int k = 0; k < 10; ++k) {
                        double ang = -3.14159265358979323846 / 2.0 + k * 3.14159265358979323846 / 5.0;
                        double rad = (k % 2 == 0) ? rOut : rIn;
                        pts[k].x = cx + static_cast<int>(std::round(rad * std::cos(ang)));
                        pts[k].y = cy + static_cast<int>(std::round(rad * std::sin(ang)));
                    }
                    COLORREF starCol = isClassic ? RGB(200, 140, 0) : RGB(255, 204, 64);
                    HBRUSH hs = CreateSolidBrush(starCol);
                    HPEN hsp = CreatePen(PS_SOLID, 1, isClassic ? RGB(150, 95, 0) : RGB(220, 165, 30));
                    HBRUSH ohs = (HBRUSH)SelectObject(hdcMem, hs);
                    HPEN ohsp = (HPEN)SelectObject(hdcMem, hsp);
                    Polygon(hdcMem, pts, 10);
                    SelectObject(hdcMem, ohs);
                    SelectObject(hdcMem, ohsp);
                    DeleteObject(hs);
                    DeleteObject(hsp);
                } else if (iconKind == 2) {
                    // Draw crisp GDI pencil icon (or checkmark when edit mode active)
                    int cx = (rc.left + rc.right) / 2 + (isClassic && (pressed || m_favEditMode) ? 1 : 0);
                    int cy = (rc.top + rc.bottom) / 2 + (isClassic && (pressed || m_favEditMode) ? 1 : 0);
                    int btnLum = (GetRValue(bg) * 299 + GetGValue(bg) * 587 + GetBValue(bg) * 114) / 1000;
                    COLORREF pCol = m_favEditMode
                        ? (isClassic ? RGB(180, 45, 20) : RGB(255, 225, 190))
                        : (isClassic ? RGB(55, 65, 85) : ((btnLum < 135) ? RGB(230, 235, 245) : RGB(40, 45, 60)));
                    HPEN hp = CreatePen(PS_SOLID, 2, pCol);
                    HPEN op = (HPEN)SelectObject(hdcMem, hp);
                    int d = Scaled(4);
                    if (d < 3) d = 3;
                    if (m_favEditMode) {
                        // Crisp checkmark to finish editing
                        MoveToEx(hdcMem, cx - d, cy, nullptr);
                        LineTo(hdcMem, cx - 1, cy + d - 1);
                        LineTo(hdcMem, cx + d + 1, cy - d + 1);
                    } else {
                        // Diagonal pencil body + tip dot
                        MoveToEx(hdcMem, cx - d + 1, cy + d - 1, nullptr);
                        LineTo(hdcMem, cx + d, cy - d);
                        SelectObject(hdcMem, op);
                        DeleteObject(hp);
                        hp = CreatePen(PS_SOLID, 1, pCol);
                        op = (HPEN)SelectObject(hdcMem, hp);
                        MoveToEx(hdcMem, cx - d, cy + d, nullptr);
                        LineTo(hdcMem, cx - d + 2, cy + d - 1);
                    }
                    SelectObject(hdcMem, op);
                    DeleteObject(hp);
                } else {
                    int btnLum = (GetRValue(bg) * 299 + GetGValue(bg) * 587 + GetBValue(bg) * 114) / 1000;
                    COLORREF tc = isClassic ? colors.textPrimary : ((btnLum < 135) ? RGB(248, 248, 252) : RGB(15, 15, 20));
                    SetTextColor(hdcMem, tc);
                    HFONT of = (HFONT)SelectObject(hdcMem, m_hFontSmall);
                    RECT rt = rc;
                    rt.left += Scaled(2);
                    rt.right -= m_favEditMode ? Scaled(12) : Scaled(2);
                    if (isClassic && pressed) OffsetRect(&rt, 1, 1);
                    DrawTextW(hdcMem, txt, -1, &rt, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                    SelectObject(hdcMem, of);

                    // Draw tiny red 'x' badge in edit mode
                    if (m_favEditMode) {
                        int xr = rc.right - Scaled(7);
                        int yr = (rc.top + rc.bottom) / 2;
                        int xs = Scaled(2);
                        if (xs < 2) xs = 2;
                        HPEN hx = CreatePen(PS_SOLID, 2, (btnLum < 135) ? RGB(255, 120, 120) : RGB(200, 40, 40));
                        HPEN ohx = (HPEN)SelectObject(hdcMem, hx);
                        MoveToEx(hdcMem, xr - xs, yr - xs, nullptr); LineTo(hdcMem, xr + xs + 1, yr + xs + 1);
                        MoveToEx(hdcMem, xr + xs, yr - xs, nullptr); LineTo(hdcMem, xr - xs - 1, yr + xs + 1);
                        SelectObject(hdcMem, ohx);
                        DeleteObject(hx);
                    }
                }
            };

            drawFavBtn(m_rcFavMenuBtn, L"", m_hoverFavIdx == -2, m_pressFavIdx == -2, 1);
            drawFavBtn(m_rcFavEditBtn, L"", m_hoverFavIdx == -3, m_pressFavIdx == -3, 2);
            int bgLum = (GetRValue(colors.bgMain) * 299 + GetGValue(colors.bgMain) * 587 + GetBValue(colors.bgMain) * 114) / 1000;
            COLORREF hintCol = (bgLum < 135) ? RGB(170, 178, 195) : RGB(100, 105, 115);
            size_t perRow = (m_settings.viewMode == Storage::ViewMode::Simple) ? 3 : 5;
            size_t maxBar = perRow * 2;
            size_t totalFav = m_settings.GetFavoriteList().size();

            if (m_favChips.empty()) {
                RECT rcHint = { m_rcFavMenuBtn.right + Scaled(6), m_rcFavMenuBtn.top, width - Scaled(8), m_rcFavEditBtn.bottom };
                SetTextColor(hdcMem, hintCol);
                HFONT of = (HFONT)SelectObject(hdcMem, m_hFontSmall);
                std::wstring hTxt = I18n::TrS(L"Нажмите ★ — до ", L"Click ★ — up to ") + std::to_wstring(maxBar) +
                                    I18n::TrS(L" избранных формул на панели", L" favorite formulas on bar");
                DrawTextW(hdcMem, hTxt.c_str(), -1, &rcHint, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                SelectObject(hdcMem, of);
            } else {
                for (size_t i = 0; i < m_favChips.size(); ++i) {
                    drawFavBtn(m_favChips[i].rect, m_favChips[i].name.c_str(),
                               m_hoverFavIdx == static_cast<int>(i),
                               m_pressFavIdx == static_cast<int>(i), 0);
                }
                // Show subtle capacity hint in the empty second row when <= perRow formulas are pinned
                if (m_favChips.size() <= perRow) {
                    RECT rcHint2 = { m_rcFavEditBtn.right + Scaled(6), m_rcFavEditBtn.top, width - Scaled(8), m_rcFavEditBtn.bottom };
                    SetTextColor(hdcMem, hintCol);
                    HFONT of = (HFONT)SelectObject(hdcMem, m_hFontSmall);
                    std::wstring h2 = I18n::TrS(L"Закреплено: ", L"Pinned: ") + std::to_wstring(totalFav) +
                                      L" / " + std::to_wstring(maxBar) +
                                      I18n::TrS(L" (до ", L" (up to ") + std::to_wstring(maxBar) +
                                      I18n::TrS(L" отображается здесь — ★ меню)", L" shown here — ★ menu)");
                    DrawTextW(hdcMem, h2.c_str(), -1, &rcHint2, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                    SelectObject(hdcMem, of);
                }
            }
        }
    }

    // Blit to screen
    BitBlt(hdc, 0, 0, width, height, hdcMem, 0, 0, SRCCOPY);

    SelectObject(hdcMem, hbmOld);
    DeleteObject(hbmMem);
    DeleteDC(hdcMem);
}

LRESULT MainWindow::HandleMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_DPICHANGED: {
            RECT* const prcNew = reinterpret_cast<RECT*>(lParam);
            SetWindowPos(hWnd,
                         nullptr,
                         prcNew->left,
                         prcNew->top,
                         prcNew->right - prcNew->left,
                         prcNew->bottom - prcNew->top,
                         SWP_NOZORDER | SWP_NOACTIVATE);
            RECT rcClient;
            GetClientRect(hWnd, &rcClient);
            ApplyLayoutForClient(rcClient.right - rcClient.left,
                                 rcClient.bottom - rcClient.top,
                                 prcNew->right - prcNew->left,
                                 prcNew->bottom - prcNew->top);
            return 0;
        }

        case WM_DISPLAYCHANGE: {
            RECT rcWin;
            GetWindowRect(hWnd, &rcWin);
            int w = rcWin.right - rcWin.left;
            int h = rcWin.bottom - rcWin.top;
            int x = rcWin.left;
            int y = rcWin.top;
            EnsureWindowOnScreen(x, y, w, h);
            if (x != rcWin.left || y != rcWin.top) {
                SetWindowPos(hWnd, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            }
            return 0;
        }

        case WM_SIZE: {
            if (wParam != SIZE_MINIMIZED) {
                int clientW = LOWORD(lParam);
                int clientH = HIWORD(lParam);
                if (clientW > 0 && clientH > 0) {
                    RECT rcWin;
                    GetWindowRect(hWnd, &rcWin);
                    ApplyLayoutForClient(clientW, clientH, rcWin.right - rcWin.left, rcWin.bottom - rcWin.top);
                }
            }
            return 0;
        }

        case WM_MOVE: {
            HideAutoComplete();
            if (!IsIconic(hWnd)) {
                RECT rcWin;
                GetWindowRect(hWnd, &rcWin);
                m_settings.windowX = rcWin.left;
                m_settings.windowY = rcWin.top;
            }
            return 0;
        }

        case WM_HOTKEY:
            if (static_cast<UINT>(wParam) == Platform::KeyboardHook::GetPasteAnsHotkeyId()) {
                PasteLastAnswerToTarget();
            } else if (static_cast<UINT>(wParam) == Platform::KeyboardHook::GetCalcSelHotkeyId()) {
                CalculateSelectedText();
            } else if (static_cast<UINT>(wParam) == Platform::KeyboardHook::GetMiniBarHotkeyId()) {
                ToggleMiniBar();
            } else {
                OnHotkeyTriggered();
            }
            return 0;

        case WM_APP_HOTKEY:
            OnHotkeyTriggered();
            return 0;

        case WM_APP_PASTE_ANS:
            PasteLastAnswerToTarget();
            return 0;

        case WM_APP_CALC_SELECTION:
            CalculateSelectedText();
            return 0;

        case WM_APP_MINI_BAR:
            ToggleMiniBar();
            return 0;

        case WM_APP_SHOW:
            ShowCalculator();
            return 0;

        case WM_COMMAND: {
            int wmId = LOWORD(wParam);
            int wmEvent = HIWORD(wParam);

            if (wmId == Platform::TrayIcon::ID_TRAY_SHOW) {
                ToggleVisibility();
                return 0;
            } else if (wmId == Platform::TrayIcon::ID_TRAY_FUNCS) {
                ShowFuncsDialog();
                return 0;
            } else if (wmId == Platform::TrayIcon::ID_TRAY_NOTEPAD) {
                ShowNotepadDialog();
                return 0;
            } else if (wmId == Platform::TrayIcon::ID_TRAY_HISTORY) {
                ShowHistoryDialog();
                return 0;
            } else if (wmId == Platform::TrayIcon::ID_TRAY_SAVE_HIST) {
                ExportHistoryToFile();
                return 0;
            } else if (wmId == Platform::TrayIcon::ID_TRAY_CLEAR_HIST) {
                ClearHistory();
                return 0;
            } else if (wmId == Platform::TrayIcon::ID_TRAY_SETTINGS) {
                SettingsDialog::Show(m_hWnd, m_settings, [this](const Storage::Settings& s) {
                    this->ApplySettings(s);
                });
                return 0;
            } else if (wmId == Platform::TrayIcon::ID_TRAY_EXIT) {
                DestroyWindow(m_hWnd);
                return 0;
            }

            if (m_hAutoComplete && (HWND)lParam == m_hAutoComplete && wmEvent == LBN_DBLCLK) {
                AcceptAutoComplete();
                return 0;
            }

            if (wmId == 101 && wmEvent == EN_CHANGE) {
                if (!m_navigatingHistory) {
                    m_history.ResetNavigation();
                }
                EvaluateExpression(false);
                if (!m_navigatingHistory && !m_acUpdating) {
                    UpdateAutoComplete(false);
                }
            }
            return 0;
        }

        case WM_NOTIFY: {
            NMHDR* pNm = (NMHDR*)lParam;
            if (pNm) {
                if (pNm->code == TTN_GETDISPINFOW || pNm->code == TTN_NEEDTEXTW) {
                    NMTTDISPINFOW* pDisp = (NMTTDISPINFOW*)lParam;
                    std::wstring tip = GetTooltipForId(pDisp->hdr.idFrom);
                    if (!tip.empty()) {
                        static wchar_t szTipBuf[1024];
                        wcsncpy_s(szTipBuf, tip.c_str(), _TRUNCATE);
                        pDisp->lpszText = szTipBuf;
                        pDisp->hinst = nullptr;
                    }
                    return 0;
                } else if (pNm->code == TTN_GETDISPINFOA || pNm->code == TTN_NEEDTEXTA) {
                    NMTTDISPINFOA* pDispA = (NMTTDISPINFOA*)lParam;
                    std::wstring tip = GetTooltipForId(pDispA->hdr.idFrom);
                    if (!tip.empty()) {
                        static char szTipBufA[1024];
                        WideCharToMultiByte(CP_ACP, 0, tip.c_str(), -1, szTipBufA, sizeof(szTipBufA), nullptr, nullptr);
                        pDispA->lpszText = szTipBufA;
                        pDispA->hinst = nullptr;
                    }
                    return 0;
                }
            }
            break;
        }

        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORSTATIC: {
            HWND hCtl = (HWND)lParam;
            HDC hdcCtl = (HDC)wParam;
            ThemeColors colors = Theme::GetColors(m_settings.theme);

            if (hCtl == m_hEdit) {
                COLORREF fg = m_skinLoader.IsActive() ? m_skinLoader.GetData().editText : colors.textPrimary;
                COLORREF bg = m_skinLoader.IsActive() ? m_skinLoader.GetData().editBg : colors.bgEdit;
                SetTextColor(hdcCtl, fg);
                SetBkColor(hdcCtl, bg);
                if (!m_hEditBrush) {
                    m_hEditBrush = CreateSolidBrush(bg);
                }
                return (LRESULT)m_hEditBrush;
            } else if (hCtl == m_hHistory) {
                COLORREF fg = m_skinLoader.IsActive() ? m_skinLoader.GetData().historyText : colors.textPrimary;
                COLORREF bg = m_skinLoader.IsActive() ? m_skinLoader.GetData().historyBg : colors.bgEdit;
                SetTextColor(hdcCtl, fg);
                SetBkColor(hdcCtl, bg);
                if (!m_hHistoryBrush) {
                    m_hHistoryBrush = CreateSolidBrush(bg);
                }
                return (LRESULT)m_hHistoryBrush;
            }
            break;
        }

        case WM_NCHITTEST: {
            LRESULT hit = DefWindowProcW(hWnd, msg, wParam, lParam);
            if (hit == HTCLIENT) {
                POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
                ScreenToClient(hWnd, &pt);
                // Title area dragging
                if (pt.y <= Scaled(28)) {
                    if (!PtInRect(&m_rcBtnMenu, pt) && !PtInRect(&m_rcBtnTheme, pt) && !PtInRect(&m_rcMemBadge, pt) &&
                        !PtInRect(&m_rcBtnHelp, pt) && !PtInRect(&m_rcBtnPin, pt) && !PtInRect(&m_rcBtnClose, pt)) {
                        return HTCAPTION;
                    }
                }
            }
            return hit;
        }

        case WM_LBUTTONDOWN: {
            int x = GET_X_LPARAM(lParam);
            int y = GET_Y_LPARAM(lParam);
            POINT pt = { x, y };

            if (PtInRect(&m_rcBtnMenu, pt)) {
                ShowMainMenu();
                return 0;
            } else if (PtInRect(&m_rcBtnTheme, pt)) {
                CycleTheme();
                return 0;
            } else if (PtInRect(&m_rcMemBadge, pt)) {
                ShowMemoryMenu();
                return 0;
            } else if (PtInRect(&m_rcBtnHelp, pt)) {
                ShowFuncsDialog();
                return 0;
            } else if (PtInRect(&m_rcBtnPin, pt)) {
                m_settings.alwaysOnTop = !m_settings.alwaysOnTop;
                m_settings.Save(Storage::Settings::GetDefaultIniPath());
                SetWindowPos(m_hWnd, m_settings.alwaysOnTop ? HWND_TOPMOST : HWND_NOTOPMOST, 
                             0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
                InvalidateRect(m_hWnd, nullptr, FALSE);
                return 0;
            } else if (PtInRect(&m_rcBtnClose, pt)) {
                HideCalculator();
                return 0;
            } else if (m_miniBar) {
                return 0;
            } else if (PtInRect(&m_rcFavMenuBtn, pt)) {
                m_pressFavIdx = -2;
                InvalidateRect(m_hWnd, &m_rcFavMenuBtn, FALSE);
                ShowFavoritesMenu();
                m_pressFavIdx = -1;
                InvalidateRect(m_hWnd, &m_rcFavMenuBtn, FALSE);
                return 0;
            } else if (PtInRect(&m_rcFavEditBtn, pt)) {
                m_favEditMode = !m_favEditMode;
                UpdateToolTips();
                InvalidateRect(m_hWnd, nullptr, FALSE);
                return 0;
            } else if (PtInRect(&m_rcExpFormat, pt)) {
                CycleExpFormat();
                return 0;
            } else if (PtInRect(&m_rcTrigFormat, pt)) {
                CycleTrigFormat();
                return 0;
            } else if (PtInRect(&m_rcResFormat, pt)) {
                CycleResFormat();
                return 0;
            }

            const auto* btn = m_keypad.HitTest(x, y);
            if (btn) {
                m_keypad.SetPressed(btn->id);
                InvalidateRect(m_hWnd, nullptr, FALSE);

                if (btn->tag == 4) {
                    ExecuteCommand(btn->actionText);
                } else if (btn->tag == 0) {
                    std::wstring disp = m_keypad.GetDisplayCaption(*btn, m_inv, m_hyp);
                    std::wstring clean;
                    for (wchar_t ch : disp) if (ch != L'&') clean += ch;
                    InsertTextToEdit(clean);
                } else if (btn->tag == 1) {
                    std::wstring fn = btn->actionText;
                    if (m_inv && !btn->invCaption.empty()) {
                        fn = btn->invCaption;
                        for (auto it = fn.begin(); it != fn.end(); ) { if (*it == L'&') it = fn.erase(it); else ++it; }
                    }
                    if (m_hyp && !btn->hypCaption.empty()) {
                        fn = btn->hypCaption;
                        for (auto it = fn.begin(); it != fn.end(); ) { if (*it == L'&') it = fn.erase(it); else ++it; }
                    }

                    if (m_settings.autoExecute) {
                        std::wstring cur = GetEditText();
                        if (cur.empty()) cur = L"0";
                        SetEditText(fn + L"(" + cur + L")");
                        EvaluateExpression(true);
                    } else {
                        InsertTextToEdit(fn + L"(");
                    }
                } else if (btn->tag == 2) {
                    InsertTextToEdit(btn->actionText);
                    if (m_settings.autoExecute) EvaluateExpression(true);
                } else if (btn->tag == 3 || btn->tag == 5) {
                    InsertTextToEdit(btn->actionText);
                }
                return 0;
            }

            // Check bottom favorite formula chips
            for (size_t i = 0; i < m_favChips.size(); ++i) {
                if (PtInRect(&m_favChips[i].rect, pt)) {
                    if (m_favEditMode) {
                        std::wstring removeName = m_favChips[i].name;
                        m_settings.ToggleFavoriteFunc(removeName);
                        m_settings.Save(Storage::Settings::GetDefaultIniPath());
                        RECT rcC;
                        GetClientRect(m_hWnd, &rcC);
                        UpdateFavBarLayout(rcC.right - rcC.left, rcC.bottom - rcC.top);
                        if (m_favChips.empty()) m_favEditMode = false;
                        m_hoverFavIdx = -1;
                        m_pressFavIdx = -1;
                        UpdateToolTips();
                        InvalidateRect(m_hWnd, nullptr, FALSE);
                        return 0;
                    }
                    m_pressFavIdx = static_cast<int>(i);
                    InvalidateRect(m_hWnd, &m_favChips[i].rect, FALSE);
                    InsertFavoriteFunc(m_favChips[i].name);
                    return 0;
                }
            }
            return 0;
        }

        case WM_LBUTTONUP:
            m_keypad.SetPressed(-1);
            m_pressFavIdx = -1;
            InvalidateRect(m_hWnd, nullptr, FALSE);
            return 0;

        case WM_RBUTTONUP: {
            POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
            if (!m_miniBar) {
                for (size_t i = 0; i < m_favChips.size(); ++i) {
                    if (PtInRect(&m_favChips[i].rect, pt)) {
                        std::wstring fnName = m_favChips[i].name;
                        HMENU hPop = CreatePopupMenu();
                        AppendMenuW(hPop, MF_STRING, 1, (I18n::TrS(L"Вставить ", L"Insert ") + fnName + L"(").c_str());
                        AppendMenuW(hPop, MF_STRING, 2, I18n::Tr(L"✕ Убрать с панели (из избранного)", L"✕ Remove from favorites bar"));
                        AppendMenuW(hPop, MF_SEPARATOR, 0, nullptr);
                        AppendMenuW(hPop, MF_STRING | (m_favEditMode ? MF_CHECKED : 0), 3, I18n::Tr(L"Режим удаления (кнопка ✎)", L"Remove mode (✎ button)"));
                        AppendMenuW(hPop, MF_STRING, 4, I18n::Tr(L"Открыть библиотеку функций...", L"Open Function Library..."));
                        POINT scr = pt;
                        ClientToScreen(m_hWnd, &scr);
                        SetForegroundWindow(m_hWnd);
                        int cmd = TrackPopupMenu(hPop, TPM_RETURNCMD | TPM_RIGHTBUTTON, scr.x, scr.y, 0, m_hWnd, nullptr);
                        DestroyMenu(hPop);
                        if (cmd == 1) {
                            InsertFavoriteFunc(fnName);
                        } else if (cmd == 2) {
                            m_settings.ToggleFavoriteFunc(fnName);
                            m_settings.Save(Storage::Settings::GetDefaultIniPath());
                            RECT rcC;
                            GetClientRect(m_hWnd, &rcC);
                            UpdateFavBarLayout(rcC.right - rcC.left, rcC.bottom - rcC.top);
                            if (m_favChips.empty()) m_favEditMode = false;
                            UpdateToolTips();
                            InvalidateRect(m_hWnd, nullptr, FALSE);
                        } else if (cmd == 3) {
                            m_favEditMode = !m_favEditMode;
                            UpdateToolTips();
                            InvalidateRect(m_hWnd, nullptr, FALSE);
                        } else if (cmd == 4) {
                            ShowFuncsDialog();
                        }
                        return 0;
                    }
                }
            }
            ShowMainMenu();
            return 0;
        }

        case WM_MOUSEMOVE: {
            if (m_miniBar) return 0;
            int x = GET_X_LPARAM(lParam);
            int y = GET_Y_LPARAM(lParam);
            POINT pt = { x, y };
            const auto* btn = m_keypad.HitTest(x, y);
            int hoverId = btn ? btn->id : -1;
            int hoverFav = -1;
            if (PtInRect(&m_rcFavMenuBtn, pt)) hoverFav = -2;
            else if (PtInRect(&m_rcFavEditBtn, pt)) hoverFav = -3;
            else {
                for (size_t i = 0; i < m_favChips.size(); ++i) {
                    if (PtInRect(&m_favChips[i].rect, pt)) { hoverFav = static_cast<int>(i); break; }
                }
            }
            if (m_keypad.GetHover() != hoverId || m_hoverFavIdx != hoverFav) {
                m_keypad.SetHover(hoverId);
                m_hoverFavIdx = hoverFav;
                InvalidateRect(m_hWnd, nullptr, FALSE);
            }

            if (!m_trackingMouse) {
                TRACKMOUSEEVENT tme = { sizeof(TRACKMOUSEEVENT), TME_LEAVE, m_hWnd, 0 };
                TrackMouseEvent(&tme);
                m_trackingMouse = true;
            }
            return 0;
        }

        case WM_MOUSELEAVE:
            m_trackingMouse = false;
            m_keypad.SetHover(-1);
            m_hoverFavIdx = -1;
            m_pressFavIdx = -1;
            InvalidateRect(m_hWnd, nullptr, FALSE);
            return 0;

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);
            OnPaint(hdc);
            EndPaint(hWnd, &ps);
            return 0;
        }

        case WM_APP_UPDATE_FOUND: {
            m_updateChecking = false;
            bool manual = (wParam != 0);
            auto* info = reinterpret_cast<Platform::UpdateInfo*>(lParam);
            if (!info) return 0;
            if (info->success) {
                m_settings.lastUpdateCheck = Platform::Updater::CurrentUnixSeconds();
                m_settings.Save(Storage::Settings::GetDefaultIniPath());
                if (info->updateAvailable) {
                    if (!manual && !m_settings.skippedUpdateVersion.empty() &&
                        m_settings.skippedUpdateVersion == info->latestVersion) {
                        delete info;
                        return 0;
                    }
                    UpdateDialogResult res = UpdateDialog::Show(m_hWnd, *info, !manual);
                    if (res == UpdateDialogResult::SkipVersion) {
                        m_settings.skippedUpdateVersion = info->latestVersion;
                        m_settings.Save(Storage::Settings::GetDefaultIniPath());
                    } else if (res == UpdateDialogResult::RestartToUpdate) {
                        delete info;
                        DestroyWindow(m_hWnd);
                        return 0;
                    }
                } else if (manual) {
                    std::wstring msg = I18n::TrS(L"У вас установлена последняя версия: v", L"You are running the latest version: v") +
                                       info->currentVersion;
                    MessageBoxW(m_hWnd, msg.c_str(), I18n::Tr(L"Обновления", L"Updates"), MB_OK | MB_ICONINFORMATION);
                }
            } else if (manual) {
                MessageBoxW(m_hWnd, info->errorMessage.c_str(),
                            I18n::Tr(L"Проверка обновлений", L"Update Check"), MB_OK | MB_ICONWARNING);
            }
            delete info;
            return 0;
        }

        case Platform::TrayIcon::WM_TRAYICON:
            if (lParam == WM_LBUTTONUP) {
                ToggleVisibility();
            } else if (lParam == WM_RBUTTONUP) {
                m_tray.ShowContextMenu(m_hWnd);
            }
            return 0;

        case WM_CLOSE:
            HideCalculator();
            return 0;

        case WM_DESTROY:
            m_settings.Save(Storage::Settings::GetDefaultIniPath());
            m_tray.Remove();
            Platform::KeyboardHook::Instance().Uninstall();
            PostQuitMessage(0);
            return 0;

        default:
            break;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

LRESULT CALLBACK MainWindow::WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    MainWindow* pThis = nullptr;
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        pThis = reinterpret_cast<MainWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(hWnd, GWLP_USERDATA, (LONG_PTR)pThis);
    } else {
        pThis = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));
    }

    if (pThis) {
        return pThis->HandleMessage(hWnd, msg, wParam, lParam);
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

LRESULT CALLBACK MainWindow::EditSubclassProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* pThis = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));

    if (msg == WM_KEYDOWN) {
        bool acVisible = (pThis && pThis->m_hAutoComplete && IsWindowVisible(pThis->m_hAutoComplete));
        if (wParam == VK_SPACE && (GetKeyState(VK_CONTROL) & 0x8000)) {
            if (pThis) pThis->UpdateAutoComplete(true);
            return 0;
        }
        if (acVisible) {
            if (wParam == VK_DOWN) {
                int cur = (int)SendMessageW(pThis->m_hAutoComplete, LB_GETCURSEL, 0, 0);
                int cnt = (int)SendMessageW(pThis->m_hAutoComplete, LB_GETCOUNT, 0, 0);
                if (cur + 1 < cnt) SendMessageW(pThis->m_hAutoComplete, LB_SETCURSEL, cur + 1, 0);
                return 0;
            } else if (wParam == VK_UP) {
                int cur = (int)SendMessageW(pThis->m_hAutoComplete, LB_GETCURSEL, 0, 0);
                if (cur > 0) SendMessageW(pThis->m_hAutoComplete, LB_SETCURSEL, cur - 1, 0);
                return 0;
            } else if (wParam == VK_TAB) {
                pThis->AcceptAutoComplete();
                return 0;
            } else if (wParam == VK_ESCAPE) {
                pThis->HideAutoComplete();
                return 0;
            }
        }
        if (wParam == VK_RETURN) {
            if (acVisible) {
                pThis->AcceptAutoComplete();
                return 0;
            }
            if (pThis) pThis->EvaluateExpression(true);
            return 0;
        } else if (wParam == VK_ESCAPE) {
            if (pThis) pThis->SetEditText(L"");
            return 0;
        } else if (wParam == VK_UP) {
            if (pThis) {
                std::wstring expr;
                if (pThis->m_history.NavigateUp(expr)) {
                    pThis->m_navigatingHistory = true;
                    pThis->SetEditText(expr);
                    pThis->m_navigatingHistory = false;
                }
            }
            return 0;
        } else if (wParam == VK_DOWN) {
            if (pThis) {
                std::wstring expr;
                if (pThis->m_history.NavigateDown(expr)) {
                    pThis->m_navigatingHistory = true;
                    pThis->SetEditText(expr);
                    pThis->m_navigatingHistory = false;
                }
            }
            return 0;
        }
    } else if (msg == WM_CHAR) {
        if (wParam == VK_RETURN || wParam == VK_ESCAPE || wParam == VK_TAB) {
            return 0;
        }
        if (wParam == L' ' && (GetKeyState(VK_CONTROL) & 0x8000)) {
            return 0;
        }
        // Smart NumPad dot regardless of keyboard language layout
        if (pThis && pThis->m_settings.smartNumPadDot) {
            if (wParam == ',' || wParam == '.') {
                wParam = '.';
            }
        }
    } else if (msg == WM_COPY) {
        DWORD start = 0, end = 0;
        SendMessageW(hWnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
        if (pThis && start == end) {
            std::wstring text = pThis->GetEditText();
            if (!text.empty()) {
                Platform::AutoInsert::CopyToClipboard(hWnd, text);
            }
            return 0;
        }
    }

    if (msg == WM_CONTEXTMENU) {
        HMENU hMenu = CreatePopupMenu();
        AppendMenuW(hMenu, MF_STRING, 3001, I18n::Tr(L"📋 Копировать результат\tCtrl+C", L"📋 Copy result\tCtrl+C"));
        AppendMenuW(hMenu, MF_STRING, 3002, I18n::Tr(L"📋 Вставить\tCtrl+V", L"📋 Paste\tCtrl+V"));
        AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(hMenu, MF_STRING, 3003, I18n::Tr(L"🗑️ Очистить поле ввода\tEsc", L"🗑️ Clear input\tEsc"));
        AppendMenuW(hMenu, MF_STRING, 3004, I18n::Tr(L"↵ Вычислить выражение\tEnter", L"↵ Evaluate expression\tEnter"));
        AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(hMenu, MF_STRING, 3005, pThis && pThis->m_settings.autoCopyClipboard
            ? I18n::Tr(L"✓ Автобуфер (Clip) включен", L"✓ Auto-copy (Clip) enabled")
            : I18n::Tr(L"  Включить автобуфер (Clip)", L"  Enable auto-copy (Clip)"));
        AppendMenuW(hMenu, MF_STRING, 3006, pThis && pThis->m_settings.autoInsert
            ? I18n::Tr(L"✓ Автовставка (Ins) включена", L"✓ Auto-insert (Ins) enabled")
            : I18n::Tr(L"  Включить автовставку (Ins)", L"  Enable auto-insert (Ins)"));
        if (pThis) {
            AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
            HMENU hOfficeSub = pThis->BuildOfficeSubmenu();
            AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hOfficeSub, I18n::Tr(L"Excel / Docs / НДС", L"Excel / Docs / VAT"));
        }

        POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        if (pt.x == -1 && pt.y == -1) GetCursorPos(&pt);
        SetForegroundWindow(hWnd);
        int cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hWnd, nullptr);
        DestroyMenu(hMenu);

        if (cmd == 3001) {
            DWORD start = 0, end = 0;
            SendMessageW(hWnd, EM_GETSEL, (WPARAM)&start, (LPARAM)&end);
            if (start == end) {
                SendMessageW(hWnd, EM_SETSEL, 0, -1);
            }
            SendMessageW(hWnd, WM_COPY, 0, 0);
        } else if (cmd == 3002) {
            SendMessageW(hWnd, WM_PASTE, 0, 0);
        } else if (cmd == 3003) {
            if (pThis) pThis->SetEditText(L"");
        } else if (cmd == 3004) {
            if (pThis) pThis->EvaluateExpression(true);
        } else if (cmd == 3005) {
            if (pThis) pThis->ExecuteCommand(L"CMD_ACLIP");
        } else if (cmd == 3006) {
            if (pThis) pThis->ExecuteCommand(L"CMD_AINSERT");
        } else if (cmd >= 5000 && cmd <= 5099 && pThis) {
            pThis->HandleOfficeCommand(cmd);
        }
        return 0;
    }

    if (pThis && pThis->m_pOrigEditProc) {
        return CallWindowProcW(pThis->m_pOrigEditProc, hWnd, msg, wParam, lParam);
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

LRESULT CALLBACK MainWindow::HistorySubclassProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* pThis = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));

    if (msg == WM_CONTEXTMENU) {
        HMENU hMenu = CreatePopupMenu();
        AppendMenuW(hMenu, MF_STRING, 2001, I18n::Tr(L"↵ Вставить строку в поле ввода", L"↵ Insert line into input"));
        AppendMenuW(hMenu, MF_STRING, 2002, I18n::Tr(L"📋 Копировать выделенный текст", L"📋 Copy selected text"));
        AppendMenuW(hMenu, MF_STRING, 2003, I18n::Tr(L"📋 Копировать весь журнал истории", L"📋 Copy entire history"));
        AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(hMenu, MF_STRING, 2004, I18n::Tr(L"💾 Сохранить историю в файл (.txt)...", L"💾 Save history to .txt..."));
        AppendMenuW(hMenu, MF_STRING, 2005, I18n::Tr(L"🗑️ Очистить историю вычислений", L"🗑️ Clear calculation history"));
        AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(hMenu, MF_STRING, 2006, I18n::Tr(L"📜 Открыть полную историю (Менеджер)...", L"📜 Open full history (Manager)..."));

        POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        if (pt.x == -1 && pt.y == -1) GetCursorPos(&pt);
        SetForegroundWindow(hWnd);
        int cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hWnd, nullptr);
        DestroyMenu(hMenu);

        if (cmd == 2001) {
            DWORD sel = (DWORD)SendMessageW(hWnd, EM_GETSEL, 0, 0);
            int lineIdx = (int)SendMessageW(hWnd, EM_LINEFROMCHAR, (WPARAM)LOWORD(sel), 0);
            wchar_t buf[512] = {0};
            buf[0] = 510;
            int len = (int)SendMessageW(hWnd, EM_GETLINE, (WPARAM)lineIdx, (LPARAM)buf);
            if (len > 0 && pThis) {
                buf[len] = L'\0';
                std::wstring target(buf);
                size_t eqPos = target.find(L'=');
                if (eqPos != std::wstring::npos) target = target.substr(0, eqPos);
                while (!target.empty() && target.back() == L' ') target.pop_back();
                pThis->SetEditText(target);
                SetFocus(pThis->m_hEdit);
            }
        } else if (cmd == 2002) {
            SendMessageW(hWnd, WM_COPY, 0, 0);
        } else if (cmd == 2003) {
            int len = GetWindowTextLengthW(hWnd);
            if (len > 0) {
                std::wstring all(len + 1, 0);
                GetWindowTextW(hWnd, &all[0], len + 1);
                all.pop_back();
                Platform::AutoInsert::CopyToClipboard(hWnd, all);
            }
        } else if (cmd == 2004) {
            if (pThis) pThis->ExportHistoryToFile();
        } else if (cmd == 2005) {
            if (pThis) pThis->ClearHistory();
        } else if (cmd == 2006) {
            if (pThis) pThis->ShowHistoryDialog();
        }
        return 0;
    }

    if (msg == WM_LBUTTONDBLCLK) {
        // When double-clicked in history: load the clicked line expression or result into edit box
        DWORD sel = (DWORD)SendMessageW(hWnd, EM_GETSEL, 0, 0);
        int charIdx = LOWORD(sel);
        int lineIdx = (int)SendMessageW(hWnd, EM_LINEFROMCHAR, (WPARAM)charIdx, 0);

        wchar_t buf[512] = {0};
        buf[0] = 510;
        int len = (int)SendMessageW(hWnd, EM_GETLINE, (WPARAM)lineIdx, (LPARAM)buf);
        if (len > 0) {
            buf[len] = L'\0';
            std::wstring line(buf);
            // If contains '=', extract expression or result
            size_t eqPos = line.find(L'=');
            std::wstring target = line;
            if (eqPos != std::wstring::npos) {
                target = line.substr(0, eqPos);
                // trim whitespace
                while (!target.empty() && target.back() == L' ') target.pop_back();
            }
            if (pThis) {
                pThis->SetEditText(target);
                SetFocus(pThis->m_hEdit);
            }
        }
        return 0;
    }

    if (pThis && pThis->m_pOrigHistoryProc) {
        return CallWindowProcW(pThis->m_pOrigHistoryProc, hWnd, msg, wParam, lParam);
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

} // namespace UI
