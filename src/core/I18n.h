#pragma once

#include <string>

namespace I18n {

enum class Lang {
    Ru = 0,
    En = 1
};

Lang GetLang();
void SetLang(Lang lang);
bool IsEn();
Lang DetectSystemLang();

inline const wchar_t* Tr(const wchar_t* ru, const wchar_t* en) {
    return IsEn() ? en : ru;
}

inline std::wstring TrS(const wchar_t* ru, const wchar_t* en) {
    return IsEn() ? en : ru;
}

std::wstring TranslateUdfCategory(const std::wstring& ruCat);
std::wstring TranslateUdfDescription(const std::wstring& ruDesc);

} // namespace I18n
