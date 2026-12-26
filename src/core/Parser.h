#pragma once

#include "Lexer.h"
#include "MathEngine.h"
#include <string>
#include <vector>
#include <memory>

namespace Core {

class UdfEngine;

class Parser {
public:
    Parser(const std::wstring& expr, MathEngine& engine, UdfEngine* udfEngine = nullptr, int inputBase = 0, bool sequentialEval = false);

    Value Evaluate();

    // Evaluate in local context with overrides (for UDF evaluation)
    Value EvaluateWithContext(const std::unordered_map<std::wstring, Value>& localVars);

private:
    std::vector<Token> m_tokens;
    size_t m_current = 0;
    MathEngine& m_engine;
    UdfEngine* m_udfEngine = nullptr;
    const std::unordered_map<std::wstring, Value>* m_localVars = nullptr;
    bool m_sequentialEval = false;

    const Token& Peek() const;
    const Token& Previous() const;
    bool IsAtEnd() const;
    Token Advance();
    bool Check(TokenType type) const;
    bool Match(TokenType type);
    bool Match(const std::vector<TokenType>& types);

    // Recursive descent hierarchy
    Value Assignment();
    Value LogicalOr();
    Value LogicalAnd();
    Value BitwiseOr();
    Value BitwiseXor();
    Value BitwiseAnd();
    Value Equality();
    Value Comparison();
    Value Shift();
    Value Term();
    Value Factor();
    Value Power();
    Value Unary();
    Value Postfix();
    Value Primary();

    Value LookupVariable(const std::wstring& name);
};

} // namespace Core
