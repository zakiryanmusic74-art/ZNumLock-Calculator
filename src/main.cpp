#include <windows.h>
#include <commctrl.h>
#include "ui/MainWindow.h"
#include "platform/KeyboardHook.h"
#include "core/I18n.h"

#pragma comment(lib, "comctl32.lib")

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPWSTR lpCmdLine, int nCmdShow) {
    // Single instance mutex
    HANDLE hMutex = CreateMutexW(nullptr, TRUE, L"Local\\ZNumLockCalculatorInstanceMutex_v33");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND hExisting = FindWindowW(L"ZNumLockCalcMainWindow", nullptr);
        if (hExisting) {
            PostMessageW(hExisting, WM_APP_SHOW, 0, 0);
            ShowWindow(hExisting, SW_SHOW);
            SetForegroundWindow(hExisting);
            CloseHandle(hMutex);
            return 0;
        }
        // If window is not found on current desktop, do not exit! Continue and let this instance run.
    }

    // Initialize Common Controls
    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_WIN95_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icex);

    // Initialize and run main window
    if (!UI::MainWindow::Instance().Initialize(hInstance, nCmdShow)) {
        MessageBoxW(nullptr,
            I18n::Tr(L"Не удалось инициализировать окно калькулятора.", L"Failed to initialize calculator window."),
            I18n::Tr(L"Ошибка запуска", L"Startup Error"),
            MB_OK | MB_ICONERROR);
        CloseHandle(hMutex);
        return 1;
    }

    UI::MainWindow::Instance().Run();

    CloseHandle(hMutex);
    return 0;
}
