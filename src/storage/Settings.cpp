#include "Settings.h"
#include "../core/I18n.h"
#include <cwctype>
#include <shlobj.h>
#include <sstream>

namespace Storage {

Settings::Settings() = default;

std::wstring Settings::GetDefaultIniPath() {
    wchar_t path[MAX_PATH];
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    std::wstring s = path;
    size_t pos = s.rfind(L'\\');
    if (pos != std::wstring::npos) {
        return s.substr(0, pos) + L"\\ZNumLockCalc.ini";
    }
    return L"ZNumLockCalc.ini";
}

void Settings::Load(const std::wstring& iniPath) {
    const wchar_t* p = iniPath.c_str();

    hotkeyMode = static_cast<HotkeyMode>(GetPrivateProfileIntW(L"Hotkey", L"Mode", 0, p));
    customModifiers = GetPrivateProfileIntW(L"Hotkey", L"Modifiers", MOD_CONTROL | MOD_ALT, p);
    customVK = GetPrivateProfileIntW(L"Hotkey", L"VK", 'C', p);

    autoInsert = GetPrivateProfileIntW(L"Options", L"AutoInsert", 0, p) != 0;
    autoCopyClipboard = GetPrivateProfileIntW(L"Options", L"AutoCopyClipboard", 0, p) != 0;
    autoExecute = GetPrivateProfileIntW(L"Options", L"AutoExecute", 1, p) != 0;
    trigMode = GetPrivateProfileIntW(L"Options", L"TrigMode", 0, p);
    inputBase = GetPrivateProfileIntW(L"Options", L"InputBase", 0, p);
    if (inputBase < 0 || inputBase > 3) inputBase = 0;
    resultFormat = GetPrivateProfileIntW(L"Options", L"ResultFormat", 0, p);
    alwaysOnTop = GetPrivateProfileIntW(L"Options", L"AlwaysOnTop", 1, p) != 0;
    smartNumPadDot = GetPrivateProfileIntW(L"Options", L"SmartNumPadDot", 1, p) != 0;
    groupDigits = GetPrivateProfileIntW(L"Options", L"GroupDigits", 1, p) != 0;
    startHidden = GetPrivateProfileIntW(L"Options", L"StartHidden", 0, p) != 0;
    decimalPrecision = GetPrivateProfileIntW(L"Options", L"DecimalPrecision", -1, p);
    if (decimalPrecision < -1) decimalPrecision = -1;
    if (decimalPrecision > 10) decimalPrecision = 10;
    decimalComma = GetPrivateProfileIntW(L"Options", L"DecimalComma", 0, p) != 0;
    activeMemoryCell = GetPrivateProfileIntW(L"Options", L"ActiveMemoryCell", 0, p);
    if (activeMemoryCell < 0 || activeMemoryCell > 9) activeMemoryCell = 0;
    sequentialEval = GetPrivateProfileIntW(L"Options", L"SequentialEval", 0, p) != 0;
    opacityPercent = GetPrivateProfileIntW(L"Options", L"OpacityPercent", 100, p);
    if (opacityPercent < 30) opacityPercent = 30;
    if (opacityPercent > 100) opacityPercent = 100;
    wchar_t vatBuf[64] = {};
    GetPrivateProfileStringW(L"Options", L"VatRate", L"20", vatBuf, 64, p);
    try {
        vatRate = std::stod(vatBuf);
        if (vatRate < 0.0 || vatRate > 100.0) vatRate = 20.0;
    } catch (...) {
        vatRate = 20.0;
    }
    wordsCurrency = GetPrivateProfileIntW(L"Options", L"WordsCurrency", 1, p);
    if (wordsCurrency < 0 || wordsCurrency > 12) wordsCurrency = 1;
    wchar_t suffixBuf[64] = {};
    GetPrivateProfileStringW(L"Options", L"InsertSuffix", L"", suffixBuf, 64, p);
    insertSuffix = suffixBuf;
    enableExtraHotkeys = GetPrivateProfileIntW(L"Options", L"EnableExtraHotkeys", 1, p) != 0;
    wchar_t skinBuf[128] = {};
    GetPrivateProfileStringW(L"Options", L"SkinFile", L"", skinBuf, 128, p);
    skinFile = skinBuf;
    int defaultLang = (GetPrivateProfileIntW(L"State", L"IsFirstRun", 1, p) != 0)
        ? static_cast<int>(I18n::DetectSystemLang())
        : 0;
    language = GetPrivateProfileIntW(L"Options", L"Language", defaultLang, p);
    if (language != 0 && language != 1) language = 0;
    I18n::SetLang(language == 1 ? I18n::Lang::En : I18n::Lang::Ru);
    checkUpdates = GetPrivateProfileIntW(L"Updates", L"CheckUpdates", 1, p) != 0;
    wchar_t updTimeBuf[64] = {};
    GetPrivateProfileStringW(L"Updates", L"LastCheck", L"0", updTimeBuf, 64, p);
    try { lastUpdateCheck = std::stoll(updTimeBuf); } catch (...) { lastUpdateCheck = 0; }
    wchar_t skipBuf[64] = {};
    GetPrivateProfileStringW(L"Updates", L"SkippedVersion", L"", skipBuf, 64, p);
    skippedUpdateVersion = skipBuf;
    wchar_t favBuf[1024] = {};
    GetPrivateProfileStringW(L"Options", L"Favorites", L"Skidka;AddVAT;ExtractVAT;LoanPmt;FuelPer100", favBuf, 1024, p);
    favoriteFuncs = favBuf;
    theme = static_cast<ThemeType>(GetPrivateProfileIntW(L"Options", L"Theme", 0, p));
    viewMode = static_cast<ViewMode>(GetPrivateProfileIntW(L"Options", L"ViewMode", 0, p));
    uiScalePercent = GetPrivateProfileIntW(L"Options", L"ScalePercent", 125, p);

    windowX = GetPrivateProfileIntW(L"Window", L"X", -1, p);
    windowY = GetPrivateProfileIntW(L"Window", L"Y", -1, p);
    isFirstRun = GetPrivateProfileIntW(L"State", L"IsFirstRun", 1, p) != 0;
}

void Settings::Save(const std::wstring& iniPath) {
    const wchar_t* p = iniPath.c_str();

    auto writeInt = [p](const wchar_t* sec, const wchar_t* key, int val) {
        WritePrivateProfileStringW(sec, key, std::to_wstring(val).c_str(), p);
    };

    writeInt(L"Hotkey", L"Mode", static_cast<int>(hotkeyMode));
    writeInt(L"Hotkey", L"Modifiers", customModifiers);
    writeInt(L"Hotkey", L"VK", customVK);

    writeInt(L"Options", L"AutoInsert", autoInsert ? 1 : 0);
    writeInt(L"Options", L"AutoCopyClipboard", autoCopyClipboard ? 1 : 0);
    writeInt(L"Options", L"AutoExecute", autoExecute ? 1 : 0);
    writeInt(L"Options", L"TrigMode", trigMode);
    writeInt(L"Options", L"InputBase", inputBase);
    writeInt(L"Options", L"ResultFormat", resultFormat);
    writeInt(L"Options", L"AlwaysOnTop", alwaysOnTop ? 1 : 0);
    writeInt(L"Options", L"SmartNumPadDot", smartNumPadDot ? 1 : 0);
    writeInt(L"Options", L"GroupDigits", groupDigits ? 1 : 0);
    writeInt(L"Options", L"StartHidden", startHidden ? 1 : 0);
    writeInt(L"Options", L"DecimalPrecision", decimalPrecision);
    writeInt(L"Options", L"DecimalComma", decimalComma ? 1 : 0);
    writeInt(L"Options", L"ActiveMemoryCell", activeMemoryCell);
    writeInt(L"Options", L"SequentialEval", sequentialEval ? 1 : 0);
    writeInt(L"Options", L"OpacityPercent", opacityPercent);
    WritePrivateProfileStringW(L"Options", L"VatRate", std::to_wstring(vatRate).c_str(), p);
    writeInt(L"Options", L"WordsCurrency", wordsCurrency);
    WritePrivateProfileStringW(L"Options", L"InsertSuffix", insertSuffix.c_str(), p);
    writeInt(L"Options", L"EnableExtraHotkeys", enableExtraHotkeys ? 1 : 0);
    WritePrivateProfileStringW(L"Options", L"SkinFile", skinFile.c_str(), p);
    writeInt(L"Options", L"Language", language);
    writeInt(L"Updates", L"CheckUpdates", checkUpdates ? 1 : 0);
    WritePrivateProfileStringW(L"Updates", L"LastCheck", std::to_wstring(lastUpdateCheck).c_str(), p);
    WritePrivateProfileStringW(L"Updates", L"SkippedVersion", skippedUpdateVersion.c_str(), p);
    WritePrivateProfileStringW(L"Options", L"Favorites", favoriteFuncs.c_str(), p);
    writeInt(L"Options", L"Theme", static_cast<int>(theme));
    writeInt(L"Options", L"ViewMode", static_cast<int>(viewMode));
    writeInt(L"Options", L"ScalePercent", uiScalePercent);

    writeInt(L"Window", L"X", windowX);
    writeInt(L"Window", L"Y", windowY);
    writeInt(L"State", L"IsFirstRun", isFirstRun ? 1 : 0);
}

static std::wstring ToLowerFav(const std::wstring& s) {
    std::wstring r = s;
    for (wchar_t& ch : r) ch = static_cast<wchar_t>(towlower(ch));
    return r;
}

std::vector<std::wstring> Settings::GetFavoriteList() const {
    std::vector<std::wstring> list;
    std::wstringstream ss(favoriteFuncs);
    std::wstring tok;
    while (std::getline(ss, tok, L';')) {
        while (!tok.empty() && iswspace(tok.front())) tok.erase(tok.begin());
        while (!tok.empty() && iswspace(tok.back())) tok.pop_back();
        if (!tok.empty()) list.push_back(tok);
    }
    return list;
}

bool Settings::IsFavoriteFunc(const std::wstring& name) const {
    if (name.empty()) return false;
    std::wstring ln = ToLowerFav(name);
    for (const auto& f : GetFavoriteList()) {
        if (ToLowerFav(f) == ln) return true;
    }
    return false;
}

bool Settings::ToggleFavoriteFunc(const std::wstring& name) {
    if (name.empty()) return false;
    auto list = GetFavoriteList();
    std::wstring ln = ToLowerFav(name);
    bool removed = false;
    for (auto it = list.begin(); it != list.end(); ) {
        if (ToLowerFav(*it) == ln) {
            it = list.erase(it);
            removed = true;
        } else {
            ++it;
        }
    }
    if (!removed) list.push_back(name);
    favoriteFuncs.clear();
    for (size_t i = 0; i < list.size(); ++i) {
        if (i > 0) favoriteFuncs += L';';
        favoriteFuncs += list[i];
    }
    return !removed;
}

} // namespace Storage
