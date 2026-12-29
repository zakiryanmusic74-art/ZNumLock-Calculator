#include "KeyboardHook.h"

namespace Platform {

KeyboardHook& KeyboardHook::Instance() {
    static KeyboardHook inst;
    return inst;
}

KeyboardHook::KeyboardHook() = default;

KeyboardHook::~KeyboardHook() {
    Uninstall();
}

bool KeyboardHook::Install(HWND hWnd, HotkeyCallback callback) {
    m_hWnd = hWnd;
    m_callback = callback;

    if (!m_hHook) {
        m_hHook = SetWindowsHookExW(WH_KEYBOARD_LL, LowLevelKeyboardProc, GetModuleHandle(nullptr), 0);
    }

    UpdateSettingsInternal();

    return m_hHook != nullptr;
}

void KeyboardHook::Uninstall() {
    if (m_hHook) {
        UnhookWindowsHookEx(m_hHook);
        m_hHook = nullptr;
    }
    if (m_hWnd) {
        UnregisterHotKey(m_hWnd, HOTKEY_ID);
        UnregisterHotKey(m_hWnd, HOTKEY_ID_INSERT);
        UnregisterHotKey(m_hWnd, HOTKEY_ID_PASTE_ANS);
        UnregisterHotKey(m_hWnd, HOTKEY_ID_CALC_SEL);
        UnregisterHotKey(m_hWnd, HOTKEY_ID_MINIBAR);
    }
}

void KeyboardHook::UpdateSettings(const Storage::Settings& settings) {
    m_mode = settings.hotkeyMode;
    m_customMod = settings.customModifiers;
    m_customVK = settings.customVK;
    m_enableExtraHotkeys = settings.enableExtraHotkeys;

    UpdateSettingsInternal();
}

void KeyboardHook::UpdateSettingsInternal() {
    if (!m_hWnd) return;

    UnregisterHotKey(m_hWnd, HOTKEY_ID);
    UnregisterHotKey(m_hWnd, HOTKEY_ID_INSERT);
    UnregisterHotKey(m_hWnd, HOTKEY_ID_PASTE_ANS);
    UnregisterHotKey(m_hWnd, HOTKEY_ID_CALC_SEL);
    UnregisterHotKey(m_hWnd, HOTKEY_ID_MINIBAR);

    if (m_mode == Storage::HotkeyMode::Custom && m_customVK != 0) {
        RegisterHotKey(m_hWnd, HOTKEY_ID, m_customMod, m_customVK);
    } else if (m_mode == Storage::HotkeyMode::InsertSingle) {
        RegisterHotKey(m_hWnd, HOTKEY_ID_INSERT, 0, VK_INSERT);
    }
    if (m_enableExtraHotkeys) {
        RegisterHotKey(m_hWnd, HOTKEY_ID_PASTE_ANS, MOD_CONTROL | MOD_ALT, 'V');
        RegisterHotKey(m_hWnd, HOTKEY_ID_CALC_SEL, MOD_CONTROL | MOD_ALT, 'E');
        RegisterHotKey(m_hWnd, HOTKEY_ID_MINIBAR, MOD_CONTROL | MOD_ALT, 'K');
    }
}

void KeyboardHook::TriggerHotkeyAsync() {
    ULONGLONG now = GetTickCount64();
    if (now - m_lastTriggerTime < 150) {
        return;
    }
    m_lastTriggerTime = now;

    if (m_hWnd && IsWindow(m_hWnd)) {
        PostMessageW(m_hWnd, WM_APP_HOTKEY, 0, 0);
    } else if (m_callback) {
        m_callback();
    }
}

LRESULT CALLBACK KeyboardHook::LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION) {
        return KeyboardHook::Instance().ProcessHook(nCode, wParam, lParam);
    }
    return CallNextHookEx(nullptr, nCode, wParam, lParam);
}

LRESULT KeyboardHook::ProcessHook(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION) {
        auto* kbd = reinterpret_cast<KBDLLHOOKSTRUCT*>(lParam);

        // 1. Check Insert Key
        if (kbd->vkCode == VK_INSERT) {
            if (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) {
                if (m_mode == Storage::HotkeyMode::InsertSingle) {
                    TriggerHotkeyAsync();
                    return 1; // Swallow Insert so it doesn't change overwrite mode
                } else if (m_mode == Storage::HotkeyMode::InsertDouble) {
                    ULONGLONG now = GetTickCount64();
                    if (now - m_lastInsertTime <= 450) {
                        m_lastInsertTime = 0;
                        TriggerHotkeyAsync();
                        return 1;
                    } else {
                        m_lastInsertTime = now;
                    }
                }
            } else if (wParam == WM_KEYUP || wParam == WM_SYSKEYUP) {
                if (m_mode == Storage::HotkeyMode::InsertSingle) {
                    return 1;
                }
            }
        }

        // 2. Check NumLock Key
        if (kbd->vkCode == VK_NUMLOCK) {
            if (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) {
                if (m_mode == Storage::HotkeyMode::NumLockSingle) {
                    TriggerHotkeyAsync();
                    return 1; // Swallow NumLock
                } else if (m_mode == Storage::HotkeyMode::NumLockDouble) {
                    ULONGLONG now = GetTickCount64();
                    if (now - m_lastNumLockTime <= 450) {
                        m_lastNumLockTime = 0;
                        TriggerHotkeyAsync();
                        return 1;
                    } else {
                        m_lastNumLockTime = now;
                    }
                }
            } else if (wParam == WM_KEYUP || wParam == WM_SYSKEYUP) {
                if (m_mode == Storage::HotkeyMode::NumLockSingle) {
                    return 1;
                }
            }
        }

        // 3. Custom Hotkey check via LL Hook
        if (m_mode == Storage::HotkeyMode::Custom && m_customVK != 0 && kbd->vkCode == m_customVK) {
            UINT mods = 0;
            if (GetAsyncKeyState(VK_CONTROL) & 0x8000) mods |= MOD_CONTROL;
            if (GetAsyncKeyState(VK_MENU) & 0x8000) mods |= MOD_ALT;
            if (GetAsyncKeyState(VK_SHIFT) & 0x8000) mods |= MOD_SHIFT;
            if ((GetAsyncKeyState(VK_LWIN) & 0x8000) || (GetAsyncKeyState(VK_RWIN) & 0x8000)) mods |= MOD_WIN;

            if (mods == m_customMod) {
                if (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) {
                    TriggerHotkeyAsync();
                    return 1;
                }
            }
        }
    }
    return CallNextHookEx(m_hHook, nCode, wParam, lParam);
}

} // namespace Platform
