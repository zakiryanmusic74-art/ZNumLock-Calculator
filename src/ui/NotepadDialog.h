#pragma once

#include <windows.h>
#include <functional>
#include <string>

namespace Core {
class MathEngine;
class UdfEngine;
}

namespace Storage {
class Settings;
}

namespace UI {

class NotepadDialog {
public:
    using InsertCallback = std::function<void(const std::wstring& text)>;

    static void Show(HWND hParent, Core::MathEngine& mathEngine, Core::UdfEngine& udfEngine,
                     const Storage::Settings& settings, InsertCallback onInsert);

private:
    static LRESULT CALLBACK NotepadWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
};

} // namespace UI
