#pragma once

#include <windows.h>
#include <functional>
#include <string>

namespace UI {

class CurrencyDialog {
public:
    using InsertCallback = std::function<void(const std::wstring& text)>;

    static void Show(HWND hParent, const std::wstring& initialAmount, InsertCallback onInsert);

private:
    static LRESULT CALLBACK CurrencyWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
};

} // namespace UI
