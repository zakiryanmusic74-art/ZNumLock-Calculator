#pragma once

#include <string>
#include <windows.h>

namespace Platform {

class TrayIcon {
public:
    static constexpr UINT WM_TRAYICON = WM_APP + 101;
    static constexpr UINT ID_TRAY_SHOW = 1001;
    static constexpr UINT ID_TRAY_FUNCS = 1002;
    static constexpr UINT ID_TRAY_SETTINGS = 1003;
    static constexpr UINT ID_TRAY_HISTORY = 1004;
    static constexpr UINT ID_TRAY_SAVE_HIST = 1006;
    static constexpr UINT ID_TRAY_CLEAR_HIST = 1007;
    static constexpr UINT ID_TRAY_NOTEPAD = 1008;
    static constexpr UINT ID_TRAY_EXIT = 1005;

    TrayIcon();
    ~TrayIcon();

    bool Create(HWND hWnd, HICON hIcon, const std::wstring& tip);
    void UpdateTip(const std::wstring& tip);
    void Remove();

    void ShowContextMenu(HWND hWnd);

private:
    NOTIFYICONDATAW m_nid = {};
    bool m_created = false;
};

} // namespace Platform
