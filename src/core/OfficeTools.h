#pragma once

#include "Value.h"
#include <string>
#include <vector>

namespace Core {

enum class WordsCurrency {
    None = 0,
    RUB = 1,
    KZT = 2,
    USD = 3,
    EUR = 4,
    CNY = 5,
    BYN = 6,
    UAH = 7,
    UZS = 8,
    KGS = 9,
    GBP = 10,
    AED = 11,
    TRY = 12
};

struct ColumnStats {
    size_t count = 0;
    double sum = 0.0;
    double avg = 0.0;
    double minVal = 0.0;
    double maxVal = 0.0;
    double median = 0.0;
    bool valid = false;
};

namespace OfficeTools {

std::wstring FormatForExcel(const Value& val, bool useComma);
std::wstring FormatMoney(const Value& val, bool useComma, const std::wstring& suffix);
std::wstring FormatAsFormula(const std::wstring& expr);
std::wstring NumberToRussianWords(double amount, WordsCurrency currency);
std::wstring NumberToEnglishWords(double amount, WordsCurrency currency);
std::wstring NumberToWords(double amount, WordsCurrency currency);
std::vector<double> ParseNumbersColumn(const std::wstring& text);
ColumnStats ComputeColumnStats(const std::vector<double>& nums);
std::wstring BuildVatTableTsv(double amount, double vatRatePercent, bool amountIncludesVat, bool useComma);

} // namespace OfficeTools

} // namespace Core
