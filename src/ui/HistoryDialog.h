#pragma once

#include <windows.h>
#include "../storage/History.h"
#include <functional>

namespace UI {

class HistoryDialog {
public:
    using InsertCallback = std::function<void(const std::wstring& expr)>;
    using ClearCallback = std::function<void()>;

    static void Show(HWND hParent, Storage::History& history, InsertCallback onInsert, ClearCallback onClear = nullptr);

private:
    static LRESULT CALLBACK HistoryWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
};

} // namespace UI
