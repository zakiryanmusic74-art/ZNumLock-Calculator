#include "CurrencyRates.h"
#include "../core/AppVersion.h"
#include "../core/I18n.h"
#include <windows.h>
#include <winhttp.h>
#include <sstream>

namespace Platform {

CurrencyRates& CurrencyRates::Instance() {
    static CurrencyRates inst;
    return inst;
}

CurrencyRates::CurrencyRates() {
    InitDefaults();
    LoadCache();
}

std::wstring CurrencyRates::GetCachePath() {
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    std::wstring s = path;
    size_t pos = s.rfind(L'\\');
    if (pos != std::wstring::npos) return s.substr(0, pos) + L"\\currency_cache.ini";
    return L"currency_cache.ini";
}

void CurrencyRates::InitDefaults() {
    m_ratesPerUsd = {
        { L"USD", 1.0 },
        { L"EUR", 0.92 },
        { L"RUB", 92.0 },
        { L"KZT", 495.0 },
        { L"CNY", 7.25 },
        { L"BYN", 3.28 },
        { L"UAH", 41.5 },
        { L"UZS", 12800.0 },
        { L"KGS", 87.0 },
        { L"GBP", 0.79 },
        { L"AED", 3.6725 },
        { L"TRY", 35.0 }
    };
    m_lastUpdated = L"";
    m_usingFallback = true;
    RebuildList();
}

void CurrencyRates::RebuildList() {
    static const struct { const wchar_t* code; const wchar_t* nameRu; const wchar_t* nameEn; } meta[] = {
        { L"USD", L"USD — Доллар США", L"USD — US Dollar" },
        { L"EUR", L"EUR — Евро", L"EUR — Euro" },
        { L"RUB", L"RUB — Российский рубль", L"RUB — Russian Ruble" },
        { L"KZT", L"KZT — Казахстанский тенге", L"KZT — Kazakhstani Tenge" },
        { L"CNY", L"CNY — Китайский юань", L"CNY — Chinese Yuan" },
        { L"BYN", L"BYN — Белорусский рубль", L"BYN — Belarusian Ruble" },
        { L"UAH", L"UAH — Украинская гривна", L"UAH — Ukrainian Hryvnia" },
        { L"UZS", L"UZS — Узбекский сум", L"UZS — Uzbekistani Sum" },
        { L"KGS", L"KGS — Киргизский сом", L"KGS — Kyrgyzstani Som" },
        { L"GBP", L"GBP — Фунт стерлингов", L"GBP — British Pound" },
        { L"AED", L"AED — Дирхам ОАЭ", L"AED — UAE Dirham" },
        { L"TRY", L"TRY — Турецкая лира", L"TRY — Turkish Lira" }
    };
    if (m_usingFallback) {
        m_lastUpdated = I18n::Tr(L"Базовые офлайн-курсы (нажмите «Обновить»)", L"Default offline rates (click Refresh)");
    }
    m_currencies.clear();
    for (const auto& m : meta) {
        auto it = m_ratesPerUsd.find(m.code);
        double rate = (it != m_ratesPerUsd.end()) ? it->second : 1.0;
        m_currencies.push_back({ m.code, I18n::Tr(m.nameRu, m.nameEn), rate });
    }
}

void CurrencyRates::LoadCache() {
    std::wstring path = GetCachePath();
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) return;

    wchar_t dateBuf[128] = {};
    GetPrivateProfileStringW(L"Meta", L"LastUpdated", L"", dateBuf, 128, path.c_str());
    if (dateBuf[0] != L'\0') {
        m_lastUpdated = dateBuf;
        m_usingFallback = false;
    }

    for (auto& pair : m_ratesPerUsd) {
        wchar_t valBuf[64] = {};
        GetPrivateProfileStringW(L"Rates", pair.first.c_str(), L"", valBuf, 64, path.c_str());
        if (valBuf[0] != L'\0') {
            try {
                double v = std::stod(valBuf);
                if (v > 0.0) pair.second = v;
            } catch (...) {}
        }
    }
    RebuildList();
}

void CurrencyRates::SaveCache() const {
    std::wstring path = GetCachePath();
    WritePrivateProfileStringW(L"Meta", L"LastUpdated", m_lastUpdated.c_str(), path.c_str());
    for (const auto& pair : m_ratesPerUsd) {
        WritePrivateProfileStringW(L"Rates", pair.first.c_str(), std::to_wstring(pair.second).c_str(), path.c_str());
    }
}

static bool ExtractJsonRate(const std::string& json, const char* code, double& outVal) {
    std::string needle = std::string("\"") + code + "\":";
    size_t pos = json.find(needle);
    if (pos == std::string::npos) return false;
    pos += needle.size();
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t')) pos++;
    size_t end = pos;
    while (end < json.size() && (isdigit((unsigned char)json[end]) || json[end] == '.' || json[end] == '-' || json[end] == 'e' || json[end] == 'E' || json[end] == '+')) {
        end++;
    }
    if (end <= pos) return false;
    try {
        double v = std::stod(json.substr(pos, end - pos));
        if (v > 0.0) {
            outVal = v;
            return true;
        }
    } catch (...) {}
    return false;
}

bool CurrencyRates::FetchOnline(std::wstring& outMessage) {
    HINTERNET hSession = WinHttpOpen(L"ZNumLockCalc/" APP_VERSION_STR, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                     WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSession) {
        outMessage = I18n::Tr(L"Не удалось инициализировать WinHTTP.", L"Failed to initialize WinHTTP.");
        return false;
    }

    WinHttpSetTimeouts(hSession, 4000, 4000, 4000, 4000);

    HINTERNET hConnect = WinHttpConnect(hSession, L"open.er-api.com", INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!hConnect) {
        WinHttpCloseHandle(hSession);
        outMessage = I18n::Tr(L"Нет подключения к серверу курсов валют.", L"Cannot connect to exchange rate server.");
        return false;
    }

    HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET", L"/v6/latest/USD", nullptr,
                                            WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                            WINHTTP_FLAG_SECURE);
    if (!hRequest) {
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        outMessage = I18n::Tr(L"Не удалось создать HTTPS-запрос.", L"Failed to create HTTPS request.");
        return false;
    }

    std::string body;
    bool ok = false;
    if (WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
        WinHttpReceiveResponse(hRequest, nullptr)) {
        DWORD status = 0, sz = sizeof(status);
        WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                            WINHTTP_HEADER_NAME_BY_INDEX, &status, &sz, WINHTTP_NO_HEADER_INDEX);
        if (status == 200) {
            DWORD avail = 0;
            while (WinHttpQueryDataAvailable(hRequest, &avail) && avail > 0) {
                std::string chunk(avail, 0);
                DWORD read = 0;
                if (WinHttpReadData(hRequest, &chunk[0], avail, &read) && read > 0) {
                    body.append(chunk.data(), read);
                } else {
                    break;
                }
            }
            ok = !body.empty();
        }
    }

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);

    if (!ok) {
        outMessage = I18n::Tr(
            L"Не удалось получить курсы (нет интернета или прокси). Используется локальный кэш.",
            L"Failed to fetch rates (no internet or proxy issue). Using local cache.");
        return false;
    }

    size_t ratesPos = body.find("\"rates\"");
    if (ratesPos == std::string::npos) {
        outMessage = I18n::Tr(
            L"Неожиданный ответ сервера. Используется локальный кэш.",
            L"Unexpected server response. Using local cache.");
        return false;
    }
    std::string ratesJson = body.substr(ratesPos);

    int updated = 0;
    const char* codes[] = { "USD", "EUR", "RUB", "KZT", "CNY", "BYN", "UAH", "UZS", "KGS", "GBP", "AED", "TRY" };
    for (const char* c : codes) {
        double v = 0.0;
        if (ExtractJsonRate(ratesJson, c, v)) {
            std::wstring wc;
            for (const char* p = c; *p; ++p) wc += static_cast<wchar_t>(*p);
            m_ratesPerUsd[wc] = v;
            updated++;
        }
    }

    if (updated == 0) {
        outMessage = I18n::Tr(L"Не удалось разобрать курсы из ответа сервера.", L"Failed to parse exchange rates from server response.");
        return false;
    }

    SYSTEMTIME st;
    GetLocalTime(&st);
    wchar_t dateBuf[64];
    swprintf_s(dateBuf, L"%02d.%02d.%04d %02d:%02d", st.wDay, st.wMonth, st.wYear, st.wHour, st.wMinute);
    m_lastUpdated = dateBuf;
    m_usingFallback = false;
    RebuildList();
    SaveCache();

    outMessage = I18n::TrS(L"Курсы успешно обновлены (", L"Rates updated (") +
                 std::to_wstring(updated) +
                 I18n::TrS(L" валют) — ", L" currencies) — ") + m_lastUpdated;
    return true;
}

double CurrencyRates::GetRatePerUsd(const std::wstring& code) const {
    auto it = m_ratesPerUsd.find(code);
    return (it != m_ratesPerUsd.end()) ? it->second : 1.0;
}

double CurrencyRates::Convert(double amount, const std::wstring& fromCode, const std::wstring& toCode) const {
    double fromRate = GetRatePerUsd(fromCode);
    double toRate = GetRatePerUsd(toCode);
    if (fromRate <= 0.0) return amount;
    return (amount / fromRate) * toRate;
}

} // namespace Platform
