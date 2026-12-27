#include "OfficeTools.h"
#include "I18n.h"
#include <algorithm>
#include <cmath>
#include <cwctype>
#include <iomanip>
#include <sstream>

namespace Core {
namespace OfficeTools {

static std::wstring ApplyComma(std::wstring s, bool useComma) {
    if (useComma) {
        for (wchar_t& ch : s) {
            if (ch == L'.') ch = L',';
        }
    }
    return s;
}

std::wstring FormatForExcel(const Value& val, bool useComma) {
    if (val.IsError()) return val.errorMsg;
    std::wstring s = val.FormatDec(-1, false);
    return ApplyComma(s, useComma);
}

std::wstring FormatMoney(const Value& val, bool useComma, const std::wstring& suffix) {
    if (val.IsError()) return val.errorMsg;
    Value realVal(val.AsDouble());
    std::wstring s = realVal.FormatDec(2, true);
    s = ApplyComma(s, useComma);
    if (!suffix.empty()) {
        s += L" " + suffix;
    }
    return s;
}

std::wstring FormatAsFormula(const std::wstring& expr) {
    std::wstring s;
    for (size_t i = 0; i < expr.size(); ++i) {
        wchar_t c = expr[i];
        if (c == L' ' || c == L'\u00A0' || c == L'\u2009' || c == L'\u202F') {
            continue;
        }
        if (c == L',' && i > 0 && iswdigit(expr[i - 1]) && i + 1 < expr.size() && iswdigit(expr[i + 1])) {
            s += L'.';
        } else {
            s += c;
        }
    }
    if (s.empty()) return L"";
    if (s[0] != L'=') return L"=" + s;
    return s;
}

static int PluralForm(int64_t n) {
    int64_t a = n % 100;
    if (a >= 11 && a <= 19) return 2;
    int64_t b = n % 10;
    if (b == 1) return 0;
    if (b >= 2 && b <= 4) return 1;
    return 2;
}

static std::wstring TriadToWords(int triad, bool feminine, const wchar_t* forms[3]) {
    if (triad == 0) return L"";
    static const wchar_t* hundreds[] = {
        L"", L"сто", L"двести", L"триста", L"четыреста",
        L"пятьсот", L"шестьсот", L"семьсот", L"восемьсот", L"девятьсот"
    };
    static const wchar_t* tens[] = {
        L"", L"", L"двадцать", L"тридцать", L"сорок",
        L"пятьдесят", L"шестьдесят", L"семьдесят", L"восемьдесят", L"девяносто"
    };
    static const wchar_t* teens[] = {
        L"десять", L"одиннадцать", L"двенадцать", L"тринадцать", L"четырнадцать",
        L"пятнадцать", L"шестнадцать", L"семнадцать", L"восемнадцать", L"девятнадцать"
    };
    static const wchar_t* onesM[] = {
        L"", L"один", L"два", L"три", L"четыре", L"пять", L"шесть", L"семь", L"восемь", L"девять"
    };
    static const wchar_t* onesF[] = {
        L"", L"одна", L"две", L"три", L"четыре", L"пять", L"шесть", L"семь", L"восемь", L"девять"
    };

    std::wstring res;
    auto append = [&](const wchar_t* w) {
        if (!w || !w[0]) return;
        if (!res.empty()) res += L" ";
        res += w;
    };

    append(hundreds[triad / 100]);
    int rem = triad % 100;
    if (rem >= 10 && rem <= 19) {
        append(teens[rem - 10]);
    } else {
        append(tens[rem / 10]);
        int one = rem % 10;
        append(feminine ? onesF[one] : onesM[one]);
    }
    if (forms) {
        append(forms[PluralForm(triad)]);
    }
    return res;
}

static std::wstring IntegerToWords(int64_t n, bool lastFeminine) {
    if (n == 0) return L"ноль";
    static const wchar_t* bilForms[3] = { L"миллиард", L"миллиарда", L"миллиардов" };
    static const wchar_t* milForms[3] = { L"миллион", L"миллиона", L"миллионов" };
    static const wchar_t* thoForms[3] = { L"тысяча", L"тысячи", L"тысяч" };

    std::vector<std::wstring> parts;
    int64_t tril = n / 1000000000000LL;
    int64_t bil = (n / 1000000000LL) % 1000;
    int64_t mil = (n / 1000000LL) % 1000;
    int64_t tho = (n / 1000LL) % 1000;
    int64_t uni = n % 1000;

    if (tril > 0) {
        static const wchar_t* trilForms[3] = { L"триллион", L"триллиона", L"триллионов" };
        parts.push_back(TriadToWords(static_cast<int>(tril % 1000), false, trilForms));
    }
    if (bil > 0) parts.push_back(TriadToWords(static_cast<int>(bil), false, bilForms));
    if (mil > 0) parts.push_back(TriadToWords(static_cast<int>(mil), false, milForms));
    if (tho > 0) parts.push_back(TriadToWords(static_cast<int>(tho), true, thoForms));
    if (uni > 0) parts.push_back(TriadToWords(static_cast<int>(uni), lastFeminine, nullptr));

    std::wstring out;
    for (size_t i = 0; i < parts.size(); ++i) {
        if (i > 0) out += L" ";
        out += parts[i];
    }
    return out;
}

std::wstring NumberToRussianWords(double amount, WordsCurrency currency) {
    if (!std::isfinite(amount)) return L"Некорректное число";
    bool neg = amount < 0.0;
    double absVal = std::abs(amount);
    if (absVal > 999999999999999.0) return L"Слишком большое число";

    int64_t totalCents = static_cast<int64_t>(std::llround(absVal * 100.0));
    int64_t intPart = totalCents / 100;
    int fracPart = static_cast<int>(totalCents % 100);

    std::wstring out;
    if (neg) out += L"минус ";

    if (currency == WordsCurrency::None) {
        out += IntegerToWords(intPart, fracPart > 0);
        if (fracPart > 0) {
            static const wchar_t* celForms[3] = { L"целая", L"целых", L"целых" };
            static const wchar_t* sotForms[3] = { L"сотая", L"сотых", L"сотых" };
            out += L" ";
            out += celForms[PluralForm(intPart)];
            out += L" ";
            out += IntegerToWords(fracPart, true);
            out += L" ";
            out += sotForms[PluralForm(fracPart)];
        }
    } else {
        static const wchar_t* rubForms[3] = { L"рубль", L"рубля", L"рублей" };
        static const wchar_t* kopForms[3] = { L"копейка", L"копейки", L"копеек" };
        static const wchar_t* kztForms[3] = { L"тенге", L"тенге", L"тенге" };
        static const wchar_t* tiynForms[3] = { L"тиын", L"тиына", L"тиынов" };
        static const wchar_t* usdForms[3] = { L"доллар США", L"доллара США", L"долларов США" };
        static const wchar_t* eurForms[3] = { L"евро", L"евро", L"евро" };
        static const wchar_t* centForms[3] = { L"цент", L"цента", L"центов" };
        static const wchar_t* cnyForms[3] = { L"юань", L"юаня", L"юаней" };
        static const wchar_t* fenForms[3] = { L"фэнь", L"фэня", L"фэней" };
        static const wchar_t* bynForms[3] = { L"белорусский рубль", L"белорусских рубля", L"белорусских рублей" };
        static const wchar_t* uahForms[3] = { L"гривна", L"гривны", L"гривен" };
        static const wchar_t* uzsForms[3] = { L"узбекский сум", L"узбекских сума", L"узбекских сумов" };
        static const wchar_t* tiyinForms[3] = { L"тийин", L"тийина", L"тийинов" };
        static const wchar_t* kgsForms[3] = { L"киргизский сом", L"киргизских сома", L"киргизских сомов" };
        static const wchar_t* tyiynForms[3] = { L"тыйын", L"тыйына", L"тыйынов" };
        static const wchar_t* gbpForms[3] = { L"фунт стерлингов", L"фунта стерлингов", L"фунтов стерлингов" };
        static const wchar_t* penceForms[3] = { L"пенс", L"пенса", L"пенсов" };
        static const wchar_t* aedForms[3] = { L"дирхам ОАЭ", L"дирхама ОАЭ", L"дирхамов ОАЭ" };
        static const wchar_t* filsForms[3] = { L"филс", L"филса", L"филсов" };
        static const wchar_t* tryForms[3] = { L"турецкая лира", L"турецкие лиры", L"турецких лир" };
        static const wchar_t* kurusForms[3] = { L"куруш", L"куруша", L"курушей" };

        const wchar_t** mainForms = rubForms;
        const wchar_t** subForms = kopForms;
        bool mainFem = false;
        switch (currency) {
            case WordsCurrency::KZT: mainForms = kztForms; subForms = tiynForms; break;
            case WordsCurrency::USD: mainForms = usdForms; subForms = centForms; break;
            case WordsCurrency::EUR: mainForms = eurForms; subForms = centForms; break;
            case WordsCurrency::CNY: mainForms = cnyForms; subForms = fenForms; break;
            case WordsCurrency::BYN: mainForms = bynForms; subForms = kopForms; break;
            case WordsCurrency::UAH: mainForms = uahForms; subForms = kopForms; mainFem = true; break;
            case WordsCurrency::UZS: mainForms = uzsForms; subForms = tiyinForms; break;
            case WordsCurrency::KGS: mainForms = kgsForms; subForms = tyiynForms; break;
            case WordsCurrency::GBP: mainForms = gbpForms; subForms = penceForms; break;
            case WordsCurrency::AED: mainForms = aedForms; subForms = filsForms; break;
            case WordsCurrency::TRY: mainForms = tryForms; subForms = kurusForms; mainFem = true; break;
            default: break;
        }

        out += IntegerToWords(intPart, mainFem);
        out += L" ";
        out += mainForms[PluralForm(intPart)];

        wchar_t fracBuf[8];
        swprintf_s(fracBuf, L"%02d", fracPart);
        out += L" ";
        out += fracBuf;
        out += L" ";
        out += subForms[PluralForm(fracPart)];
    }

    if (!out.empty()) {
        // Capitalize first letter (Russian Cyrillic supported by towupper with locale or explicit map)
        if (out[0] >= L'а' && out[0] <= L'я') out[0] = static_cast<wchar_t>(out[0] - (L'а' - L'А'));
        else if (out[0] == L'ё') out[0] = L'Ё';
        else out[0] = towupper(out[0]);
    }
    return out;
}

static std::wstring TriadToEnglishWords(int triad) {
    if (triad == 0) return L"";
    static const wchar_t* ones[] = {
        L"", L"one", L"two", L"three", L"four", L"five", L"six", L"seven", L"eight", L"nine",
        L"ten", L"eleven", L"twelve", L"thirteen", L"fourteen", L"fifteen", L"sixteen",
        L"seventeen", L"eighteen", L"nineteen"
    };
    static const wchar_t* tens[] = {
        L"", L"", L"twenty", L"thirty", L"forty", L"fifty", L"sixty", L"seventy", L"eighty", L"ninety"
    };
    std::wstring res;
    int h = triad / 100;
    int rem = triad % 100;
    if (h > 0) {
        res += ones[h];
        res += L" hundred";
    }
    if (rem > 0) {
        if (!res.empty()) res += L" ";
        if (rem < 20) {
            res += ones[rem];
        } else {
            res += tens[rem / 10];
            if (rem % 10 > 0) {
                res += L"-";
                res += ones[rem % 10];
            }
        }
    }
    return res;
}

static std::wstring IntegerToEnglishWords(int64_t n) {
    if (n == 0) return L"zero";
    static const wchar_t* scales[] = { L"", L"thousand", L"million", L"billion", L"trillion" };
    std::vector<std::wstring> parts;
    int scaleIdx = 0;
    while (n > 0 && scaleIdx < 5) {
        int triad = static_cast<int>(n % 1000);
        if (triad > 0) {
            std::wstring chunk = TriadToEnglishWords(triad);
            if (scaleIdx > 0) {
                chunk += L" ";
                chunk += scales[scaleIdx];
            }
            parts.push_back(chunk);
        }
        n /= 1000;
        scaleIdx++;
    }
    std::wstring out;
    for (int i = static_cast<int>(parts.size()) - 1; i >= 0; --i) {
        if (!out.empty()) out += L" ";
        out += parts[i];
    }
    return out;
}

std::wstring NumberToEnglishWords(double amount, WordsCurrency currency) {
    if (!std::isfinite(amount)) return L"Invalid number";
    bool neg = amount < 0.0;
    double absVal = std::abs(amount);
    if (absVal > 999999999999999.0) return L"Number is too large";

    int64_t totalCents = static_cast<int64_t>(std::llround(absVal * 100.0));
    int64_t intPart = totalCents / 100;
    int fracPart = static_cast<int>(totalCents % 100);

    std::wstring out;
    if (neg) out += L"minus ";
    out += IntegerToEnglishWords(intPart);

    if (currency == WordsCurrency::None) {
        if (fracPart > 0) {
            out += L" point ";
            if (fracPart < 10) out += L"zero ";
            out += IntegerToEnglishWords(fracPart);
        }
    } else {
        struct CurNames { const wchar_t* s; const wchar_t* p; const wchar_t* subS; const wchar_t* subP; };
        static const CurNames names[] = {
            { L"", L"", L"", L"" },
            { L"ruble", L"rubles", L"kopeck", L"kopecks" },
            { L"tenge", L"tenge", L"tiyn", L"tiyn" },
            { L"US dollar", L"US dollars", L"cent", L"cents" },
            { L"euro", L"euros", L"cent", L"cents" },
            { L"yuan", L"yuan", L"fen", L"fen" },
            { L"Belarusian ruble", L"Belarusian rubles", L"kopeck", L"kopecks" },
            { L"hryvnia", L"hryvnias", L"kopeck", L"kopecks" },
            { L"Uzbek sum", L"Uzbek sums", L"tiyin", L"tiyin" },
            { L"Kyrgyz som", L"Kyrgyz soms", L"tyiyn", L"tyiyn" },
            { L"pound sterling", L"pounds sterling", L"penny", L"pence" },
            { L"UAE dirham", L"UAE dirhams", L"fils", L"fils" },
            { L"Turkish lira", L"Turkish liras", L"kurus", L"kurus" }
        };
        int idx = static_cast<int>(currency);
        if (idx < 1 || idx > 12) idx = 1;
        out += L" ";
        out += (intPart == 1) ? names[idx].s : names[idx].p;
        wchar_t fracBuf[8];
        swprintf_s(fracBuf, L"%02d", fracPart);
        out += L" ";
        out += fracBuf;
        out += L" ";
        out += (fracPart == 1) ? names[idx].subS : names[idx].subP;
    }

    if (!out.empty()) out[0] = towupper(out[0]);
    return out;
}

std::wstring NumberToWords(double amount, WordsCurrency currency) {
    return I18n::IsEn() ? NumberToEnglishWords(amount, currency)
                        : NumberToRussianWords(amount, currency);
}

std::vector<double> ParseNumbersColumn(const std::wstring& text) {
    std::vector<double> result;
    std::wstring token;

    auto flush = [&]() {
        if (token.empty()) return;
        std::wstring cleaned;
        bool hasSign = false;
        for (size_t i = 0; i < token.size(); ++i) {
            wchar_t c = token[i];
            if (iswdigit(c) || c == L'.' || c == L',') {
                cleaned += c;
            } else if ((c == L'-' || c == L'\u2212') && cleaned.empty() && !hasSign) {
                cleaned += L'-';
                hasSign = true;
            } else if (c == L'+' && cleaned.empty() && !hasSign) {
                hasSign = true;
            }
        }
        token.clear();
        if (cleaned.empty() || cleaned == L"-") return;

        size_t lastDot = cleaned.rfind(L'.');
        size_t lastComma = cleaned.rfind(L',');
        if (lastDot != std::wstring::npos && lastComma != std::wstring::npos) {
            wchar_t dec = (lastDot > lastComma) ? L'.' : L',';
            std::wstring norm;
            for (wchar_t c : cleaned) {
                if (c == dec) norm += L'.';
                else if (c != L'.' && c != L',') norm += c;
            }
            cleaned = norm;
        } else if (lastComma != std::wstring::npos) {
            size_t count = std::count(cleaned.begin(), cleaned.end(), L',');
            if (count == 1) {
                cleaned[lastComma] = L'.';
            } else {
                cleaned.erase(std::remove(cleaned.begin(), cleaned.end(), L','), cleaned.end());
            }
        } else if (lastDot != std::wstring::npos) {
            size_t count = std::count(cleaned.begin(), cleaned.end(), L'.');
            if (count > 1) {
                cleaned.erase(std::remove(cleaned.begin(), cleaned.end(), L'.'), cleaned.end());
            }
        }

        try {
            size_t pos = 0;
            double v = std::stod(cleaned, &pos);
            if (pos > 0 && std::isfinite(v)) {
                result.push_back(v);
            }
        } catch (...) {
        }
    };

    for (wchar_t c : text) {
        if (c == L'\r' || c == L'\n' || c == L'\t' || c == L';') {
            flush();
        } else {
            token += c;
        }
    }
    flush();
    return result;
}

ColumnStats ComputeColumnStats(const std::vector<double>& nums) {
    ColumnStats st;
    if (nums.empty()) return st;
    st.valid = true;
    st.count = nums.size();
    st.minVal = nums[0];
    st.maxVal = nums[0];
    for (double v : nums) {
        st.sum += v;
        if (v < st.minVal) st.minVal = v;
        if (v > st.maxVal) st.maxVal = v;
    }
    st.avg = st.sum / static_cast<double>(st.count);

    std::vector<double> sorted = nums;
    std::sort(sorted.begin(), sorted.end());
    size_t mid = sorted.size() / 2;
    if (sorted.size() % 2 == 1) {
        st.median = sorted[mid];
    } else {
        st.median = (sorted[mid - 1] + sorted[mid]) * 0.5;
    }
    return st;
}

std::wstring BuildVatTableTsv(double amount, double vatRatePercent, bool amountIncludesVat, bool useComma) {
    double rate = vatRatePercent / 100.0;
    double net = amountIncludesVat ? (amount / (1.0 + rate)) : amount;
    double vat = amountIncludesVat ? (amount - net) : (net * rate);
    double gross = net + vat;

    auto fmt = [&](double v) {
        return ApplyComma(Value(v).FormatDec(2, false), useComma);
    };

    std::wstring rateStr = ApplyComma(Value(vatRatePercent).FormatDec(-1, false), useComma);
    std::wstringstream wss;
    wss << I18n::Tr(L"Показатель\tСумма\r\n", L"Item\tAmount\r\n")
        << I18n::Tr(L"Сумма без НДС\t", L"Net (excl. VAT)\t") << fmt(net) << L"\r\n"
        << I18n::Tr(L"НДС (", L"VAT (") << rateStr << L"%)\t" << fmt(vat) << L"\r\n"
        << I18n::Tr(L"Итого с НДС\t", L"Total (incl. VAT)\t") << fmt(gross);
    return wss.str();
}

} // namespace OfficeTools
} // namespace Core
