#include "Lexer.h"
#include "I18n.h"
#include <cwctype>
#include <algorithm>

namespace Core {

static bool IsGroupSpace(wchar_t c) {
    return c == L' ' || c == L'\u00A0' || c == L'\u2009' || c == L'\u202F';
}

Lexer::Lexer(const std::wstring& input, int inputBase) : m_input(input), m_pos(0), m_inputBase(inputBase) {}

wchar_t Lexer::Peek() const {
    if (m_pos >= m_input.size()) return L'\0';
    return m_input[m_pos];
}

wchar_t Lexer::Get() {
    if (m_pos >= m_input.size()) return L'\0';
    return m_input[m_pos++];
}

bool Lexer::Match(wchar_t expected) {
    if (Peek() == expected) {
        Get();
        return true;
    }
    return false;
}

void Lexer::SkipWhitespace() {
    while (m_pos < m_input.size()) {
        wchar_t c = m_input[m_pos];
        if (iswspace(c)) {
            m_pos++;
        } else if (c == L'/' && m_pos + 1 < m_input.size() && m_input[m_pos + 1] == L'/') {
            // Line comment
            m_pos += 2;
            while (m_pos < m_input.size() && m_input[m_pos] != L'\n' && m_input[m_pos] != L'\r') {
                m_pos++;
            }
        } else if (c == L';' && m_pos + 1 < m_input.size() && (m_input[m_pos + 1] == L' ' || m_input[m_pos + 1] == L';' || m_pos == 0)) {
            // Can be comment if at start of line or standalone, but ';' is also argument separator!
            // Let's only treat as comment if preceded by newline or at start
            break;
        } else {
            break;
        }
    }
}

Token Lexer::ReadHex() {
    size_t start = m_pos - 1; // already read '$' or '0x'
    std::wstring hexStr;
    while (iswxdigit(Peek())) {
        hexStr += Get();
    }
    Token tok;
    tok.pos = start;
    tok.type = TokenType::Number;
    tok.text = hexStr;
    try {
        uint64_t val = std::stoull(hexStr, nullptr, 16);
        tok.value = Value(static_cast<int64_t>(val));
    } catch (...) {
        tok.value = Value::MakeError(I18n::Tr(L"Переполнение или ошибка в hex числе", L"Overflow or invalid hex number"));
    }
    return tok;
}

Token Lexer::ReadBin() {
    size_t start = m_pos - 1;
    std::wstring binStr;
    while (true) {
        if (Peek() == L'0' || Peek() == L'1') {
            binStr += Get();
        } else if (IsGroupSpace(Peek()) && m_pos + 4 < m_input.size() &&
                   (m_input[m_pos + 1] == L'0' || m_input[m_pos + 1] == L'1') &&
                   (m_input[m_pos + 2] == L'0' || m_input[m_pos + 2] == L'1') &&
                   (m_input[m_pos + 3] == L'0' || m_input[m_pos + 3] == L'1') &&
                   (m_input[m_pos + 4] == L'0' || m_input[m_pos + 4] == L'1') &&
                   (m_pos + 5 >= m_input.size() || !iswdigit(m_input[m_pos + 5]))) {
            Get();
            for (int i = 0; i < 4; ++i) binStr += Get();
        } else {
            break;
        }
    }
    Token tok;
    tok.pos = start;
    tok.type = TokenType::Number;
    tok.text = binStr;
    try {
        uint64_t val = 0;
        for (wchar_t c : binStr) {
            val = (val << 1) | (c == L'1' ? 1 : 0);
        }
        tok.value = Value(static_cast<int64_t>(val));
    } catch (...) {
        tok.value = Value::MakeError(I18n::Tr(L"Ошибка в bin числе", L"Invalid binary number"));
    }
    return tok;
}

Token Lexer::ReadString() {
    wchar_t quote = m_input[m_pos - 1]; // ' or "
    size_t start = m_pos - 1;
    std::wstring s;
    while (m_pos < m_input.size()) {
        wchar_t c = Get();
        if (c == quote) {
            // Check for escaped quote ''
            if (Peek() == quote) {
                s += quote;
                Get();
            } else {
                break;
            }
        } else {
            s += c;
        }
    }
    Token tok;
    tok.type = TokenType::String;
    tok.pos = start;
    tok.text = s;
    tok.value = Value(s);
    return tok;
}

Token Lexer::ReadNumberOrTime() {
    size_t start = m_pos;
    std::wstring numStr;
    bool hasDot = false;

    // Check if starting with dot or comma (.7 or ,7)
    if (Peek() == L'.' || Peek() == L',') {
        hasDot = true;
        Get(); // skip . or ,
        numStr = L"0.";
        while (iswdigit(Peek())) {
            numStr += Get();
        }
    } else {
        // Read digits
        while (iswdigit(Peek())) {
            numStr += Get();
        }

        // Accept grouped thousands separated by a single horizontal/non-breaking space
        while (IsGroupSpace(Peek()) && m_pos + 3 < m_input.size() &&
               iswdigit(m_input[m_pos + 1]) &&
               iswdigit(m_input[m_pos + 2]) &&
               iswdigit(m_input[m_pos + 3]) &&
               (m_pos + 4 >= m_input.size() ||
                (!iswdigit(m_input[m_pos + 4]) && m_input[m_pos + 4] != L':' && m_input[m_pos + 4] != L'\''))) {
            Get();
            for (int i = 0; i < 3; ++i) numStr += Get();
        }

        // Check for Time or DMS: HH:MM or HH:MM:SS or DD'MM'SS
        wchar_t sep = Peek();
        if ((sep == L':' || sep == L'\'') && m_pos + 1 < m_input.size() && iswdigit(m_input[m_pos + 1])) {
            Get(); // ':' or '\''
            std::wstring minStr;
            while (iswdigit(Peek())) {
                minStr += Get();
            }
            std::wstring secStr;
            if ((Peek() == sep || Peek() == L':' || Peek() == L'\'') && m_pos + 1 < m_input.size() && iswdigit(m_input[m_pos + 1])) {
                Get(); // ':' or '\''
                while (iswdigit(Peek())) {
                    secStr += Get();
                }
            }

            int64_t h = std::stoll(numStr);
            int64_t m = minStr.empty() ? 0 : std::stoll(minStr);
            int64_t s = secStr.empty() ? 0 : std::stoll(secStr);
            double totalSeconds = static_cast<double>(h * 3600 + m * 60 + s);

            Token tok;
            tok.type = TokenType::Time;
            tok.pos = start;
            tok.text = numStr + std::wstring(1, sep) + minStr + (secStr.empty() ? L"" : (std::wstring(1, sep) + secStr));
            tok.value = Value::MakeTime(totalSeconds);
            return tok;
        }

        // Check decimal point (. or , if followed by digit)
        if (Peek() == L'.' || (Peek() == L',' && m_pos + 1 < m_input.size() && iswdigit(m_input[m_pos + 1]))) {
            hasDot = true;
            Get(); // skip . or ,
            numStr += L'.';
            while (iswdigit(Peek())) {
                numStr += Get();
            }
        }
    }

    // Check exponent 'e' or 'E'
    if ((Peek() == L'e' || Peek() == L'E') && m_pos + 1 < m_input.size()) {
        wchar_t next = m_input[m_pos + 1];
        if (iswdigit(next) || next == L'+' || next == L'-') {
            numStr += Get(); // 'e'
            if (Peek() == L'+' || Peek() == L'-') {
                numStr += Get();
            }
            while (iswdigit(Peek())) {
                numStr += Get();
            }
        }
    }

    Token tok;
    tok.pos = start;
    tok.text = numStr;
    tok.type = TokenType::Number;

    try {
        if (m_inputBase == 1 && !hasDot && numStr.find(L'e') == std::wstring::npos && numStr.find(L'E') == std::wstring::npos) {
            tok.value = Value(static_cast<int64_t>(std::stoull(numStr, nullptr, 16)));
        } else if (m_inputBase == 2 && !hasDot) {
            bool allBin = !numStr.empty();
            for (wchar_t ch : numStr) if (ch != L'0' && ch != L'1') allBin = false;
            tok.value = allBin ? Value(static_cast<int64_t>(std::stoull(numStr, nullptr, 2)))
                               : Value::MakeError(I18n::Tr(L"Некорректное двоичное число", L"Invalid binary number"));
        } else if (m_inputBase == 3 && !hasDot) {
            bool allOct = !numStr.empty();
            for (wchar_t ch : numStr) if (ch < L'0' || ch > L'7') allOct = false;
            tok.value = allOct ? Value(static_cast<int64_t>(std::stoull(numStr, nullptr, 8)))
                               : Value::MakeError(I18n::Tr(L"Некорректное восьмеричное число", L"Invalid octal number"));
        } else if (!hasDot && numStr.find(L'e') == std::wstring::npos && numStr.find(L'E') == std::wstring::npos) {
            tok.value = Value(static_cast<int64_t>(std::stoll(numStr)));
        } else {
            tok.value = Value(std::stod(numStr));
        }
    } catch (...) {
        tok.value = Value::MakeError(I18n::Tr(L"Некорректное число", L"Invalid number"));
    }
    return tok;
}

Token Lexer::ReadIdentifierOrKeyword() {
    size_t start = m_pos;
    std::wstring ident;
    while (iswalnum(Peek()) || Peek() == L'_') {
        ident += Get();
    }

    std::wstring lower = ident;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::towlower);

    Token tok;
    tok.pos = start;
    tok.text = ident;

    if (lower == L"div") tok.type = TokenType::DivInt;
    else if (lower == L"mod") tok.type = TokenType::ModInt;
    else if (lower == L"and") tok.type = TokenType::And;
    else if (lower == L"or") tok.type = TokenType::Or;
    else if (lower == L"xor") tok.type = TokenType::Xor;
    else if (lower == L"not") tok.type = TokenType::Not;
    else if (lower == L"shl") tok.type = TokenType::Shl;
    else if (lower == L"shr") tok.type = TokenType::Shr;
    else if (lower == L"pi") {
        tok.type = TokenType::Identifier;
    } else if (lower == L"e" && ident.length() == 1) {
        tok.type = TokenType::Identifier;
    } else if (lower == L"true") {
        tok.type = TokenType::Number;
        tok.value = Value(true);
    } else if (lower == L"false") {
        tok.type = TokenType::Number;
        tok.value = Value(false);
    } else {
        // Check if hex literal in HEX input mode (unless followed by '(' as a function call)
        bool allHex = (m_inputBase == 1 && !ident.empty());
        if (allHex) {
            for (wchar_t ch : ident) {
                if (!iswxdigit(ch)) {
                    allHex = false;
                    break;
                }
            }
            if (allHex) {
                size_t look = m_pos;
                while (look < m_input.size() && iswspace(m_input[look])) look++;
                if (look < m_input.size() && m_input[look] == L'(') allHex = false;
            }
        }
        if (allHex) {
            tok.type = TokenType::Number;
            try {
                tok.value = Value(static_cast<int64_t>(std::stoull(ident, nullptr, 16)));
            } catch (...) {
                tok.value = Value::MakeError(I18n::Tr(L"Переполнение в hex числе", L"Hex number overflow"));
            }
        } else {
            // Check Roman numerals (e.g. XIV, IV, MMXXVI) if all letters are roman
            bool isRom = true;
            for (wchar_t c : ident) {
                wchar_t u = towupper(c);
                if (u != L'I' && u != L'V' && u != L'X' && u != L'L' && u != L'C' && u != L'D' && u != L'M') {
                    isRom = false;
                    break;
                }
            }
            int64_t romVal = isRom ? Value::FromRoman(ident) : 0;
            // Only treat as Roman numeral if length >= 2 (single letters like M, C, D, X, V are variables)
            if (romVal > 0 && ident.length() >= 2) {
                tok.type = TokenType::Number;
                tok.value = Value(romVal);
            } else if (lower == L"null") {
                tok.type = TokenType::Number;
                tok.value = Value(0.0);
            } else {
                tok.type = TokenType::Identifier;
            }
        }
    }

    return tok;
}

std::vector<Token> Lexer::Tokenize() {
    std::vector<Token> tokens;

    while (m_pos < m_input.size()) {
        SkipWhitespace();
        if (m_pos >= m_input.size()) break;

        size_t start = m_pos;
        wchar_t c = Get();

        // Hex starting with $ (Delphi style)
        if (c == L'$' && iswxdigit(Peek())) {
            tokens.push_back(ReadHex());
            continue;
        }

        // Hex starting with 0x or binary starting with 0b
        if (c == L'0' && (Peek() == L'x' || Peek() == L'X')) {
            Get(); // skip 'x'
            tokens.push_back(ReadHex());
            continue;
        }
        if (c == L'0' && (Peek() == L'b' || Peek() == L'B')) {
            Get(); // skip 'b'
            tokens.push_back(ReadBin());
            continue;
        }

        // Binary starting with % if followed by 0 or 1
        if (c == L'%' && (Peek() == L'0' || Peek() == L'1')) {
            tokens.push_back(ReadBin());
            continue;
        }

        // Numbers or Time starting with digit, or dot/comma followed by digit (.7, ,7)
        if (iswdigit(c) || ((c == L'.' || c == L',') && iswdigit(Peek()))) {
            m_pos--; // put back
            if (m_inputBase == 1) {
                size_t scan = m_pos;
                bool hasHexLetters = false;
                while (scan < m_input.size() && iswxdigit(m_input[scan])) {
                    if (iswalpha(m_input[scan])) hasHexLetters = true;
                    scan++;
                }
                if (hasHexLetters && (scan >= m_input.size() || (m_input[scan] != L'.' && m_input[scan] != L':' && m_input[scan] != L'\''))) {
                    std::wstring hexStr;
                    while (iswxdigit(Peek())) hexStr += Get();
                    Token tok;
                    tok.pos = start;
                    tok.type = TokenType::Number;
                    tok.text = hexStr;
                    try {
                        tok.value = Value(static_cast<int64_t>(std::stoull(hexStr, nullptr, 16)));
                    } catch (...) {
                        tok.value = Value::MakeError(I18n::Tr(L"Переполнение в hex числе", L"Hex number overflow"));
                    }
                    tokens.push_back(tok);
                    continue;
                }
            }
            if (m_inputBase == 2) {
                tokens.push_back(ReadBin());
                continue;
            }
            tokens.push_back(ReadNumberOrTime());
            continue;
        }

        // Strings
        if (c == L'\'' || c == L'"') {
            tokens.push_back(ReadString());
            continue;
        }

        // Identifiers
        if (iswalpha(c) || c == L'_') {
            m_pos--;
            tokens.push_back(ReadIdentifierOrKeyword());
            continue;
        }

        // Symbols and Operators
        Token tok;
        tok.pos = start;
        tok.text = std::wstring(1, c);

        switch (c) {
            case L'+': tok.type = TokenType::Plus; break;
            case L'-': tok.type = TokenType::Minus; break;
            case L'*': tok.type = TokenType::Mul; break;
            case L'/': tok.type = TokenType::DivOp; break;
            case L'^': tok.type = TokenType::Power; break;
            case L'%': tok.type = TokenType::Percent; break;
            case L'!':
                if (Match(L'=')) {
                    tok.type = TokenType::Neq;
                    tok.text = L"!=";
                } else {
                    tok.type = TokenType::Factorial;
                }
                break;
            case L'~': tok.type = TokenType::Not; break;
            case L'(': tok.type = TokenType::LParen; break;
            case L')': tok.type = TokenType::RParen; break;
            case L',': tok.type = TokenType::Comma; break;
            case L';': tok.type = TokenType::Semicolon; break;
            case L':':
                if (Match(L'=')) {
                    tok.type = TokenType::Assign;
                    tok.text = L":=";
                } else {
                    // unexpected colon
                    tok.type = TokenType::End;
                }
                break;
            case L'=':
                if (Match(L'=')) {
                    tok.type = TokenType::Eq;
                    tok.text = L"==";
                } else {
                    tok.type = TokenType::Eq;
                }
                break;
            case L'<':
                if (Match(L'=')) {
                    tok.type = TokenType::Lte;
                    tok.text = L"<=";
                } else if (Match(L'>')) {
                    tok.type = TokenType::Neq;
                    tok.text = L"<>";
                } else if (Match(L'<')) {
                    tok.type = TokenType::Shl;
                    tok.text = L"<<";
                } else {
                    tok.type = TokenType::Lt;
                }
                break;
            case L'>':
                if (Match(L'=')) {
                    tok.type = TokenType::Gte;
                    tok.text = L">=";
                } else if (Match(L'>')) {
                    tok.type = TokenType::Shr;
                    tok.text = L">>";
                } else {
                    tok.type = TokenType::Gt;
                }
                break;
            case L'&':
                if (Match(L'&')) {
                    tok.type = TokenType::And;
                    tok.text = L"&&";
                } else {
                    tok.type = TokenType::And;
                }
                break;
            case L'|':
                if (Match(L'|')) {
                    tok.type = TokenType::Or;
                    tok.text = L"||";
                } else {
                    tok.type = TokenType::Or;
                }
                break;
            default:
                continue; // ignore unrecognized char
        }

        tokens.push_back(tok);
    }

    Token endTok;
    endTok.type = TokenType::End;
    endTok.pos = m_pos;
    tokens.push_back(endTok);

    return tokens;
}

} // namespace Core
