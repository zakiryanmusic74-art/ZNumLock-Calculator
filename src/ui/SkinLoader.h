#pragma once

#include <windows.h>
#include <string>
#include <vector>

namespace UI {

struct SkinData {
    bool loaded = false;
    std::wstring name;
    std::wstring filePath;
    HBITMAP hBgBitmap = nullptr;
    COLORREF bgFallback = RGB(236, 233, 216);
    COLORREF editBg = RGB(255, 255, 255);
    COLORREF editText = RGB(0, 0, 0);
    COLORREF historyBg = RGB(255, 255, 255);
    COLORREF historyText = RGB(0, 0, 0);
    COLORREF btnText = RGB(0, 0, 0);
    COLORREF shadowLight = RGB(255, 255, 255);
    COLORREF shadowDark = RGB(128, 128, 128);
    COLORREF avgBg = RGB(236, 233, 216);
    bool isDarkSkin = false;
    bool tileBg = false;
    int bmpWidth = 0;
    int bmpHeight = 0;
};

class SkinLoader {
public:
    SkinLoader() = default;
    ~SkinLoader();

    static std::wstring GetSkinsDirectory();
    static std::vector<std::wstring> ListSkins();

    bool Load(const std::wstring& skinName);
    void Unload();

    const SkinData& GetData() const { return m_data; }
    bool IsActive() const { return m_data.loaded; }

private:
    SkinData m_data;
    static COLORREF ParseDelphiColor(const std::wstring& val, COLORREF fallback);
};

} // namespace UI
