#pragma once

#include <string>
#include <cstdint>
#include <vector>
#include <cmath>
#include <sstream>
#include <iomanip>

namespace Core {

enum class ValueType {
    Real,
    Integer,
    Boolean,
    Time,       // Stored as total seconds
    String,
    Error
};

class Value {
public:
    ValueType type = ValueType::Real;
    double realVal = 0.0;
    int64_t intVal = 0;
    bool boolVal = false;
    double timeSeconds = 0.0;
    std::wstring strVal;
    std::wstring errorMsg;
    bool isPercent = false;

    Value() : type(ValueType::Real), realVal(0.0), intVal(0) {}
    Value(double v) : type(ValueType::Real), realVal(v), intVal(static_cast<int64_t>(v)) {}
    Value(int64_t v) : type(ValueType::Integer), realVal(static_cast<double>(v)), intVal(v) {}
    Value(int v) : type(ValueType::Integer), realVal(static_cast<double>(v)), intVal(v) {}
    Value(bool b) : type(ValueType::Boolean), boolVal(b), realVal(b ? 1.0 : 0.0), intVal(b ? 1 : 0) {}
    Value(const std::wstring& s) : type(ValueType::String), strVal(s) {}
    
    static Value MakeTime(double seconds) {
        Value v;
        v.type = ValueType::Time;
        v.timeSeconds = seconds;
        v.realVal = seconds;
        v.intVal = static_cast<int64_t>(seconds);
        return v;
    }

    static Value MakeError(const std::wstring& err) {
        Value v;
        v.type = ValueType::Error;
        v.errorMsg = err;
        return v;
    }

    bool IsError() const { return type == ValueType::Error; }
    bool IsTime() const { return type == ValueType::Time; }
    bool IsString() const { return type == ValueType::String; }
    bool IsBoolean() const { return type == ValueType::Boolean; }
    bool IsInteger() const { return type == ValueType::Integer; }
    bool IsReal() const { return type == ValueType::Real; }

    double AsDouble() const {
        if (type == ValueType::Integer) return static_cast<double>(intVal);
        if (type == ValueType::Boolean) return boolVal ? 1.0 : 0.0;
        if (type == ValueType::Time) return timeSeconds;
        return realVal;
    }

    int64_t AsInt64() const {
        if (type == ValueType::Integer) return intVal;
        if (type == ValueType::Boolean) return boolVal ? 1 : 0;
        if (type == ValueType::Time) return static_cast<int64_t>(timeSeconds);
        return static_cast<int64_t>(std::round(realVal));
    }

    bool AsBool() const {
        if (type == ValueType::Boolean) return boolVal;
        if (type == ValueType::Integer) return intVal != 0;
        if (type == ValueType::Time) return timeSeconds != 0.0;
        return std::abs(realVal) > 1e-12;
    }

    std::wstring ToString() const;
    std::wstring FormatDec(int precision = -1, bool groupDigits = false) const;
    std::wstring FormatHex() const;
    std::wstring FormatBin() const;
    std::wstring FormatOct() const;
    std::wstring FormatRoman() const;
    std::wstring FormatTime() const;
    std::wstring FormatSci(int precision = 6) const;

    // Operator overloads
    Value operator+(const Value& other) const;
    Value operator-(const Value& other) const;
    Value operator*(const Value& other) const;
    Value operator/(const Value& other) const;
    Value operator%(const Value& other) const;
    Value Pow(const Value& other) const;
    Value Div(const Value& other) const;
    Value Mod(const Value& other) const;

    // Bitwise
    Value BitAnd(const Value& other) const;
    Value BitOr(const Value& other) const;
    Value BitXor(const Value& other) const;
    Value BitNot() const;
    Value Shl(const Value& other) const;
    Value Shr(const Value& other) const;

    // Logic
    Value LogAnd(const Value& other) const;
    Value LogOr(const Value& other) const;
    Value LogNot() const;

    // Comparison
    Value CmpEq(const Value& other) const;
    Value CmpNeq(const Value& other) const;
    Value CmpLt(const Value& other) const;
    Value CmpLte(const Value& other) const;
    Value CmpGt(const Value& other) const;
    Value CmpGte(const Value& other) const;

    // Roman numeral conversion helpers
    static std::wstring ToRoman(int64_t num);
    static int64_t FromRoman(const std::wstring& roman);
};

} // namespace Core
