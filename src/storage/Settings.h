#pragma once

#include <string>
#include <vector>
#include <windows.h>

namespace Storage {

enum class HotkeyMode {
    InsertSingle = 0,
    InsertDouble = 1,
    NumLockSingle = 2,
    NumLockDouble = 3,
    Custom = 4
};

enum class ViewMode {
    EngineeringWithHistory = 0, // Default: Инженерный с историей (exact original setting)
    Engineering = 1,             // Инженерный без истории
    Simple = 2,                  // Простой компактный
    Programmer = 3,              // Программистский (HEX/DEC/OCT/BIN + битовые)
    Statistical = 4,             // Статистический
    Financial = 5,               // Финансовый (кредиты, НДС, курсы валют)
    Converter = 6                // Перевод величин
};

enum class ThemeType {
    ClassicAuthentic = 0,
    DarkEngineering = 1,
    SlateBlue = 2
};

class Settings {
public:
    HotkeyMode hotkeyMode = HotkeyMode::InsertSingle;
    UINT customModifiers = MOD_CONTROL | MOD_ALT;
    UINT customVK = 'C';

    ViewMode viewMode = ViewMode::EngineeringWithHistory;
    ThemeType theme = ThemeType::ClassicAuthentic;
    int uiScalePercent = 125; // 100, 125, 150, 175, 200 (Default 125% for modern displays)

    bool autoInsert = false;
    bool autoCopyClipboard = false;
    bool autoExecute = true;
    int trigMode = 0;       // 0=Deg, 1=Rad, 2=Grad
    int inputBase = 0;      // 0=Dec, 1=Hex, 2=Bin, 3=Oct
    int resultFormat = 0;   // 0=Dec, 1=Hex, 2=Bin, 3=Oct, 4=Sci, 5=Time, 6=Roman
    bool alwaysOnTop = true;
    bool smartNumPadDot = true;
    bool groupDigits = true;
    bool startHidden = false;
    int decimalPrecision = -1; // -1 = auto, 0..10 = fixed digits
    bool decimalComma = false; // false = '.', true = ','
    int activeMemoryCell = 0;  // 0..9
    bool sequentialEval = false; // false = engineering precedence, true = left-to-right
    int opacityPercent = 100;    // 30..100
    double vatRate = 20.0;       // percent
    int wordsCurrency = 1;       // 0=None, 1=RUB, 2=KZT, 3=USD, 4=EUR
    std::wstring insertSuffix;   // optional unit/currency suffix on insert
    bool enableExtraHotkeys = true; // Ctrl+Alt+V (paste ans), Ctrl+Alt+E (calc selection)
    std::wstring skinFile;          // optional original .apr skin name (empty = built-in theme)
    int language = 0;               // 0 = Russian, 1 = English
    bool checkUpdates = true;       // check GitHub Releases once per day
    int64_t lastUpdateCheck = 0;    // unix timestamp of last check
    std::wstring skippedUpdateVersion;
    std::wstring favoriteFuncs = L"Skidka;AddVAT;ExtractVAT;LoanPmt;FuelPer100";

    std::vector<std::wstring> GetFavoriteList() const;
    bool IsFavoriteFunc(const std::wstring& name) const;
    bool ToggleFavoriteFunc(const std::wstring& name); // returns true if now pinned

    int windowX = -1;
    int windowY = -1;
    bool isFirstRun = true;

    Settings();

    void Load(const std::wstring& iniPath);
    void Save(const std::wstring& iniPath);
    static std::wstring GetDefaultIniPath();
};

} // namespace Storage
