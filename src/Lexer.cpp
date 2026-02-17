#include "Lexer.h"
#include <cctype>
#include <cstring>
#include <stdexcept>

namespace kitty {

namespace {

// UTF-8: return number of bytes for the code point starting at pos, or 0 if invalid.
inline size_t utf8CodePointLength(const std::string& s, size_t pos) {
    if (pos >= s.size()) return 0;
    unsigned char b = static_cast<unsigned char>(s[pos]);
    if ((b & 0x80) == 0) return 1;
    if ((b & 0xE0) == 0xC0) return 2;
    if ((b & 0xF0) == 0xE0) return 3;
    if ((b & 0xF8) == 0xF0) return 4;
    return 0;
}

// Compare substring of s starting at pos with the UTF-8 string literal (e.g. u8"\xF0\x9F\x93\xA6").
inline bool matchUtf8(const std::string& s, size_t pos, const char* utf8Seq) {
    size_t len = std::strlen(utf8Seq);
    if (pos + len > s.size()) return false;
    return s.compare(pos, len, utf8Seq) == 0;
}

// Emoji UTF-8 sequences (as in source file)
const char* E_VAR_DECL  = "\xF0\x9F\x93\xA6";  // 📦
const char* E_ASSIGN    = "\xF0\x9F\x91\x88";  // 👈
const char* E_PRINT     = "\xF0\x9F\x98\xBA";  // 😺
const char* E_PLUS      = "\xE2\x9E\x95";      // ➕
const char* E_MINUS     = "\xE2\x9E\x96";      // ➖
const char* E_MUL       = "\xE2\x9C\x96";      // ✖ (single codepoint; ✖️ = ✖ + FE0F, we accept both)
const char* E_MUL_VS    = "\xE2\x9C\x96\xEF\xB8\x8F";  // ✖️
const char* E_DIV       = "\xE2\x9E\x97";      // ➗
const char* E_IF        = "\xE2\x9D\x93";      // ❓
const char* E_REPEAT    = "\xF0\x9F\x94\x84";  // 🔄
const char* E_COMMENT   = "\xF0\x9F\xA7\xB6";  // 🧶
const char* E_ELSE      = "\xF0\x9F\x99\x80";  // 🙀
const char* E_INPUT     = "\xF0\x9F\x8E\xA4";  // 🎤

}  // namespace

std::vector<Token> tokenize(const std::string& source) {
    std::vector<Token> tokens;
    size_t i = 0;
    int line = 1;
    size_t lineStart = 0;  /* index of first character of current line (for column) */

    auto makeToken = [&](TokenType type, const std::string& lexeme, double numVal, size_t tokenStart) {
        int column = static_cast<int>(tokenStart - lineStart + 1);
        if (column < 1) column = 1;
        tokens.push_back(Token{type, lexeme, numVal, line, column});
    };

    while (i < source.size()) {
        size_t start = i;

        // Comment: 🧶 ... until end of line
        if (matchUtf8(source, i, E_COMMENT)) {
            i += std::strlen(E_COMMENT);
            while (i < source.size() && source[i] != '\n') {
                if (utf8CodePointLength(source, i))
                    i += utf8CodePointLength(source, i);
                else
                    ++i;
            }
            continue;
        }

        // Emoji keywords (multi-byte first to avoid partial matches)
        if (matchUtf8(source, i, E_VAR_DECL))  { i += std::strlen(E_VAR_DECL);  makeToken(TokenType::VAR_DECL, std::string(E_VAR_DECL), 0.0, start); continue; }
        if (matchUtf8(source, i, E_ASSIGN))    { i += std::strlen(E_ASSIGN);    makeToken(TokenType::ASSIGN,   std::string(E_ASSIGN),    0.0, start); continue; }
        if (matchUtf8(source, i, E_PRINT))     { i += std::strlen(E_PRINT);     makeToken(TokenType::PRINT,    std::string(E_PRINT),     0.0, start); continue; }
        if (matchUtf8(source, i, E_REPEAT))   { i += std::strlen(E_REPEAT);    makeToken(TokenType::REPEAT,   std::string(E_REPEAT),    0.0, start); continue; }

        if (matchUtf8(source, i, E_MUL_VS))    { i += std::strlen(E_MUL_VS);    makeToken(TokenType::MUL,      std::string(E_MUL_VS),    0.0, start); continue; }
        if (matchUtf8(source, i, E_MUL))       { i += std::strlen(E_MUL);       makeToken(TokenType::MUL,      std::string(E_MUL),       0.0, start); continue; }
        if (matchUtf8(source, i, E_PLUS))      { i += std::strlen(E_PLUS);      makeToken(TokenType::PLUS,     std::string(E_PLUS),       0.0, start); continue; }
        if (matchUtf8(source, i, E_MINUS))     { i += std::strlen(E_MINUS);     makeToken(TokenType::MINUS,   std::string(E_MINUS),      0.0, start); continue; }
        if (matchUtf8(source, i, E_DIV))       { i += std::strlen(E_DIV);       makeToken(TokenType::DIV,      std::string(E_DIV),        0.0, start); continue; }
        if (matchUtf8(source, i, E_IF))        { i += std::strlen(E_IF);        makeToken(TokenType::IF,      std::string(E_IF),         0.0, start); continue; }
        // ASCII math operators (alternative to emoji)
        if (source[i] == '+') { ++i; makeToken(TokenType::PLUS,  "+", 0.0, start); continue; }
        if (source[i] == '-') { ++i; makeToken(TokenType::MINUS, "-", 0.0, start); continue; }
        if (source[i] == '*') { ++i; makeToken(TokenType::MUL,   "*", 0.0, start); continue; }
        if (source[i] == '/') { ++i; makeToken(TokenType::DIV,   "/", 0.0, start); continue; }
        if (matchUtf8(source, i, E_ELSE))      { i += std::strlen(E_ELSE);      makeToken(TokenType::ELSE,     std::string(E_ELSE),       0.0, start); continue; }
        if (matchUtf8(source, i, E_INPUT))     { i += std::strlen(E_INPUT);     makeToken(TokenType::INPUT,   std::string(E_INPUT),      0.0, start); continue; }

        // Comparison operators (two-char before single-char)
        if (i + 2 <= source.size() && source.substr(i, 2) == "==") { i += 2; makeToken(TokenType::EQ, "==", 0.0, start); continue; }
        if (i + 2 <= source.size() && source.substr(i, 2) == "!=") { i += 2; makeToken(TokenType::NE, "!=", 0.0, start); continue; }
        if (i + 2 <= source.size() && source.substr(i, 2) == "<=") { i += 2; makeToken(TokenType::LE, "<=", 0.0, start); continue; }
        if (i + 2 <= source.size() && source.substr(i, 2) == ">=") { i += 2; makeToken(TokenType::GE, ">=", 0.0, start); continue; }
        if (source[i] == '<') { ++i; makeToken(TokenType::LT, "<", 0.0, start); continue; }
        if (source[i] == '>') { ++i; makeToken(TokenType::GT, ">", 0.0, start); continue; }

        // Single-char punctuation (ASCII)
        if (source[i] == '(') { ++i; makeToken(TokenType::LEFT_PAREN,  "(", 0.0, start); continue; }
        if (source[i] == ')') { ++i; makeToken(TokenType::RIGHT_PAREN, ")", 0.0, start); continue; }
        if (source[i] == '{') { ++i; makeToken(TokenType::LEFT_BRACE,  "{", 0.0, start); continue; }
        if (source[i] == '}') { ++i; makeToken(TokenType::RIGHT_BRACE, "}", 0.0, start); continue; }

        // String: " ... "
        if (source[i] == '"') {
            ++i;
            std::string value;
            while (i < source.size() && source[i] != '"') {
                if (source[i] == '\\' && i + 1 < source.size()) {
                    ++i;
                    if (source[i] == 'n') value += '\n';
                    else if (source[i] == 't') value += '\t';
                    else if (source[i] == '"') value += '"';
                    else value += source[i];
                    ++i;
                } else if (source[i] == '\n') {
                    throw std::runtime_error(std::string("Unterminated string at line ") + std::to_string(line));
                } else {
                    size_t clen = utf8CodePointLength(source, i);
                    if (clen) { value.append(source, i, clen); i += clen; }
                    else { value += source[i]; ++i; }
                }
            }
            if (i >= source.size())
                throw std::runtime_error(std::string("Unterminated string at line ") + std::to_string(line));
            ++i;  // closing "
            makeToken(TokenType::STRING, "\"" + value + "\"", 0.0, start);
            continue;
        }

        // Number
        if (std::isdigit(static_cast<unsigned char>(source[i])) || (source[i] == '.' && i + 1 < source.size() && std::isdigit(static_cast<unsigned char>(source[i + 1])))) {
            size_t numStart = i;
            if (source[i] == '.') ++i;
            while (i < source.size() && std::isdigit(static_cast<unsigned char>(source[i]))) ++i;
            if (i < source.size() && source[i] == '.') {
                ++i;
                while (i < source.size() && std::isdigit(static_cast<unsigned char>(source[i]))) ++i;
            }
            std::string numStr = source.substr(numStart, i - numStart);
            double val = std::stod(numStr);
            makeToken(TokenType::NUMBER, numStr, val, numStart);
            continue;
        }

        // Identifier (variable name): allow Unicode letters/numbers after first letter
        {
            size_t cpLen = utf8CodePointLength(source, i);
            if (cpLen && (std::isalpha(static_cast<unsigned char>(source[i])) || (cpLen > 1))) {
                size_t idStart = i;
                i += cpLen;
                while (i < source.size()) {
                    size_t len = utf8CodePointLength(source, i);
                    if (len == 0) { ++i; break; }
                    unsigned char b = static_cast<unsigned char>(source[i]);
                    if (std::isalnum(b) || b == '_' || len > 1) {
                        i += len;
                    } else
                        break;
                }
                makeToken(TokenType::IDENTIFIER, source.substr(idStart, i - idStart), 0.0, idStart);
                continue;
            }
        }

        // Whitespace
        if (source[i] == '\n') { ++i; ++line; lineStart = i; continue; }
        if (source[i] == ' ' || source[i] == '\t' || source[i] == '\r') { ++i; continue; }

        // Unknown: advance one UTF-8 code point or one byte
        size_t ulen = utf8CodePointLength(source, i);
        if (ulen) i += ulen;
        else ++i;
        makeToken(TokenType::INVALID, source.substr(start, i - start), 0.0, start);
    }

    makeToken(TokenType::END_OF_FILE, "", 0.0, i);
    return tokens;
}

}  // namespace kitty
