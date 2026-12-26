#pragma once

#include "Value.h"
#include <string>
#include <unordered_map>
#include <vector>
#include <functional>

namespace Core {

enum class TrigMode {
    Deg,
    Rad,
    Grad
};

class MathEngine {
public:
    TrigMode trigMode = TrigMode::Deg;

    MathEngine();

    // Variable management
    void SetVariable(const std::wstring& name, const Value& val);
    Value GetVariable(const std::wstring& name) const;
    bool HasVariable(const std::wstring& name) const;
    void ClearVariable(const std::wstring& name);
    void ClearAllVariables();

    // Memory cells (0..99)
    void SetMemory(int index, const Value& val);
    Value GetMemory(int index) const;
    void ClearMemory(int index);
    void ClearAllMemory();
    bool IsMemoryEmpty(int index) const;

    // Last answer
    void SetAns(const Value& val) { m_ans = val; }
    Value GetAns() const { return m_ans; }

    // Angle conversion helpers
    double ToRadians(double angle) const;
    double FromRadians(double rad) const;

    // Execute built-in function
    Value CallFunction(const std::wstring& name, const std::vector<Value>& args);
    bool HasFunction(const std::wstring& name) const;

private:
    std::unordered_map<std::wstring, Value> m_variables;
    std::unordered_map<int, Value> m_memory;
    Value m_ans;

    std::wstring NormalizeName(const std::wstring& name) const;
    void RegisterBuiltins();
};

} // namespace Core
