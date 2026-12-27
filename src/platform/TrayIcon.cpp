#include "TrayIcon.h"
#include "../core/I18n.h"

namespace Platform {

TrayIcon::TrayIcon() = default;

TrayIcon::~TrayIcon() {
    Remove();
}

bool TrayIcon::Create(HWND hWnd, HICON hIcon, const std::wstring& tip) {
    m_nid.cbSize = sizeof(NOTIFYICONDATAW);
    m_nid.hWnd = hWnd;
    m_nid.uID = 1;
    m_nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    m_nid.uCallbackMessage = WM_TRAYICON;
    m_nid.hIcon = hIcon;
    wcsncpy_s(m_nid.szTip, tip.c_str(), _TRUNCATE);

    m_created = Shell_NotifyIconW(NIM_ADD, &m_nid) != FALSE;
    return m_created;
}

void TrayIcon::UpdateTip(const std::wstring& tip) {
    if (!m_created) return;
    wcsncpy_s(m_nid.szTip, tip.c_str(), _TRUNCATE);
    m_nid.uFlags = NIF_TIP;
    Shell_NotifyIconW(NIM_MODIFY, &m_nid);
}

void TrayIcon::Remove() {
    if (m_created) {
        Shell_NotifyIconW(NIM_DELETE, &m_nid);
        m_created = false;
    }
}

void TrayIcon::ShowContextMenu(HWND hWnd) {
    HMENU hMenu = CreatePopupMenu();
    InsertMenuW(hMenu, 0, MF_BYPOSITION | MF_STRING, ID_TRAY_SHOW, I18n::Tr(L"Показать / Скрыть", L"Show / Hide"));
    InsertMenuW(hMenu, 1, MF_BYPOSITION | MF_SEPARATOR, 0, nullptr);
    InsertMenuW(hMenu, 2, MF_BYPOSITION | MF_STRING, ID_TRAY_FUNCS, I18n::Tr(L"Библиотека функций...", L"Function Library..."));
    InsertMenuW(hMenu, 3, MF_BYPOSITION | MF_STRING, ID_TRAY_NOTEPAD, I18n::Tr(L"Мини-блокнот расчётов...", L"Calculation Notepad..."));
    InsertMenuW(hMenu, 4, MF_BYPOSITION | MF_STRING, ID_TRAY_HISTORY, I18n::Tr(L"История вычислений (Менеджер)...", L"Calculation History (Manager)..."));
    InsertMenuW(hMenu, 5, MF_BYPOSITION | MF_STRING, ID_TRAY_SAVE_HIST, I18n::Tr(L"Сохранить историю в .txt...", L"Save History to .txt..."));
    InsertMenuW(hMenu, 6, MF_BYPOSITION | MF_STRING, ID_TRAY_CLEAR_HIST, I18n::Tr(L"Очистить историю вычислений", L"Clear Calculation History"));
    InsertMenuW(hMenu, 7, MF_BYPOSITION | MF_SEPARATOR, 0, nullptr);
    InsertMenuW(hMenu, 8, MF_BYPOSITION | MF_STRING, ID_TRAY_SETTINGS, I18n::Tr(L"Настройки горячих клавиш...", L"Settings & Hotkeys..."));
    InsertMenuW(hMenu, 9, MF_BYPOSITION | MF_SEPARATOR, 0, nullptr);
    InsertMenuW(hMenu, 10, MF_BYPOSITION | MF_STRING, ID_TRAY_EXIT, I18n::Tr(L"Выход", L"Exit"));

    POINT pt;
    GetCursorPos(&pt);
    SetForegroundWindow(hWnd);
    TrackPopupMenu(hMenu, TPM_RIGHTALIGN | TPM_BOTTOMALIGN, pt.x, pt.y, 0, hWnd, nullptr);
    PostMessageW(hWnd, WM_NULL, 0, 0);
    DestroyMenu(hMenu);
}

} // namespace Platform
