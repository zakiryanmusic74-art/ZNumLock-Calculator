#include "AutoInsert.h"
#include <vector>

namespace Platform {

AutoInsert& AutoInsert::Instance() {
    static AutoInsert inst;
    return inst;
}

AutoInsert::AutoInsert() = default;

void AutoInsert::RecordTargetWindow() {
    HWND fg = GetForegroundWindow();
    if (fg && fg != m_hTargetWindow) {
        m_hTargetWindow = fg;
    }
}

bool AutoInsert::CopyToClipboard(HWND hWndOwner, const std::wstring& text) {
    if (!OpenClipboard(hWndOwner)) return false;
    EmptyClipboard();

    size_t bytes = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL hGlob = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!hGlob) {
        CloseClipboard();
        return false;
    }

    void* ptr = GlobalLock(hGlob);
    if (ptr) {
        memcpy(ptr, text.c_str(), bytes);
        GlobalUnlock(hGlob);
        SetClipboardData(CF_UNICODETEXT, hGlob);
    }
    CloseClipboard();
    return true;
}

bool AutoInsert::PasteTextToTarget(const std::wstring& text, HWND hCalcWnd) {
    if (text.empty()) return false;

    // Hide calculator first
    if (hCalcWnd) {
        ShowWindow(hCalcWnd, SW_HIDE);
    }

    // Restore foreground to target window
    if (m_hTargetWindow && IsWindow(m_hTargetWindow)) {
        SetForegroundWindow(m_hTargetWindow);
        Sleep(50); // Small delay to let focus switch
    }

    // Type characters via SendInput with KEYEVENTF_UNICODE
    std::vector<INPUT> inputs;
    for (wchar_t ch : text) {
        // Key down
        INPUT inDown = {};
        inDown.type = INPUT_KEYBOARD;
        inDown.ki.wScan = ch;
        inDown.ki.dwFlags = KEYEVENTF_UNICODE;
        inputs.push_back(inDown);

        // Key up
        INPUT inUp = {};
        inUp.type = INPUT_KEYBOARD;
        inUp.ki.wScan = ch;
        inUp.ki.dwFlags = KEYEVENTF_UNICODE | KEYEVENTF_KEYUP;
        inputs.push_back(inUp);
    }

    if (!inputs.empty()) {
        SendInput(static_cast<UINT>(inputs.size()), inputs.data(), sizeof(INPUT));
    }

    return true;
}

std::wstring AutoInsert::GetClipboardText(HWND hWndOwner) {
    std::wstring result;
    if (!OpenClipboard(hWndOwner)) return result;
    HANDLE hData = GetClipboardData(CF_UNICODETEXT);
    if (hData) {
        wchar_t* pText = static_cast<wchar_t*>(GlobalLock(hData));
        if (pText) {
            result = pText;
            GlobalUnlock(hData);
        }
    }
    CloseClipboard();
    return result;
}

void AutoInsert::SendCtrlC() {
    INPUT inputs[4] = {};
    inputs[0].type = INPUT_KEYBOARD;
    inputs[0].ki.wVk = VK_CONTROL;
    inputs[1].type = INPUT_KEYBOARD;
    inputs[1].ki.wVk = 'C';
    inputs[2].type = INPUT_KEYBOARD;
    inputs[2].ki.wVk = 'C';
    inputs[2].ki.dwFlags = KEYEVENTF_KEYUP;
    inputs[3].type = INPUT_KEYBOARD;
    inputs[3].ki.wVk = VK_CONTROL;
    inputs[3].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(4, inputs, sizeof(INPUT));
}

} // namespace Platform
