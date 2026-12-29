#pragma once

#include "../storage/Settings.h"
#include <windows.h>
#include <functional>

#define WM_APP_HOTKEY         (WM_APP + 105)
#define WM_APP_SHOW           (WM_APP + 106)
#define WM_APP_PASTE_ANS      (WM_APP + 107)
#define WM_APP_CALC_SELECTION (WM_APP + 108)
#define WM_APP_MINI_BAR       (WM_APP + 109)

namespace Platform {

class KeyboardHook {
public:
    using HotkeyCallback = std::function<void()>;

    static KeyboardHook& Instance();

    bool Install(HWND hWnd, HotkeyCallback callback);
    void Uninstall();

    void UpdateSettings(const Storage::Settings& settings);

    static UINT GetPasteAnsHotkeyId() { return HOTKEY_ID_PASTE_ANS; }
    static UINT GetCalcSelHotkeyId() { return HOTKEY_ID_CALC_SEL; }
    static UINT GetMiniBarHotkeyId() { return HOTKEY_ID_MINIBAR; }

    // Internal hook callback
    LRESULT ProcessHook(int nCode, WPARAM wParam, LPARAM lParam);

private:
    KeyboardHook();
    ~KeyboardHook();

    HWND m_hWnd = nullptr;
    HHOOK m_hHook = nullptr;
    HotkeyCallback m_callback;

    Storage::HotkeyMode m_mode = Storage::HotkeyMode::InsertSingle;
    UINT m_customMod = 0;
    UINT m_customVK = 0;

    ULONGLONG m_lastInsertTime = 0;
    ULONGLONG m_lastNumLockTime = 0;
    ULONGLONG m_lastTriggerTime = 0;
    static const UINT HOTKEY_ID = 9001;
    static const UINT HOTKEY_ID_INSERT = 9002;
    static const UINT HOTKEY_ID_PASTE_ANS = 9003;
    static const UINT HOTKEY_ID_CALC_SEL = 9004;
    static const UINT HOTKEY_ID_MINIBAR = 9005;

    bool m_enableExtraHotkeys = true;

    void TriggerHotkeyAsync();
    void UpdateSettingsInternal();

    static LRESULT CALLBACK LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam);
};

} // namespace Platform
