#pragma once

#include "Value.h"
#include <string>
#include <vector>

namespace Core {

enum class TokenType {
    End,
    Number,
    String,
    Time,
    Identifier,
    
    // Operators
    Plus,           // +
    Minus,          // -
    Mul,            // *
    DivOp,          // /
    Power,          // ^
    Percent,        // %
    Factorial,      // !
    
    // Word operators
    DivInt,         // div
    ModInt,         // mod
    And,            // and / && / &
    Or,             // or / || / |
    Xor,            // xor
    Not,            // not / ~
    Shl,            // shl / <<
    Shr,            // shr / >>

    // Assignments and separators
    Assign,         // := or =
    Comma,          // ,
    Semicolon,      // ;
    LParen,         // (
    RParen,         // )

    // Comparisons
    Eq,             // == or = in expr
    Neq,            // != or <>
    Lt,             // <
    Lte,            // <=
    Gt,             // >
    Gte             // >=
};

struct Token {
    TokenType type = TokenType::End;
    std::wstring text;
    Value value;
    size_t pos = 0;
};

class Lexer {
public:
    explicit Lexer(const std::wstring& input, int inputBase = 0);
    std::vector<Token> Tokenize();

private:
    std::wstring m_input;
    size_t m_pos = 0;
    int m_inputBase = 0; // 0=Dec, 1=Hex, 2=Bin, 3=Oct

    wchar_t Peek() const;
    wchar_t Get();
    bool Match(wchar_t expected);
    void SkipWhitespace();

    Token ReadNumberOrTime();
    Token ReadHex();
    Token ReadBin();
    Token ReadString();
    Token ReadIdentifierOrKeyword();
};

} // namespace Core
