#include "MathEngine.h"
#include "I18n.h"
#include <algorithm>
#include <cwctype>
#include <random>
#include <numeric>

namespace Core {

static const double PI = 3.14159265358979323846;

MathEngine::MathEngine() {
    RegisterBuiltins();
}

std::wstring MathEngine::NormalizeName(const std::wstring& name) const {
    std::wstring s = name;
    std::transform(s.begin(), s.end(), s.begin(), ::towlower);
    return s;
}

void MathEngine::RegisterBuiltins() {
    m_variables[L"pi"] = Value(PI);
    m_variables[L"e"] = Value(std::exp(1.0));
    m_ans = Value(0.0);
}

double MathEngine::ToRadians(double angle) const {
    switch (trigMode) {
        case TrigMode::Deg: return angle * (PI / 180.0);
        case TrigMode::Grad: return angle * (PI / 200.0);
        case TrigMode::Rad:
        default: return angle;
    }
}

double MathEngine::FromRadians(double rad) const {
    switch (trigMode) {
        case TrigMode::Deg: return rad * (180.0 / PI);
        case TrigMode::Grad: return rad * (200.0 / PI);
        case TrigMode::Rad:
        default: return rad;
    }
}

void MathEngine::SetVariable(const std::wstring& name, const Value& val) {
    std::wstring lower = NormalizeName(name);
    if (lower.size() >= 2 && lower[0] == L'm' && iswdigit(lower[1])) {
        // Memory cell m0..m99
        int idx = std::stoi(lower.substr(1));
        SetMemory(idx, val);
        return;
    }
    m_variables[lower] = val;
}

Value MathEngine::GetVariable(const std::wstring& name) const {
    std::wstring lower = NormalizeName(name);
    if (lower == L"ans") return m_ans;
    if (lower.size() >= 2 && lower[0] == L'm' && iswdigit(lower[1])) {
        int idx = std::stoi(lower.substr(1));
        return GetMemory(idx);
    }
    auto it = m_variables.find(lower);
    if (it != m_variables.end()) return it->second;
    return Value::MakeError(I18n::TrS(L"Неизвестная переменная: ", L"Unknown variable: ") + name);
}

bool MathEngine::HasVariable(const std::wstring& name) const {
    std::wstring lower = NormalizeName(name);
    if (lower == L"ans") return true;
    if (lower.size() >= 2 && lower[0] == L'm' && iswdigit(lower[1])) return true;
    return m_variables.find(lower) != m_variables.end();
}

void MathEngine::ClearVariable(const std::wstring& name) {
    m_variables.erase(NormalizeName(name));
}

void MathEngine::ClearAllVariables() {
    m_variables.clear();
    RegisterBuiltins();
}

void MathEngine::SetMemory(int index, const Value& val) {
    m_memory[index] = val;
}

Value MathEngine::GetMemory(int index) const {
    auto it = m_memory.find(index);
    if (it != m_memory.end()) return it->second;
    return Value(0.0);
}

void MathEngine::ClearMemory(int index) {
    m_memory.erase(index);
}

void MathEngine::ClearAllMemory() {
    m_memory.clear();
}

bool MathEngine::IsMemoryEmpty(int index) const {
    return m_memory.find(index) == m_memory.end();
}

bool MathEngine::HasFunction(const std::wstring& name) const {
    std::wstring fn = NormalizeName(name);
    static const wchar_t* const funcs[] = {
        L"sin", L"cos", L"tan", L"sec", L"cosec", L"cotan", L"cot",
        L"arcsin", L"asin", L"arccos", L"acos", L"arctan", L"atan",
        L"arcsec", L"asec", L"arccosec", L"acosec",
        L"sinh", L"cosh", L"tanh", L"coth",
        L"arcsinh", L"asinh", L"arccosh", L"acosh", L"arctanh", L"atanh",
        L"hypot", L"ln", L"exp", L"log2", L"log10", L"log",
        L"sqr", L"sqrt", L"cbrt", L"fact",
        L"abs", L"round", L"trunc", L"int", L"frac", L"odd", L"sign", L"random",
        L"if", L"string",
        L"len", L"pos", L"chr", L"ord",
        L"timetosec", L"sectotime", L"degtorad", L"radtodeg",
        L"gradtorad", L"radtograd", L"degtograd", L"gradtodeg",
        L"dmstodeg", L"degtodms",
        L"sum", L"sumsq", L"norm", L"count", L"max", L"min", L"avg",
        L"std", L"stdp", L"vart", L"varp", L"vars",
        L"clearcell", L"clearcells", L"cellisempty",
        L"sln", L"ddb", L"syd", L"fval", L"pval", L"npv", L"nper", L"paymt",
        L"ipaymt", L"irate", L"irr", L"ppaymt"
    };
    for (const auto* f : funcs) {
        if (fn == f) return true;
    }
    return false;
}

Value MathEngine::CallFunction(const std::wstring& name, const std::vector<Value>& args) {
    std::wstring fn = NormalizeName(name);

    // Helpers
    auto checkArgs = [&](size_t required) -> bool {
        return args.size() >= required;
    };
    auto argD = [&](size_t i) -> double {
        return i < args.size() ? args[i].AsDouble() : 0.0;
    };

    if (fn == L"sin") {
        if (!checkArgs(1)) return Value::MakeError(I18n::Tr(L"sin требует 1 аргумент", L"sin requires 1 argument"));
        return Value(std::sin(ToRadians(argD(0))));
    }
    if (fn == L"cos") {
        if (!checkArgs(1)) return Value::MakeError(I18n::Tr(L"cos требует 1 аргумент", L"cos requires 1 argument"));
        return Value(std::cos(ToRadians(argD(0))));
    }
    if (fn == L"tan") {
        if (!checkArgs(1)) return Value::MakeError(I18n::Tr(L"tan требует 1 аргумент", L"tan requires 1 argument"));
        double rad = ToRadians(argD(0));
        double c = std::cos(rad);
        if (std::abs(c) < 1e-15) return Value::MakeError(I18n::Tr(L"Неопределенный тангенс", L"Undefined tangent"));
        return Value(std::tan(rad));
    }
    if (fn == L"sec") {
        if (!checkArgs(1)) return Value::MakeError(I18n::Tr(L"sec требует 1 аргумент", L"sec requires 1 argument"));
        double c = std::cos(ToRadians(argD(0)));
        if (std::abs(c) < 1e-15) return Value::MakeError(I18n::Tr(L"Деление на ноль в sec", L"Division by zero in sec"));
        return Value(1.0 / c);
    }
    if (fn == L"cosec" || fn == L"csc") {
        if (!checkArgs(1)) return Value::MakeError(I18n::Tr(L"cosec требует 1 аргумент", L"cosec requires 1 argument"));
        double s = std::sin(ToRadians(argD(0)));
        if (std::abs(s) < 1e-15) return Value::MakeError(I18n::Tr(L"Деление на ноль в cosec", L"Division by zero in cosec"));
        return Value(1.0 / s);
    }
    if (fn == L"cotan" || fn == L"cot") {
        if (!checkArgs(1)) return Value::MakeError(I18n::Tr(L"cotan требует 1 аргумент", L"cotan requires 1 argument"));
        double s = std::sin(ToRadians(argD(0)));
        if (std::abs(s) < 1e-15) return Value::MakeError(I18n::Tr(L"Деление на ноль в cotan", L"Division by zero in cotan"));
        return Value(std::cos(ToRadians(argD(0))) / s);
    }

    // Inverse trig
    if (fn == L"arcsin" || fn == L"asin") {
        if (!checkArgs(1)) return Value::MakeError(I18n::Tr(L"arcsin требует 1 аргумент", L"arcsin requires 1 argument"));
        double x = argD(0);
        if (x < -1.0 || x > 1.0) return Value::MakeError(I18n::Tr(L"Аргумент arcsin вне диапазона [-1; 1]", L"arcsin argument out of [-1; 1]"));
        return Value(FromRadians(std::asin(x)));
    }
    if (fn == L"arccos" || fn == L"acos") {
        if (!checkArgs(1)) return Value::MakeError(I18n::Tr(L"arccos требует 1 аргумент", L"arccos requires 1 argument"));
        double x = argD(0);
        if (x < -1.0 || x > 1.0) return Value::MakeError(I18n::Tr(L"Аргумент arccos вне диапазона [-1; 1]", L"arccos argument out of [-1; 1]"));
        return Value(FromRadians(std::acos(x)));
    }
    if (fn == L"arctan" || fn == L"atan") {
        if (!checkArgs(1)) return Value::MakeError(I18n::Tr(L"arctan требует 1 аргумент", L"arctan requires 1 argument"));
        return Value(FromRadians(std::atan(argD(0))));
    }
    if (fn == L"arcsec" || fn == L"asec") {
        if (!checkArgs(1)) return Value::MakeError(I18n::Tr(L"arcsec требует 1 аргумент", L"arcsec requires 1 argument"));
        double x = argD(0);
        if (std::abs(x) < 1.0) return Value::MakeError(I18n::Tr(L"Аргумент arcsec вне диапазона", L"arcsec argument out of domain"));
        return Value(FromRadians(std::acos(1.0 / x)));
    }
    if (fn == L"arccosec" || fn == L"acosec") {
        if (!checkArgs(1)) return Value::MakeError(I18n::Tr(L"arccosec требует 1 аргумент", L"arccosec requires 1 argument"));
        double x = argD(0);
        if (std::abs(x) < 1.0) return Value::MakeError(I18n::Tr(L"Аргумент arccosec вне диапазона", L"arccosec argument out of domain"));
        return Value(FromRadians(std::asin(1.0 / x)));
    }

    // Hyperbolic
    if (fn == L"sinh") return Value(std::sinh(argD(0)));
    if (fn == L"cosh") return Value(std::cosh(argD(0)));
    if (fn == L"tanh") return Value(std::tanh(argD(0)));
    if (fn == L"coth") {
        double th = std::tanh(argD(0));
        if (std::abs(th) < 1e-15) return Value::MakeError(I18n::Tr(L"Деление на ноль в coth", L"Division by zero in coth"));
        return Value(1.0 / th);
    }
    if (fn == L"arcsinh" || fn == L"asinh") return Value(std::asinh(argD(0)));
    if (fn == L"arccosh" || fn == L"acosh") {
        double x = argD(0);
        if (x < 1.0) return Value::MakeError(I18n::Tr(L"Аргумент arccosh < 1", L"arccosh argument < 1"));
        return Value(std::acosh(x));
    }
    if (fn == L"arctanh" || fn == L"atanh") {
        double x = argD(0);
        if (std::abs(x) >= 1.0) return Value::MakeError(I18n::Tr(L"Аргумент arctanh вне (-1; 1)", L"arctanh argument out of (-1; 1)"));
        return Value(std::atanh(x));
    }
    if (fn == L"hypot") {
        if (!checkArgs(2)) return Value::MakeError(I18n::Tr(L"hypot требует 2 аргумента", L"hypot requires 2 arguments"));
        return Value(std::hypot(argD(0), argD(1)));
    }

    // Log / Exp / Sqrt
    if (fn == L"ln") {
        double x = argD(0);
        if (x <= 0) return Value::MakeError(I18n::Tr(L"Аргумент ln <= 0", L"ln argument <= 0"));
        return Value(std::log(x));
    }
    if (fn == L"exp") return Value(std::exp(argD(0)));
    if (fn == L"log10") {
        double x = argD(0);
        if (x <= 0) return Value::MakeError(I18n::Tr(L"Аргумент log10 <= 0", L"log10 argument <= 0"));
        return Value(std::log10(x));
    }
    if (fn == L"log2") {
        double x = argD(0);
        if (x <= 0) return Value::MakeError(I18n::Tr(L"Аргумент log2 <= 0", L"log2 argument <= 0"));
        return Value(std::log2(x));
    }
    if (fn == L"log") {
        if (args.size() == 1) {
            double x = argD(0);
            if (x <= 0) return Value::MakeError(I18n::Tr(L"Аргумент log <= 0", L"log argument <= 0"));
            return Value(std::log10(x));
        }
        if (args.size() >= 2) {
            double base = argD(0);
            double x = argD(1);
            if (base <= 0 || base == 1.0 || x <= 0) return Value::MakeError(I18n::Tr(L"Ошибка аргументов log(base; x)", L"Invalid arguments for log(base; x)"));
            return Value(std::log(x) / std::log(base));
        }
    }
    if (fn == L"sqr") return Value(argD(0) * argD(0));
    if (fn == L"sqrt") {
        double x = argD(0);
        if (x < 0) return Value::MakeError(I18n::Tr(L"Квадратный корень из отрицательного числа", L"Square root of a negative number"));
        return Value(std::sqrt(x));
    }
    if (fn == L"cbrt") return Value(std::cbrt(argD(0)));
    if (fn == L"fact") {
        int64_t n = args[0].AsInt64();
        if (n < 0) return Value::MakeError(I18n::Tr(L"Факториал отрицательного числа", L"Factorial of a negative number"));
        if (n > 170) return Value::MakeError(I18n::Tr(L"Переполнение факториала (> 170)", L"Factorial overflow (> 170)"));
        double res = 1.0;
        for (int64_t i = 2; i <= n; ++i) res *= static_cast<double>(i);
        return Value(res);
    }

    // Common / Math
    if (fn == L"abs") return Value(std::abs(argD(0)));
    if (fn == L"round") {
        double x = argD(0);
        int prec = (args.size() >= 2) ? static_cast<int>(argD(1)) : 0;
        double factor = std::pow(10.0, prec);
        return Value(std::round(x * factor) / factor);
    }
    if (fn == L"trunc") return Value(std::trunc(argD(0)));
    if (fn == L"int") return Value(std::floor(argD(0)));
    if (fn == L"frac") {
        double x = argD(0);
        return Value(x - std::trunc(x));
    }
    if (fn == L"odd") return Value((args[0].AsInt64() % 2) != 0);
    if (fn == L"sign") {
        double x = argD(0);
        if (x > 0) return Value(1);
        if (x < 0) return Value(-1);
        return Value(0);
    }
    if (fn == L"random") {
        static std::mt19937_64 rng(std::random_device{}());
        double maxVal = args.empty() ? 1.0 : argD(0);
        std::uniform_real_distribution<double> dist(0.0, maxVal);
        return Value(dist(rng));
    }

    // Flow control & String
    if (fn == L"if") {
        if (args.size() < 2) return Value::MakeError(I18n::Tr(L"if требует минимум 2 аргумента", L"if requires at least 2 arguments"));
        bool cond = args[0].AsBool();
        if (cond) return args[1];
        if (args.size() >= 3) return args[2];
        return Value(0.0);
    }
    if (fn == L"string") {
        return Value(args.empty() ? L"" : args[0].ToString());
    }
    if (fn == L"len") {
        if (!checkArgs(1)) return Value(static_cast<int64_t>(0));
        return Value(static_cast<int64_t>(args[0].ToString().length()));
    }
    if (fn == L"pos") {
        if (!checkArgs(2)) return Value(static_cast<int64_t>(0));
        std::wstring sub = args[0].ToString();
        std::wstring s = args[1].ToString();
        size_t p = s.find(sub);
        if (p == std::wstring::npos) return Value(static_cast<int64_t>(0));
        return Value(static_cast<int64_t>(p + 1)); // 1-based index Delphi style
    }
    if (fn == L"chr") {
        wchar_t c = static_cast<wchar_t>(args[0].AsInt64());
        return Value(std::wstring(1, c));
    }
    if (fn == L"ord") {
        std::wstring s = args[0].ToString();
        if (s.empty()) return Value(static_cast<int64_t>(0));
        return Value(static_cast<int64_t>(s[0]));
    }

    // Time conversions
    if (fn == L"timetosec") {
        return Value(args[0].AsDouble());
    }
    if (fn == L"sectotime") {
        return Value::MakeTime(argD(0));
    }

    // Angle conversions
    if (fn == L"degtorad") return Value(argD(0) * (PI / 180.0));
    if (fn == L"radtodeg") return Value(argD(0) * (180.0 / PI));
    if (fn == L"gradtorad") return Value(argD(0) * (PI / 200.0));
    if (fn == L"radtograd") return Value(argD(0) * (200.0 / PI));
    if (fn == L"degtograd") return Value(argD(0) * (200.0 / 180.0));
    if (fn == L"gradtodeg") return Value(argD(0) * (180.0 / 200.0));
    if (fn == L"dmstodeg") {
        if (args.empty()) return Value(0.0);
        if (args[0].type == ValueType::Time) {
            return Value(args[0].timeSeconds / 3600.0);
        }
        // arg format: DDD.MMSS
        double dms = argD(0);
        double d = std::trunc(dms);
        double ms = (dms - d) * 100.0;
        double m = std::trunc(ms);
        double s = (ms - m) * 100.0;
        return Value(d + m / 60.0 + s / 3600.0);
    }
    if (fn == L"degtodms") {
        double deg = argD(0);
        double d = std::trunc(deg);
        double frac = std::abs(deg - d) * 60.0;
        double m = std::trunc(frac);
        double s = (frac - m) * 60.0;
        return Value(d + m / 100.0 + s / 10000.0);
    }

    // Statistics
    if (fn == L"count") return Value(static_cast<int64_t>(args.size()));
    if (fn == L"sum") {
        double s = 0.0;
        for (const auto& a : args) s += a.AsDouble();
        return Value(s);
    }
    if (fn == L"sumsq") {
        double s = 0.0;
        for (const auto& a : args) {
            double v = a.AsDouble();
            s += v * v;
        }
        return Value(s);
    }
    if (fn == L"norm") {
        double s = 0.0;
        for (const auto& a : args) {
            double v = a.AsDouble();
            s += v * v;
        }
        return Value(std::sqrt(s));
    }
    if (fn == L"max") {
        if (args.empty()) return Value(0.0);
        double mx = args[0].AsDouble();
        for (size_t i = 1; i < args.size(); ++i) mx = std::max(mx, args[i].AsDouble());
        return Value(mx);
    }
    if (fn == L"min") {
        if (args.empty()) return Value(0.0);
        double mn = args[0].AsDouble();
        for (size_t i = 1; i < args.size(); ++i) mn = std::min(mn, args[i].AsDouble());
        return Value(mn);
    }
    if (fn == L"avg") {
        if (args.empty()) return Value(0.0);
        double s = 0.0;
        for (const auto& a : args) s += a.AsDouble();
        return Value(s / args.size());
    }
    if (fn == L"vart" || fn == L"varp" || fn == L"vars" || fn == L"std" || fn == L"stdp") {
        if (args.empty()) return Value(0.0);
        double mean = 0.0;
        for (const auto& a : args) mean += a.AsDouble();
        mean /= args.size();
        double sumSqDev = 0.0;
        for (const auto& a : args) {
            double dev = a.AsDouble() - mean;
            sumSqDev += dev * dev;
        }
        if (fn == L"vart") return Value(sumSqDev);
        if (fn == L"varp") return Value(sumSqDev / args.size());
        if (fn == L"vars") return Value(args.size() > 1 ? sumSqDev / (args.size() - 1) : 0.0);
        if (fn == L"stdp") return Value(std::sqrt(sumSqDev / args.size()));
        if (fn == L"std") return Value(args.size() > 1 ? std::sqrt(sumSqDev / (args.size() - 1)) : 0.0);
    }

    // Memory operations
    if (fn == L"clearcell") {
        ClearMemory(static_cast<int>(argD(0)));
        return Value(true);
    }
    if (fn == L"clearcells") {
        int from = static_cast<int>(argD(0));
        int to = static_cast<int>(argD(1));
        for (int i = from; i <= to; ++i) ClearMemory(i);
        return Value(true);
    }
    if (fn == L"cellisempty") {
        return Value(IsMemoryEmpty(static_cast<int>(argD(0))));
    }

    // Financial
    if (fn == L"sln") {
        // SLN(Cost; Salvage; Life)
        if (!checkArgs(3)) return Value::MakeError(I18n::Tr(L"sln требует 3 аргумента", L"sln requires 3 arguments"));
        double cost = argD(0), salvage = argD(1), life = argD(2);
        if (life <= 0) return Value::MakeError(I18n::Tr(L"Срок жизни в SLN <= 0", L"Life in SLN <= 0"));
        return Value((cost - salvage) / life);
    }
    if (fn == L"fval") {
        // FVal(Rate; NPeriods; Payment; PresentValue; PaymentTime)
        double rate = argD(0), nper = argD(1), pmt = argD(2), pv = (args.size() >= 4 ? argD(3) : 0.0);
        if (std::abs(rate) < 1e-12) return Value(-(pv + pmt * nper));
        double fv = -(pv * std::pow(1.0 + rate, nper) + pmt * (std::pow(1.0 + rate, nper) - 1.0) / rate);
        return Value(fv);
    }
    if (fn == L"pval") {
        // PVal(Rate; NPeriods; Payment; FutureValue; PaymentTime)
        double rate = argD(0), nper = argD(1), pmt = argD(2), fv = (args.size() >= 4 ? argD(3) : 0.0);
        if (std::abs(rate) < 1e-12) return Value(-(fv + pmt * nper));
        double pv = -(fv + pmt * (std::pow(1.0 + rate, nper) - 1.0) / rate) / std::pow(1.0 + rate, nper);
        return Value(pv);
    }
    if (fn == L"paymt") {
        // Paymt(Rate; NPeriods; PresentValue; FutureValue; PaymentTime)
        double rate = argD(0), nper = argD(1), pv = argD(2), fv = (args.size() >= 4 ? argD(3) : 0.0);
        if (std::abs(rate) < 1e-12) return Value(-(pv + fv) / nper);
        double pmt = -(pv * std::pow(1.0 + rate, nper) + fv) * rate / (std::pow(1.0 + rate, nper) - 1.0);
        return Value(pmt);
    }
    if (fn == L"npv") {
        // NPV(Rate; PaymentTime; CashFlow1...CashFlowN)
        if (args.size() < 3) return Value::MakeError(I18n::Tr(L"NPV требует rate, type и потоки", L"NPV requires rate, type, and cash flows"));
        double rate = argD(0);
        double npv = 0.0;
        for (size_t i = 2; i < args.size(); ++i) {
            npv += args[i].AsDouble() / std::pow(1.0 + rate, static_cast<double>(i - 1));
        }
        return Value(npv);
    }
    if (fn == L"ddb") {
        if (!checkArgs(4)) return Value::MakeError(I18n::Tr(L"DDB требует минимум 4 аргумента", L"DDB requires at least 4 arguments"));
        double cost = argD(0), salvage = argD(1), life = argD(2), period = argD(3);
        double factor = (args.size() >= 5 ? argD(4) : 2.0);
        if (cost <= 0 || life <= 0 || period <= 0 || period > life) return Value(0.0);
        double rate = factor / life;
        double currentCost = cost;
        double depr = 0.0;
        for (int p = 1; p <= static_cast<int>(period); ++p) {
            depr = currentCost * rate;
            if (currentCost - depr < salvage) depr = currentCost - salvage;
            if (depr < 0) depr = 0;
            currentCost -= depr;
        }
        return Value(depr);
    }
    if (fn == L"syd") {
        if (!checkArgs(4)) return Value::MakeError(I18n::Tr(L"SYD требует 4 аргумента", L"SYD requires 4 arguments"));
        double cost = argD(0), salvage = argD(1), life = argD(2), per = argD(3);
        if (life <= 0) return Value::MakeError(I18n::Tr(L"Срок жизни в SYD <= 0", L"Life in SYD <= 0"));
        double sydVal = (cost - salvage) * (life - per + 1.0) * 2.0 / (life * (life + 1.0));
        return Value(sydVal);
    }
    if (fn == L"nper") {
        if (!checkArgs(3)) return Value::MakeError(I18n::Tr(L"NPer требует минимум 3 аргумента", L"NPer requires at least 3 arguments"));
        double rate = argD(0), pmt = argD(1), pv = argD(2), fv = (args.size() >= 4 ? argD(3) : 0.0);
        if (std::abs(rate) < 1e-12) {
            if (std::abs(pmt) < 1e-12) return Value(0.0);
            return Value(-(pv + fv) / pmt);
        }
        double num = pmt - fv * rate;
        double den = pmt + pv * rate;
        if (num * den <= 0) return Value::MakeError(I18n::Tr(L"Недопустимые параметры для NPer", L"Invalid parameters for NPer"));
        return Value(std::log(num / den) / std::log(1.0 + rate));
    }
    if (fn == L"ipaymt") {
        if (!checkArgs(4)) return Value::MakeError(I18n::Tr(L"IPaymt требует минимум 4 аргумента", L"IPaymt requires at least 4 arguments"));
        double rate = argD(0), per = argD(1), nper = argD(2), pv = argD(3), fv = (args.size() >= 5 ? argD(4) : 0.0);
        double pmt = -(pv * std::pow(1.0 + rate, nper) + fv) * rate / (std::pow(1.0 + rate, nper) - 1.0);
        double pmtAtPer = pv * std::pow(1.0 + rate, per - 1.0) + pmt * (std::pow(1.0 + rate, per - 1.0) - 1.0) / rate;
        return Value(-pmtAtPer * rate);
    }
    if (fn == L"ppaymt") {
        if (!checkArgs(4)) return Value::MakeError(I18n::Tr(L"PPaymt требует минимум 4 аргумента", L"PPaymt requires at least 4 arguments"));
        double rate = argD(0), per = argD(1), nper = argD(2), pv = argD(3), fv = (args.size() >= 5 ? argD(4) : 0.0);
        double pmt = -(pv * std::pow(1.0 + rate, nper) + fv) * rate / (std::pow(1.0 + rate, nper) - 1.0);
        double pmtAtPer = pv * std::pow(1.0 + rate, per - 1.0) + pmt * (std::pow(1.0 + rate, per - 1.0) - 1.0) / rate;
        double ipmt = -pmtAtPer * rate;
        return Value(pmt - ipmt);
    }
    if (fn == L"irr") {
        if (args.size() < 2) return Value::MakeError(I18n::Tr(L"IRR требует ставку-догадку и денежные потоки", L"IRR requires guess rate and cash flows"));
        double rate = argD(0);
        for (int iter = 0; iter < 100; ++iter) {
            double npvVal = 0.0, dnpv = 0.0;
            for (size_t i = 1; i < args.size(); ++i) {
                double cf = args[i].AsDouble();
                double t = static_cast<double>(i - 1);
                npvVal += cf / std::pow(1.0 + rate, t);
                dnpv -= t * cf / std::pow(1.0 + rate, t + 1.0);
            }
            if (std::abs(dnpv) < 1e-15) break;
            double nextRate = rate - npvVal / dnpv;
            if (std::abs(nextRate - rate) < 1e-7) { rate = nextRate; break; }
            rate = nextRate;
        }
        return Value(rate);
    }
    if (fn == L"irate") {
        if (!checkArgs(3)) return Value::MakeError(I18n::Tr(L"IRate требует минимум 3 аргумента", L"IRate requires at least 3 arguments"));
        double nper = argD(0), pmt = argD(1), pv = argD(2), fv = (args.size() >= 4 ? argD(3) : 0.0);
        double rate = 0.1;
        for (int iter = 0; iter < 100; ++iter) {
            double f = pv * std::pow(1.0 + rate, nper) + pmt * (std::pow(1.0 + rate, nper) - 1.0) / rate + fv;
            double df = pv * nper * std::pow(1.0 + rate, nper - 1.0) + 
                        pmt * (nper * std::pow(1.0 + rate, nper - 1.0) * rate - (std::pow(1.0 + rate, nper) - 1.0)) / (rate * rate);
            if (std::abs(df) < 1e-15) break;
            double nextRate = rate - f / df;
            if (std::abs(nextRate - rate) < 1e-7) { rate = nextRate; break; }
            rate = nextRate;
        }
        return Value(rate);
    }

    return Value::MakeError(I18n::TrS(L"Неизвестная функция: ", L"Unknown function: ") + name);
}

} // namespace Core
