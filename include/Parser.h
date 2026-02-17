#ifndef KITTY_PARSER_H
#define KITTY_PARSER_H

#include "Lexer.h"
#include "TokenType.h"
#include "AST.h"
#include <exception>
#include <string>
#include <vector>

namespace kitty {

class ParseError : public std::exception {
public:
    explicit ParseError(std::string message) : message_(std::move(message)) {}
    const char* what() const noexcept override { return message_.c_str(); }

private:
    std::string message_;
};

Program parse(const std::vector<Token>& tokens);

}  // namespace kitty

#endif  // KITTY_PARSER_H
