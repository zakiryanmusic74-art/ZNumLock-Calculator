#pragma once

#include "Value.h"
#include <string>
#include <vector>
#include <unordered_map>

namespace Core {

class MathEngine;

struct UdfFunction {
    std::wstring name;
    std::vector<std::wstring> params;
    std::wstring formula;
    std::wstring description;
    std::wstring category;
    bool isInternal = false;
    bool isUserDefined = false;
};

class UdfEngine {
public:
    UdfEngine(MathEngine& engine);

    bool LoadFile(const std::wstring& filePath, const std::wstring& category = L"");
    bool LoadDirectory(const std::wstring& dirPath);
    bool Reload();
    bool SaveUserFunction(const std::wstring& name, const std::vector<std::wstring>& params,
                          const std::wstring& formula, const std::wstring& description,
                          std::wstring& outError);
    bool DeleteUserFunction(const std::wstring& name, std::wstring& outError);
    std::wstring GetUserFilePath() const;

    bool HasFunction(const std::wstring& name) const;
    const UdfFunction* GetFunction(const std::wstring& name) const;
    const std::vector<UdfFunction>& GetAllFunctions() const { return m_allFunctions; }

    Value Execute(const std::wstring& name, const std::vector<Value>& args);

private:
    MathEngine& m_engine;
    std::unordered_map<std::wstring, size_t> m_funcMap;
    std::vector<UdfFunction> m_allFunctions;
    std::wstring m_dirPath;
    bool m_loadingUserFile = false;

    void ParseLine(const std::wstring& line, const std::wstring& category);
    std::wstring ToLower(const std::wstring& s) const;
};

} // namespace Core
