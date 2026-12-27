#pragma once

#include <string>
#include <unordered_map>
#include <vector>

namespace Platform {

struct CurrencyInfo {
    std::wstring code;
    std::wstring name;
    double perUsd = 1.0; // 1 USD = perUsd units of this currency
};

class CurrencyRates {
public:
    static CurrencyRates& Instance();

    void LoadCache();
    void SaveCache() const;
    void RebuildList();
    bool FetchOnline(std::wstring& outMessage);

    double Convert(double amount, const std::wstring& fromCode, const std::wstring& toCode) const;
    double GetRatePerUsd(const std::wstring& code) const;
    std::wstring GetLastUpdated() const { return m_lastUpdated; }
    bool IsUsingFallback() const { return m_usingFallback; }
    const std::vector<CurrencyInfo>& GetSupportedCurrencies() const { return m_currencies; }

    static std::wstring GetCachePath();

private:
    CurrencyRates();
    std::vector<CurrencyInfo> m_currencies;
    std::unordered_map<std::wstring, double> m_ratesPerUsd;
    std::wstring m_lastUpdated;
    bool m_usingFallback = true;

    void InitDefaults();
};

} // namespace Platform
