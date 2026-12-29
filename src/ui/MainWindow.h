#pragma once

#include <windows.h>
#include <commctrl.h>
#include <string>
#include <vector>
#include "../core/MathEngine.h"
#include "../core/UdfEngine.h"
#include "../storage/Settings.h"
#include "../storage/History.h"
#include "../platform/TrayIcon.h"
#include "Keypad.h"
#include "SkinLoader.h"

namespace UI {

class MainWindow {
public:
    static MainWindow& Instance();

    bool Initialize(HINSTANCE hInstance, int nCmdShow);
    void Run();

    void ShowCalculator();
    void HideCalculator();
    void ToggleVisibility();

    void OnHotkeyTriggered();
    void EvaluateExpression(bool executeEnter);

    void SwitchView(Storage::ViewMode view);
    void SwitchTheme(Storage::ThemeType theme);
    void SetScale(int percent);
    void ShowMainMenu();

    int Scaled(int v) const {
        return (int)std::round(v * m_currentScale);
    }

    void ApplyLayoutForClient(int clientW, int clientH, int winW, int winH);

private:
    MainWindow();
    ~MainWindow();

    float m_currentScale = 1.25f;
    bool m_inApplyLayout = false;
    int m_lastClientW = 0;
    int m_lastClientH = 0;
    Storage::ViewMode m_lastViewMode = (Storage::ViewMode)-1;

    HINSTANCE m_hInstance = nullptr;
    HWND m_hWnd = nullptr;
    HWND m_hEdit = nullptr;
    HWND m_hHistory = nullptr;
    HWND m_hAutoComplete = nullptr;
    std::vector<std::wstring> m_acValues;
    bool m_acUpdating = false;
    WNDPROC m_pOrigEditProc = nullptr;
    WNDPROC m_pOrigHistoryProc = nullptr;

    Core::MathEngine m_engine;
    Core::UdfEngine m_udfEngine;
    Storage::Settings m_settings;
    Storage::History m_history;
    Platform::TrayIcon m_tray;
    Keypad m_keypad;
    SkinLoader m_skinLoader;
    std::vector<std::wstring> m_skinNames;

    HFONT m_hFontTitle = nullptr;
    HFONT m_hFontNormal = nullptr;
    HFONT m_hFontEdit = nullptr;
    HFONT m_hFontResult = nullptr;
    HFONT m_hFontSmall = nullptr;
    HFONT m_hFontHistory = nullptr;
    HBRUSH m_hEditBrush = nullptr;
    HBRUSH m_hHistoryBrush = nullptr;
    HICON m_hIconBig = nullptr;
    HICON m_hIconSm = nullptr;

    bool m_inv = false;
    bool m_hyp = false;
    bool m_trackingMouse = false;
    bool m_navigatingHistory = false;
    bool m_updateChecking = false;
    bool m_miniBar = false;
    std::wstring m_currentResultStr;
    Core::Value m_lastValue;

    // Header & Format rects
    RECT m_rcHeader = {0, 0, 0, 0};
    RECT m_rcBtnMenu = {0, 0, 0, 0};
    RECT m_rcTitle = {0, 0, 0, 0};
    RECT m_rcBtnTheme = {0, 0, 0, 0};
    RECT m_rcMemBadge = {0, 0, 0, 0};
    RECT m_rcBtnHelp = {0, 0, 0, 0};
    RECT m_rcBtnPin = {0, 0, 0, 0};
    RECT m_rcBtnClose = {0, 0, 0, 0};

    RECT m_rcFavMenuBtn = {0, 0, 0, 0};
    RECT m_rcFavEditBtn = {0, 0, 0, 0};
    struct FavChip {
        std::wstring name;
        RECT rect = {0, 0, 0, 0};
    };
    std::vector<FavChip> m_favChips;
    bool m_favEditMode = false;
    int m_hoverFavIdx = -1; // -2 = star menu btn, -3 = edit btn, >=0 = chip idx
    int m_pressFavIdx = -1;

    RECT m_rcExpFormat = {0, 0, 0, 0};
    RECT m_rcTrigFormat = {0, 0, 0, 0};
    RECT m_rcResFormat = {0, 0, 0, 0};

    RECT m_rcEdit = {0, 0, 0, 0};
    RECT m_rcPreview = {0, 0, 0, 0};
    RECT m_rcProgStrip = {0, 0, 0, 0};
    RECT m_rcHistory = {0, 0, 0, 0};

    static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
    static LRESULT CALLBACK EditSubclassProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
    static LRESULT CALLBACK HistorySubclassProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

    LRESULT HandleMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
    void OnPaint(HDC hdc);
    void UpdateLayout(int width, int height);
    void RecreateFonts();
    void ExecuteCommand(const std::wstring& cmd);
    void InsertTextToEdit(const std::wstring& text);
    void SetEditText(const std::wstring& text);
    std::wstring GetEditText() const;

    void CycleExpFormat();
    void CycleTrigFormat();
    void CycleResFormat();

    void ClearHistory();
    void ExportHistoryToFile();
    void ExportHistoryToCsv();
    void ClearHistoryDisplay();
    void ShowHistoryDialog();
    void ShowFuncsDialog();
    void ShowNotepadDialog();
    void ShowCurrencyDialog();
    void ShowDateTimeDialog();
    void ShowSplitDialog();
    void ShowAboutDialog();
    void ToggleMiniBar();
    void CycleTheme();
    void UpdateFavBarLayout(int width, int height);
    void ShowFavoritesMenu();
    void InsertFavoriteFunc(const std::wstring& name);
    void StartUpdateCheck(bool manual);
    void ApplySkin(const std::wstring& skinName);
    void UpdateAutoComplete(bool forceShow);
    void HideAutoComplete();
    bool AcceptAutoComplete();

    std::wstring FormatCurrentValue(const Core::Value& val) const;
    void ApplySettings(const Storage::Settings& newSettings);
    void ApplyOpacity();
    void EnsureWindowOnScreen(int& winX, int& winY, int winW, int winH);
    void ShowMemoryMenu();
    HMENU BuildOfficeSubmenu() const;
    void HandleOfficeCommand(int cmd);
    void PasteLastAnswerToTarget();
    void CalculateSelectedText();
    void GetBaseSize(int& baseW, int& baseH) const;
    bool HasAnyMemoryValue() const;

    HWND m_hToolTip = nullptr;
    void UpdateToolTips();
    std::wstring GetTooltipForId(UINT_PTR id) const;
};

} // namespace UI
