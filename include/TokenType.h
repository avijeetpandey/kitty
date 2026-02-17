#ifndef KITTY_TOKEN_TYPE_H
#define KITTY_TOKEN_TYPE_H

namespace kitty {

enum class TokenType {
    // Emoji keywords
    VAR_DECL,   // 📦
    ASSIGN,     // 👈
    PRINT,      // 😺
    PLUS,       // ➕
    MINUS,      // ➖
    MUL,        // ✖️
    DIV,        // ➗
    IF,         // ❓
    ELSE,       // 🙀
    REPEAT,     // 🔄
    INPUT,      // 🎤
    COMMENT,    // 🧶 (consumed in lexer)

    // Comparison operators
    EQ,         // ==
    NE,         // !=
    LT,         // <
    GT,         // >
    LE,         // <=
    GE,         // >=

    // Literals and identifiers
    NUMBER,
    STRING,
    IDENTIFIER,

    // Punctuation
    LEFT_PAREN,
    RIGHT_PAREN,
    LEFT_BRACE,
    RIGHT_BRACE,

    // Special
    END_OF_FILE,
    INVALID
};

}  // namespace kitty

#endif  // KITTY_TOKEN_TYPE_H
