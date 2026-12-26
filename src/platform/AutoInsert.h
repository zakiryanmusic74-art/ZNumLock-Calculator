#pragma once

#include <string>
#include <windows.h>

namespace Platform {

class AutoInsert {
public:
    static AutoInsert& Instance();

    void RecordTargetWindow();
    void SetTargetWindow(HWND hWnd) { m_hTargetWindow = hWnd; }
    HWND GetTargetWindow() const { return m_hTargetWindow; }

    bool PasteTextToTarget(const std::wstring& text, HWND hCalcWnd);
    static bool CopyToClipboard(HWND hWndOwner, const std::wstring& text);
    static std::wstring GetClipboardText(HWND hWndOwner);
    static void SendCtrlC();

private:
    AutoInsert();
    HWND m_hTargetWindow = nullptr;
};

} // namespace Platform
