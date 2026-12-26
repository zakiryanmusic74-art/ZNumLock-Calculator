#include "SkinLoader.h"
#include <algorithm>
#include <cwctype>
#include <fstream>
#include <sstream>

namespace UI {

SkinLoader::~SkinLoader() {
    Unload();
}

void SkinLoader::Unload() {
    if (m_data.hBgBitmap) {
        DeleteObject(m_data.hBgBitmap);
        m_data.hBgBitmap = nullptr;
    }
    m_data = SkinData{};
}

std::wstring SkinLoader::GetSkinsDirectory() {
    wchar_t exePath[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    std::wstring base = exePath;
    size_t slash = base.rfind(L'\\');
    if (slash != std::wstring::npos) base = base.substr(0, slash);
    return base + L"\\Обложки";
}

std::vector<std::wstring> SkinLoader::ListSkins() {
    std::vector<std::wstring> list;
    std::wstring dir = GetSkinsDirectory();
    WIN32_FIND_DATAW fd;
    HANDLE hFind = FindFirstFileW((dir + L"\\*.apr").c_str(), &fd);
    if (hFind == INVALID_HANDLE_VALUE) return list;

    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        std::wstring file = fd.cFileName;
        size_t dot = file.rfind(L'.');
        if (dot == std::wstring::npos) continue;
        std::wstring name = file.substr(0, dot);
        if (name.empty() || name.back() == L' ') continue; // skip duplicate trailing-space files
        list.push_back(name);
    } while (FindNextFileW(hFind, &fd));

    FindClose(hFind);
    std::sort(list.begin(), list.end());
    return list;
}

static std::wstring TrimS(std::wstring s) {
    while (!s.empty() && (s.front() == L' ' || s.front() == L'\t' || s.front() == L'\r')) s.erase(s.begin());
    while (!s.empty() && (s.back() == L' ' || s.back() == L'\t' || s.back() == L'\r')) s.pop_back();
    return s;
}

static std::wstring BytesToWStr1251(const std::string& bytes) {
    if (bytes.empty()) return L"";
    int n = MultiByteToWideChar(1251, 0, bytes.data(), (int)bytes.size(), nullptr, 0);
    if (n <= 0) return L"";
    std::wstring ws(n, 0);
    MultiByteToWideChar(1251, 0, bytes.data(), (int)bytes.size(), &ws[0], n);
    return ws;
}

COLORREF SkinLoader::ParseDelphiColor(const std::wstring& val, COLORREF fallback) {
    std::wstring s = TrimS(val);
    if (s.empty()) return fallback;
    std::wstring low = s;
    for (wchar_t& ch : low) ch = towlower(ch);

    if (low == L"clblack") return RGB(0, 0, 0);
    if (low == L"clwhite") return RGB(255, 255, 255);
    if (low == L"clred") return RGB(255, 0, 0);
    if (low == L"cllime") return RGB(0, 255, 0);
    if (low == L"clblue") return RGB(0, 0, 255);
    if (low == L"clyellow") return RGB(255, 255, 0);
    if (low == L"claqua") return RGB(0, 255, 255);
    if (low == L"clfuchsia") return RGB(255, 0, 255);
    if (low == L"clgray") return RGB(128, 128, 128);
    if (low == L"clsilver") return RGB(192, 192, 192);
    if (low == L"clnavy") return RGB(0, 0, 128);
    if (low == L"clgreen") return RGB(0, 128, 0);
    if (low == L"clmaroon") return RGB(128, 0, 0);
    if (low == L"clteal") return RGB(0, 128, 128);
    if (low == L"clolive") return RGB(128, 128, 0);
    if (low == L"clpurple") return RGB(128, 0, 128);
    if (low == L"clbtnface") return RGB(236, 233, 216);
    if (low == L"clwindow") return RGB(255, 255, 255);
    if (low == L"clwindowtext") return RGB(0, 0, 0);

    if (s[0] == L'$') {
        try {
            unsigned long raw = std::stoul(s.substr(1), nullptr, 16);
            return static_cast<COLORREF>(raw & 0x00FFFFFF); // Delphi $BBGGRR == Win32 COLORREF
        } catch (...) {
            return fallback;
        }
    }
    try {
        unsigned long raw = std::stoul(s, nullptr, 10);
        return static_cast<COLORREF>(raw & 0x00FFFFFF);
    } catch (...) {
        return fallback;
    }
}

bool SkinLoader::Load(const std::wstring& skinName) {
    Unload();
    if (skinName.empty()) return false;

    std::wstring dir = GetSkinsDirectory();
    std::wstring path = dir + L"\\" + skinName + L".apr";
    std::ifstream f(path, std::ios::binary);
    if (!f.is_open()) return false;

    std::string raw((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    std::wstring text = BytesToWStr1251(raw);

    m_data.name = skinName;
    m_data.filePath = path;

    std::wstring bgFile;
    std::wstring section;
    bool hasHistBg = false;
    bool hasHistFg = false;
    bool hasLt = false;
    bool hasDk = false;
    std::wstringstream ss(text);
    std::wstring line;
    while (std::getline(ss, line)) {
        line = TrimS(line);
        if (line.empty() || line[0] == L';') continue;
        if (line.front() == L'[' && line.back() == L']') {
            section = line.substr(1, line.size() - 2);
            for (wchar_t& ch : section) ch = towlower(ch);
            continue;
        }
        size_t eq = line.find(L'=');
        if (eq == std::wstring::npos) continue;
        std::wstring key = TrimS(line.substr(0, eq));
        std::wstring val = TrimS(line.substr(eq + 1));
        for (wchar_t& ch : key) ch = towlower(ch);

        if (section == L"main") {
            if (key == L"background") bgFile = val;
            else if (key == L"shadowltcolor") { m_data.shadowLight = ParseDelphiColor(val, m_data.shadowLight); hasLt = true; }
            else if (key == L"shadowdkcolor") { m_data.shadowDark = ParseDelphiColor(val, m_data.shadowDark); hasDk = true; }
            else if (key == L"color") m_data.bgFallback = ParseDelphiColor(val, m_data.bgFallback);
        } else if (section == L"eexpression") {
            if (key == L"color") m_data.editBg = ParseDelphiColor(val, m_data.editBg);
            else if (key == L"fontcolor") m_data.editText = ParseDelphiColor(val, m_data.editText);
        } else if (section == L"ehistory") {
            if (key == L"color") { m_data.historyBg = ParseDelphiColor(val, m_data.historyBg); hasHistBg = true; }
            else if (key == L"fontcolor") { m_data.historyText = ParseDelphiColor(val, m_data.historyText); hasHistFg = true; }
        } else if (section == L"btexpressionformat" || section == L"btclose") {
            if (key == L"fontcolor") m_data.btnText = ParseDelphiColor(val, m_data.btnText);
        }
    }

    if (!hasHistBg) m_data.historyBg = m_data.editBg;
    if (!hasHistFg) m_data.historyText = m_data.editText;

    if (!bgFile.empty()) {
        std::wstring bmpPath = dir + L"\\" + bgFile;
        m_data.hBgBitmap = (HBITMAP)LoadImageW(nullptr, bmpPath.c_str(), IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);
    }

    // Decide tiling vs smooth stretch & compute average background color for contrast-safe palette
    m_data.avgBg = m_data.bgFallback;
    if (m_data.hBgBitmap) {
        BITMAP bm = {};
        if (GetObjectW(m_data.hBgBitmap, sizeof(bm), &bm) > 0 && bm.bmWidth > 0 && bm.bmHeight > 0) {
            m_data.bmpWidth = bm.bmWidth;
            m_data.bmpHeight = bm.bmHeight;

            bool isStrip = (bm.bmWidth >= bm.bmHeight * 3) || (bm.bmHeight >= bm.bmWidth * 3);
            bool isSmallTile = (bm.bmWidth <= 210 && bm.bmHeight <= 160 && !isStrip);
            m_data.tileBg = isSmallTile;

            HDC hdcSample = CreateCompatibleDC(nullptr);
            if (hdcSample) {
                HBITMAP oldBm = (HBITMAP)SelectObject(hdcSample, m_data.hBgBitmap);
                long sumR = 0, sumG = 0, sumB = 0, samples = 0;
                int stepX = (bm.bmWidth > 16) ? (bm.bmWidth / 8) : 1;
                int stepY = (bm.bmHeight > 16) ? (bm.bmHeight / 8) : 1;
                for (int y = stepY / 2; y < bm.bmHeight; y += stepY) {
                    for (int x = stepX / 2; x < bm.bmWidth; x += stepX) {
                        COLORREF p = GetPixel(hdcSample, x, y);
                        if (p != CLR_INVALID) {
                            sumR += GetRValue(p);
                            sumG += GetGValue(p);
                            sumB += GetBValue(p);
                            samples++;
                        }
                    }
                }
                if (samples > 0) {
                    m_data.avgBg = RGB(sumR / samples, sumG / samples, sumB / samples);
                }
                SelectObject(hdcSample, oldBm);
                DeleteDC(hdcSample);
            }
        }
    }

    auto colorLum = [](COLORREF c) {
        return (GetRValue(c) * 299 + GetGValue(c) * 587 + GetBValue(c) * 114) / 1000;
    };

    int lum = colorLum(m_data.avgBg);
    m_data.isDarkSkin = (lum < 128);

    // Guarantee contrasting shadow pair (fixes Контрастная, Стена, Windows)
    int ltLum = colorLum(m_data.shadowLight);
    int dkLum = colorLum(m_data.shadowDark);
    if (!hasLt || !hasDk || abs(ltLum - dkLum) < 35) {
        if (m_data.isDarkSkin) {
            m_data.shadowLight = RGB(68, 76, 92);
            m_data.shadowDark = RGB(28, 32, 42);
        } else {
            m_data.shadowLight = RGB(246, 246, 246);
            m_data.shadowDark = RGB(90, 96, 108);
        }
    } else if (ltLum < dkLum) {
        std::swap(m_data.shadowLight, m_data.shadowDark);
    }

    // Guarantee readable edit & history text contrast
    auto ensureContrast = [&](COLORREF bg, COLORREF& fg) {
        int bL = colorLum(bg);
        int fL = colorLum(fg);
        if (abs(bL - fL) < 85) {
            fg = (bL < 135) ? RGB(248, 248, 252) : RGB(15, 15, 20);
        }
    };
    ensureContrast(m_data.editBg, m_data.editText);
    ensureContrast(m_data.historyBg, m_data.historyText);

    m_data.loaded = true;
    return true;
}

} // namespace UI
