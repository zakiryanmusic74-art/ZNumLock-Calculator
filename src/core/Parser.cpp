#include "Parser.h"
#include "I18n.h"
#include "UdfEngine.h"
#include <cwctype>
#include <algorithm>

namespace Core {

Parser::Parser(const std::wstring& expr, MathEngine& engine, UdfEngine* udfEngine, int inputBase, bool sequentialEval)
    : m_engine(engine), m_udfEngine(udfEngine), m_sequentialEval(sequentialEval) {
    Lexer lexer(expr, inputBase);
    m_tokens = lexer.Tokenize();
}

Value Parser::Evaluate() {
    m_current = 0;
    if (m_tokens.empty() || m_tokens[0].type == TokenType::End) {
        return Value(0.0);
    }
    Value res = Assignment();
    if (!res.IsError() && !IsAtEnd()) {
        return Value::MakeError(I18n::TrS(L"Синтаксическая ошибка в выражении возле: ", L"Syntax error near: ") + Peek().text);
    }
    if (!res.IsError()) {
        m_engine.SetAns(res);
    }
    return res;
}

Value Parser::EvaluateWithContext(const std::unordered_map<std::wstring, Value>& localVars) {
    m_localVars = &localVars;
    m_current = 0;
    if (m_tokens.empty() || m_tokens[0].type == TokenType::End) {
        return Value(0.0);
    }
    Value res = Assignment();
    if (!res.IsError() && !IsAtEnd()) {
        res = Value::MakeError(I18n::TrS(L"Синтаксическая ошибка в выражении возле: ", L"Syntax error near: ") + Peek().text);
    }
    m_localVars = nullptr;
    return res;
}

const Token& Parser::Peek() const {
    return m_tokens[m_current];
}

const Token& Parser::Previous() const {
    return m_tokens[m_current - 1];
}

bool Parser::IsAtEnd() const {
    return Peek().type == TokenType::End;
}

Token Parser::Advance() {
    if (!IsAtEnd()) m_current++;
    return Previous();
}

bool Parser::Check(TokenType type) const {
    if (IsAtEnd()) return false;
    return Peek().type == type;
}

bool Parser::Match(TokenType type) {
    if (Check(type)) {
        Advance();
        return true;
    }
    return false;
}

bool Parser::Match(const std::vector<TokenType>& types) {
    for (TokenType t : types) {
        if (Check(t)) {
            Advance();
            return true;
        }
    }
    return false;
}

Value Parser::Assignment() {
    if (Check(TokenType::Identifier)) {
        // Look ahead for :=
        if (m_current + 1 < m_tokens.size() && m_tokens[m_current + 1].type == TokenType::Assign) {
            Token ident = Advance();
            Advance(); // skip :=
            Value val = LogicalOr();
            if (!val.IsError()) {
                m_engine.SetVariable(ident.text, val);
            }
            return val;
        }
    }
    return LogicalOr();
}

Value Parser::LogicalOr() {
    Value expr = LogicalAnd();
    while (Match(TokenType::Or)) {
        Value right = LogicalAnd();
        if (expr.type == ValueType::Boolean && right.type == ValueType::Boolean) {
            expr = expr.LogOr(right);
        } else {
            expr = expr.BitOr(right);
        }
    }
    return expr;
}

Value Parser::LogicalAnd() {
    Value expr = BitwiseOr();
    while (Match(TokenType::And)) {
        Value right = BitwiseOr();
        if (expr.type == ValueType::Boolean && right.type == ValueType::Boolean) {
            expr = expr.LogAnd(right);
        } else {
            expr = expr.BitAnd(right);
        }
    }
    return expr;
}

Value Parser::BitwiseOr() {
    Value expr = BitwiseXor();
    while (Check(TokenType::Or) && Peek().text == L"|") {
        Advance();
        Value right = BitwiseXor();
        expr = expr.BitOr(right);
    }
    return expr;
}

Value Parser::BitwiseXor() {
    Value expr = BitwiseAnd();
    while (Match(TokenType::Xor)) {
        Value right = BitwiseAnd();
        expr = expr.BitXor(right);
    }
    return expr;
}

Value Parser::BitwiseAnd() {
    Value expr = Equality();
    while (Check(TokenType::And) && Peek().text == L"&") {
        Advance();
        Value right = Equality();
        expr = expr.BitAnd(right);
    }
    return expr;
}

Value Parser::Equality() {
    Value expr = Comparison();
    while (Match({TokenType::Eq, TokenType::Neq})) {
        TokenType op = Previous().type;
        Value right = Comparison();
        if (op == TokenType::Eq) {
            expr = expr.CmpEq(right);
        } else {
            expr = expr.CmpNeq(right);
        }
    }
    return expr;
}

Value Parser::Comparison() {
    Value expr = Shift();
    while (Match({TokenType::Lt, TokenType::Lte, TokenType::Gt, TokenType::Gte})) {
        TokenType op = Previous().type;
        Value right = Shift();
        switch (op) {
            case TokenType::Lt: expr = expr.CmpLt(right); break;
            case TokenType::Lte: expr = expr.CmpLte(right); break;
            case TokenType::Gt: expr = expr.CmpGt(right); break;
            case TokenType::Gte: expr = expr.CmpGte(right); break;
            default: break;
        }
    }
    return expr;
}

Value Parser::Shift() {
    Value expr = Term();
    while (Match({TokenType::Shl, TokenType::Shr})) {
        TokenType op = Previous().type;
        Value right = Term();
        if (op == TokenType::Shl) {
            expr = expr.Shl(right);
        } else {
            expr = expr.Shr(right);
        }
    }
    return expr;
}

Value Parser::Term() {
    if (m_sequentialEval) {
        Value expr = Unary();
        while (Match({TokenType::Plus, TokenType::Minus, TokenType::Mul, TokenType::DivOp, TokenType::DivInt, TokenType::ModInt, TokenType::Power})) {
            TokenType op = Previous().type;
            Value right = Unary();
            if (op == TokenType::Plus || op == TokenType::Minus) {
                if (right.isPercent && !expr.isPercent) {
                    Value delta = expr * right;
                    expr = (op == TokenType::Plus) ? (expr + delta) : (expr - delta);
                } else {
                    expr = (op == TokenType::Plus) ? (expr + right) : (expr - right);
                }
            } else if (op == TokenType::Mul) {
                expr = expr * right;
            } else if (op == TokenType::DivOp) {
                expr = expr / right;
            } else if (op == TokenType::DivInt) {
                expr = expr.Div(right);
            } else if (op == TokenType::ModInt) {
                expr = expr.Mod(right);
            } else if (op == TokenType::Power) {
                expr = expr.Pow(right);
            }
        }
        return expr;
    }

    Value expr = Factor();
    while (Match({TokenType::Plus, TokenType::Minus})) {
        TokenType op = Previous().type;
        Value right = Factor();
        if (right.isPercent) {
            if (expr.isPercent) {
                // Both are percents (e.g. 10% + 20% => 30%)
                if (op == TokenType::Plus) expr = expr + right;
                else expr = expr - right;
            } else {
                // Right is percent of expr: e.g. 100 - 5% => 100 - (100 * 0.05) = 95
                Value delta = expr * right;
                if (op == TokenType::Plus) expr = expr + delta;
                else expr = expr - delta;
            }
        } else {
            if (op == TokenType::Plus) {
                expr = expr + right;
            } else {
                expr = expr - right;
            }
        }
    }
    return expr;
}

Value Parser::Factor() {
    Value expr = Power();
    while (true) {
        if (Match(TokenType::Mul)) {
            Value right = Power();
            expr = expr * right;
        } else if (Match(TokenType::DivOp)) {
            Value right = Power();
            expr = expr / right;
        } else if (Match(TokenType::DivInt)) {
            Value right = Power();
            expr = expr.Div(right);
        } else if (Match(TokenType::ModInt)) {
            Value right = Power();
            expr = expr.Mod(right);
        } else if (Check(TokenType::LParen) || 
                   (Check(TokenType::Identifier) && Peek().type != TokenType::ModInt && Peek().type != TokenType::DivInt && Peek().type != TokenType::And && Peek().type != TokenType::Or && Peek().type != TokenType::Xor && Peek().type != TokenType::Shl && Peek().type != TokenType::Shr)) {
            // Implicit multiplication: e.g. 2pi, 2(3+4), 5sqrt(4), 10sin(0)
            Value right = Power();
            expr = expr * right;
        } else {
            break;
        }
    }
    return expr;
}

Value Parser::Power() {
    Value expr = Unary();
    if (Match(TokenType::Power)) {
        Value right = Power(); // right associative
        return expr.Pow(right);
    }
    return expr;
}

Value Parser::Unary() {
    if (Match(TokenType::Plus)) {
        return Unary();
    }
    if (Match(TokenType::Minus)) {
        Value right = Unary();
        return Value(0.0) - right;
    }
    if (Match(TokenType::Not)) {
        Value right = Unary();
        return right.BitNot();
    }
    return Postfix();
}

Value Parser::Postfix() {
    Value expr = Primary();
    while (true) {
        if (Match(TokenType::Factorial)) {
            // e.g. 5!
            std::vector<Value> args = { expr };
            expr = m_engine.CallFunction(L"fact", args);
        } else if (Match(TokenType::Percent)) {
            // e.g. 5% or 50%
            expr = expr / Value(100.0);
            expr.isPercent = true;
        } else {
            break;
        }
    }
    return expr;
}

Value Parser::Primary() {
    if (Match(TokenType::Number) || Match(TokenType::String) || Match(TokenType::Time)) {
        return Previous().value;
    }

    if (Match(TokenType::LParen)) {
        Value expr = Assignment();
        if (!Match(TokenType::RParen)) {
            return Value::MakeError(I18n::Tr(L"Ожидалась закрывающая скобка ')'", L"Expected closing parenthesis ')'"));
        }
        return expr;
    }

    if (Match(TokenType::Identifier)) {
        Token ident = Previous();

        // Check if function call: ident(...)
        if (Match(TokenType::LParen)) {
            std::vector<Value> args;
            if (!Check(TokenType::RParen)) {
                do {
                    args.push_back(Assignment());
                } while (Match(TokenType::Semicolon) || Match(TokenType::Comma));
            }
            if (!Match(TokenType::RParen)) {
                return Value::MakeError(I18n::TrS(L"Ожидалась закрывающая скобка ')' для функции ", L"Expected closing parenthesis ')' for function ") + ident.text);
            }

            // Call function: check UdfEngine first, then builtins
            if (m_udfEngine && m_udfEngine->HasFunction(ident.text)) {
                return m_udfEngine->Execute(ident.text, args);
            }
            return m_engine.CallFunction(ident.text, args);
        }

        // Variable lookup
        return LookupVariable(ident.text);
    }

    return Value::MakeError(I18n::TrS(L"Синтаксическая ошибка в выражении возле: ", L"Syntax error near: ") + Peek().text);
}

Value Parser::LookupVariable(const std::wstring& name) {
    std::wstring lower = name;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::towlower);

    // 1. Check local context (e.g. UDF parameters)
    if (m_localVars) {
        auto it = m_localVars->find(lower);
        if (it != m_localVars->end()) {
            return it->second;
        }
    }

    // 2. Check engine variables & memory
    if (m_engine.HasVariable(name)) {
        return m_engine.GetVariable(name);
    }

    // 3. Check UDF constants (e.g. pi, e, Pst)
    if (m_udfEngine && m_udfEngine->HasFunction(name)) {
        return m_udfEngine->Execute(name, {});
    }

    return Value::MakeError(I18n::TrS(L"Неизвестный идентификатор: ", L"Unknown identifier: ") + name);
}

} // namespace Core
