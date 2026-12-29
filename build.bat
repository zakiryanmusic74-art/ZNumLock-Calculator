@echo off
setlocal enabledelayedexpansion

echo ===================================================
echo   Building ZNumLock Calculator with MSVC (x64)
echo ===================================================

where cl >nul 2>nul
if %errorlevel% neq 0 (
    echo Initializing Visual Studio build environment...
    call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat" x64
)

if not exist bin mkdir bin

echo Compiling resources...
rc /i src\resources /fo bin\resource.res src\resources\resource.rc
if %errorlevel% neq 0 (
    echo [ERROR] Failed to compile resources.
    exit /b 1
)

echo Compiling C++ source files...
cl /utf-8 /std:c++20 /O2 /MT /EHsc /W3 /DUNICODE /D_UNICODE ^
   /I src /I src\core /I src\storage /I src\platform /I src\ui ^
   src\main.cpp ^
   src\core\Value.cpp ^
   src\core\I18n.cpp ^
   src\core\Lexer.cpp ^
   src\core\MathEngine.cpp ^
   src\core\Parser.cpp ^
   src\core\UdfEngine.cpp ^
   src\core\OfficeTools.cpp ^
   src\storage\Settings.cpp ^
   src\storage\History.cpp ^
   src\platform\KeyboardHook.cpp ^
   src\platform\AutoInsert.cpp ^
   src\platform\TrayIcon.cpp ^
   src\platform\Autostart.cpp ^
   src\platform\CurrencyRates.cpp ^
   src\platform\Updater.cpp ^
   src\ui\SkinLoader.cpp ^
   src\ui\Keypad.cpp ^
   src\ui\SettingsDialog.cpp ^
   src\ui\HistoryDialog.cpp ^
   src\ui\FuncsDialog.cpp ^
   src\ui\NotepadDialog.cpp ^
   src\ui\CurrencyDialog.cpp ^
   src\ui\UpdateDialog.cpp ^
   src\ui\DialogTheme.cpp ^
   src\ui\AboutDialog.cpp ^
   src\ui\DateTimeDialog.cpp ^
   src\ui\SplitDialog.cpp ^
   src\ui\MainWindow.cpp ^
   /Fo"bin\\" /Fe"bin\ZNumLockCalc.exe" ^
   /link bin\resource.res user32.lib gdi32.lib shell32.lib comctl32.lib shlwapi.lib comdlg32.lib advapi32.lib winhttp.lib bcrypt.lib dwmapi.lib uxtheme.lib /SUBSYSTEM:WINDOWS

if %errorlevel% neq 0 (
    echo [ERROR] Compilation failed!
    exit /b 1
)

copy /Y bin\ZNumLockCalc.exe ZNumLockCalc.exe >nul

echo.
echo ===================================================
echo   Build Successful!
echo   Executable: bin\ZNumLockCalc.exe
echo ===================================================

if not exist bin\Functions (
    echo Copying Functions folder to bin...
    xcopy /E /I /Y Functions bin\Functions
)

endlocal
