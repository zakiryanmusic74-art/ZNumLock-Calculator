#include "Value.h"
#include "I18n.h"
#include <algorithm>
#include <bitset>
#include <cmath>

namespace Core {

std::wstring Value::ToRoman(int64_t num) {
    if (num <= 0 || num > 3999) return L"";
    struct Rom { int val; const wchar_t* sym; } roms[] = {
        {1000, L"M"}, {900, L"CM"}, {500, L"D"}, {400, L"CD"},
        {100, L"C"}, {90, L"XC"}, {50, L"L"}, {40, L"XL"},
        {10, L"X"}, {9, L"IX"}, {5, L"V"}, {4, L"IV"}, {1, L"I"}
    };
    std::wstring result;
    for (const auto& r : roms) {
        while (num >= r.val) {
            result += r.sym;
            num -= r.val;
        }
    }
    return result;
}

int64_t Value::FromRoman(const std::wstring& roman) {
    auto valOf = [](wchar_t c) -> int {
        switch (towupper(c)) {
            case L'I': return 1;
            case L'V': return 5;
            case L'X': return 10;
            case L'L': return 50;
            case L'C': return 100;
            case L'D': return 500;
            case L'M': return 1000;
            default: return 0;
        }
    };
    int64_t total = 0;
    int prev = 0;
    for (int i = static_cast<int>(roman.size()) - 1; i >= 0; --i) {
        int cur = valOf(roman[i]);
        if (cur == 0) return 0;
        if (cur < prev) total -= cur;
        else total += cur;
        prev = cur;
    }
    return total;
}

std::wstring Value::FormatTime() const {
    double totalSec = (type == ValueType::Time) ? timeSeconds : AsDouble();
    bool neg = totalSec < 0;
    totalSec = std::abs(totalSec);
    int64_t secTotal = static_cast<int64_t>(totalSec + 0.5);
    int64_t hours = secTotal / 3600;
    int64_t mins = (secTotal % 3600) / 60;
    int64_t secs = secTotal % 60;

    std::wstringstream wss;
    if (neg) wss << L"-";
    if (hours > 0) {
        wss << hours << L":" 
            << std::setfill(L'0') << std::setw(2) << mins << L":" 
            << std::setfill(L'0') << std::setw(2) << secs;
    } else {
        wss << mins << L":" 
            << std::setfill(L'0') << std::setw(2) << secs;
    }
    return wss.str();
}

std::wstring Value::FormatDec(int precision, bool groupDigits) const {
    if (type == ValueType::Error) return errorMsg;
    if (type == ValueType::String) return strVal;
    if (type == ValueType::Time) return FormatTime();
    if (type == ValueType::Boolean) return boolVal ? L"True" : L"False";

    if (type == ValueType::Integer) {
        std::wstring s = std::to_wstring(intVal);
        if (groupDigits && s.length() > 3) {
            std::wstring res;
            int count = 0;
            int start = (s[0] == L'-') ? 1 : 0;
            for (int i = static_cast<int>(s.length()) - 1; i >= start; --i) {
                if (count > 0 && count % 3 == 0) res.insert(res.begin(), L' ');
                res.insert(res.begin(), s[i]);
                count++;
            }
            if (start == 1) res.insert(res.begin(), L'-');
            return res;
        }
        return s;
    }

    // Real
    double v = realVal;
    if (std::isnan(v)) return L"NaN";
    if (std::isinf(v)) return (v < 0) ? L"-Infinity" : L"Infinity";

    std::wstringstream wss;
    if (precision >= 0) {
        wss << std::fixed << std::setprecision(precision) << v;
    } else {
        // High precision without trailing zeros
        wss << std::setprecision(14) << v;
    }
    std::wstring s = wss.str();

    // Clean trailing zeros if scientific not active and precision not fixed
    if (precision < 0 && s.find(L'.') != std::wstring::npos && s.find(L'e') == std::wstring::npos) {
        while (s.back() == L'0') s.pop_back();
        if (s.back() == L'.') s.pop_back();
    }

    if (groupDigits) {
        size_t dotPos = s.find(L'.');
        std::wstring intPart = (dotPos == std::wstring::npos) ? s : s.substr(0, dotPos);
        std::wstring fracPart = (dotPos == std::wstring::npos) ? L"" : s.substr(dotPos);
        
        int start = (intPart[0] == L'-') ? 1 : 0;
        std::wstring res;
        int count = 0;
        for (int i = static_cast<int>(intPart.length()) - 1; i >= start; --i) {
            if (count > 0 && count % 3 == 0) res.insert(res.begin(), L' ');
            res.insert(res.begin(), intPart[i]);
            count++;
        }
        if (start == 1) res.insert(res.begin(), L'-');
        return res + fracPart;
    }

    return s;
}

std::wstring Value::FormatHex() const {
    if (type == ValueType::Error) return errorMsg;
    uint64_t val = static_cast<uint64_t>(AsInt64());
    std::wstringstream wss;
    wss << L"0x" << std::uppercase << std::hex << val;
    return wss.str();
}

std::wstring Value::FormatBin() const {
    if (type == ValueType::Error) return errorMsg;
    uint64_t val = static_cast<uint64_t>(AsInt64());
    if (val == 0) return L"0b0";
    
    std::wstring raw;
    while (val > 0) {
        raw += (val & 1) ? L'1' : L'0';
        val >>= 1;
    }
    std::reverse(raw.begin(), raw.end());
    
    // Group by 4 bits
    std::wstring formatted;
    int len = static_cast<int>(raw.length());
    int firstGroup = len % 4;
    if (firstGroup == 0) firstGroup = 4;
    
    formatted = raw.substr(0, firstGroup);
    for (int i = firstGroup; i < len; i += 4) {
        formatted += L' ';
        formatted += raw.substr(i, 4);
    }
    return L"0b" + formatted;
}

std::wstring Value::FormatOct() const {
    if (type == ValueType::Error) return errorMsg;
    uint64_t val = static_cast<uint64_t>(AsInt64());
    std::wstringstream wss;
    wss << L"0o" << std::oct << val;
    return wss.str();
}

std::wstring Value::FormatRoman() const {
    if (type == ValueType::Error) return errorMsg;
    int64_t n = AsInt64();
    if (n <= 0 || n > 3999) return L"N/A (1..3999)";
    return ToRoman(n);
}

std::wstring Value::FormatSci(int precision) const {
    if (type == ValueType::Error) return errorMsg;
    std::wstringstream wss;
    wss << std::scientific << std::setprecision(precision) << AsDouble();
    return wss.str();
}

std::wstring Value::ToString() const {
    return FormatDec();
}

Value Value::operator+(const Value& other) const {
    if (IsError()) return *this;
    if (other.IsError()) return other;

    if (type == ValueType::String || other.type == ValueType::String) {
        return Value(ToString() + other.ToString());
    }
    if (type == ValueType::Time && other.type == ValueType::Time) {
        return Value::MakeTime(timeSeconds + other.timeSeconds);
    }
    if (type == ValueType::Time) {
        return Value::MakeTime(timeSeconds + other.AsDouble());
    }
    if (other.type == ValueType::Time) {
        return Value::MakeTime(AsDouble() + other.timeSeconds);
    }
    if (type == ValueType::Integer && other.type == ValueType::Integer) {
        return Value(intVal + other.intVal);
    }
    return Value(AsDouble() + other.AsDouble());
}

Value Value::operator-(const Value& other) const {
    if (IsError()) return *this;
    if (other.IsError()) return other;

    if (type == ValueType::Time && other.type == ValueType::Time) {
        return Value::MakeTime(timeSeconds - other.timeSeconds);
    }
    if (type == ValueType::Time) {
        return Value::MakeTime(timeSeconds - other.AsDouble());
    }
    if (type == ValueType::Integer && other.type == ValueType::Integer) {
        return Value(intVal - other.intVal);
    }
    return Value(AsDouble() - other.AsDouble());
}

Value Value::operator*(const Value& other) const {
    if (IsError()) return *this;
    if (other.IsError()) return other;

    if (type == ValueType::Time) {
        return Value::MakeTime(timeSeconds * other.AsDouble());
    }
    if (other.type == ValueType::Time) {
        return Value::MakeTime(AsDouble() * other.timeSeconds);
    }
    if (type == ValueType::Integer && other.type == ValueType::Integer) {
        return Value(intVal * other.intVal);
    }
    return Value(AsDouble() * other.AsDouble());
}

Value Value::operator/(const Value& other) const {
    if (IsError()) return *this;
    if (other.IsError()) return other;

    double denom = other.AsDouble();
    if (std::abs(denom) < 1e-15) {
        return Value::MakeError(I18n::Tr(L"Деление на ноль", L"Division by zero"));
    }
    if (type == ValueType::Time && other.type == ValueType::Time) {
        return Value(timeSeconds / other.timeSeconds);
    }
    if (type == ValueType::Time) {
        return Value::MakeTime(timeSeconds / denom);
    }
    return Value(AsDouble() / denom);
}

Value Value::operator%(const Value& other) const {
    return Mod(other);
}

Value Value::Pow(const Value& other) const {
    if (IsError()) return *this;
    if (other.IsError()) return other;

    double base = AsDouble();
    double exp = other.AsDouble();
    if (base < 0 && std::floor(exp) != exp) {
        return Value::MakeError(I18n::Tr(L"Отрицательное число в дробной степени", L"Negative base with fractional exponent"));
    }
    return Value(std::pow(base, exp));
}

Value Value::Div(const Value& other) const {
    if (IsError()) return *this;
    if (other.IsError()) return other;
    int64_t b = other.AsInt64();
    if (b == 0) return Value::MakeError(I18n::Tr(L"Деление на ноль в div", L"Division by zero in div"));
    return Value(AsInt64() / b);
}

Value Value::Mod(const Value& other) const {
    if (IsError()) return *this;
    if (other.IsError()) return other;
    int64_t b = other.AsInt64();
    if (b == 0) return Value::MakeError(I18n::Tr(L"Деление на ноль в mod", L"Division by zero in mod"));
    return Value(AsInt64() % b);
}

Value Value::BitAnd(const Value& other) const {
    if (IsError()) return *this;
    if (other.IsError()) return other;
    return Value(AsInt64() & other.AsInt64());
}

Value Value::BitOr(const Value& other) const {
    if (IsError()) return *this;
    if (other.IsError()) return other;
    return Value(AsInt64() | other.AsInt64());
}

Value Value::BitXor(const Value& other) const {
    if (IsError()) return *this;
    if (other.IsError()) return other;
    return Value(AsInt64() ^ other.AsInt64());
}

Value Value::BitNot() const {
    if (IsError()) return *this;
    return Value(~AsInt64());
}

Value Value::Shl(const Value& other) const {
    if (IsError()) return *this;
    if (other.IsError()) return other;
    int64_t shift = other.AsInt64();
    if (shift < 0 || shift > 63) return Value(static_cast<int64_t>(0));
    return Value(AsInt64() << shift);
}

Value Value::Shr(const Value& other) const {
    if (IsError()) return *this;
    if (other.IsError()) return other;
    int64_t shift = other.AsInt64();
    if (shift < 0 || shift > 63) return Value(static_cast<int64_t>(0));
    return Value(AsInt64() >> shift);
}

Value Value::LogAnd(const Value& other) const {
    if (IsError()) return *this;
    if (other.IsError()) return other;
    return Value(AsBool() && other.AsBool());
}

Value Value::LogOr(const Value& other) const {
    if (IsError()) return *this;
    if (other.IsError()) return other;
    return Value(AsBool() || other.AsBool());
}

Value Value::LogNot() const {
    if (IsError()) return *this;
    return Value(!AsBool());
}

Value Value::CmpEq(const Value& other) const {
    if (IsError()) return *this;
    if (other.IsError()) return other;
    if (type == ValueType::String || other.type == ValueType::String) {
        return Value(ToString() == other.ToString());
    }
    return Value(std::abs(AsDouble() - other.AsDouble()) < 1e-12);
}

Value Value::CmpNeq(const Value& other) const {
    Value eq = CmpEq(other);
    return Value(!eq.AsBool());
}

Value Value::CmpLt(const Value& other) const {
    if (IsError()) return *this;
    if (other.IsError()) return other;
    return Value(AsDouble() < other.AsDouble());
}

Value Value::CmpLte(const Value& other) const {
    if (IsError()) return *this;
    if (other.IsError()) return other;
    return Value(AsDouble() <= other.AsDouble());
}

Value Value::CmpGt(const Value& other) const {
    if (IsError()) return *this;
    if (other.IsError()) return other;
    return Value(AsDouble() > other.AsDouble());
}

Value Value::CmpGte(const Value& other) const {
    if (IsError()) return *this;
    if (other.IsError()) return other;
    return Value(AsDouble() >= other.AsDouble());
}

} // namespace Core
