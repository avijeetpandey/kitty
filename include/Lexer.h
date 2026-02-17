#ifndef KITTY_LEXER_H
#define KITTY_LEXER_H

#include "TokenType.h"
#include <string>
#include <vector>

namespace kitty {

struct Token {
    TokenType type;
    std::string lexeme;
    double numberValue{0.0};
    int line{1};
};

std::vector<Token> tokenize(const std::string& source);

}  // namespace kitty

#endif  // KITTY_LEXER_H
