#pragma once

#include <windows.h>
#include "../core/UdfEngine.h"
#include "../core/MathEngine.h"
#include "../storage/Settings.h"
#include <functional>
#include <string>

namespace UI {

class FuncsDialog {
public:
    using InsertFuncCallback = std::function<void(const std::wstring& funcCall)>;

    static void Show(HWND hParent, Core::UdfEngine& udfEngine, Core::MathEngine& mathEngine, 
                     const std::wstring& currentCalcText, InsertFuncCallback onInsert,
                     Storage::Settings* pSettings = nullptr);

private:
    static LRESULT CALLBACK FuncsWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
};

} // namespace UI
