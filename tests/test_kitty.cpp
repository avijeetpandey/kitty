#include "Lexer.h"
#include "Parser.h"
#include "Interpreter.h"
#include "TokenType.h"
#include <catch2/catch_test_macros.hpp>
#include <sstream>

using namespace kitty;

TEST_CASE("Lexer tokenizes emoji keywords", "[lexer]") {
    std::string source = "\xF0\x9F\x93\xA6 x \xF0\x9F\x91\x88 1";  // 📦 x 👈 1
    auto tokens = tokenize(source);
    REQUIRE(tokens.size() >= 4);
    REQUIRE(tokens[0].type == TokenType::VAR_DECL);
    REQUIRE(tokens[1].type == TokenType::IDENTIFIER);
    REQUIRE(tokens[2].type == TokenType::ASSIGN);
    REQUIRE(tokens[3].type == TokenType::NUMBER);
    REQUIRE(tokens[3].numberValue == 1.0);
}

TEST_CASE("Lexer tokenizes comparison operators", "[lexer]") {
    std::string source = "a == 5 != 3 < 4 > 2 <= 6 >= 1";
    auto tokens = tokenize(source);
    REQUIRE(tokens.size() >= 12);
    auto types = {TokenType::IDENTIFIER, TokenType::EQ, TokenType::NUMBER,
                  TokenType::NE, TokenType::NUMBER, TokenType::LT, TokenType::NUMBER,
                  TokenType::GT, TokenType::NUMBER, TokenType::LE, TokenType::NUMBER,
                  TokenType::GE, TokenType::NUMBER};
    size_t i = 0;
    for (TokenType t : types) {
        if (i < tokens.size()) REQUIRE(tokens[i].type == t);
        ++i;
    }
}

TEST_CASE("Lexer skips comments", "[lexer]") {
    std::string source = "\xF0\x9F\xA7\xB6 comment\n\xF0\x9F\x98\xBA 1";  // 🧶 comment then 😺 1
    auto tokens = tokenize(source);
    REQUIRE(tokens[0].type == TokenType::PRINT);
    REQUIRE(tokens[1].type == TokenType::NUMBER);
}

TEST_CASE("Parser accepts valid program", "[parser]") {
    std::string source = "\xF0\x9F\x93\xA6 x \xF0\x9F\x91\x88 10 \n \xF0\x9F\x98\xBA x";  // 📦 x 👈 10 😺 x
    auto tokens = tokenize(source);
    REQUIRE_NOTHROW(parse(tokens));
    Program p = parse(tokens);
    REQUIRE(p.size() == 2);
}

TEST_CASE("Parser throws on invalid statement", "[parser]") {
    std::string source = "99";
    auto tokens = tokenize(source);
    REQUIRE_THROWS_AS(parse(tokens), ParseError);
}

TEST_CASE("Parser parses if-else", "[parser]") {
    std::string source = "\xE2\x9D\x93 0 { \xF0\x9F\x98\xBA \"a\" } \xF0\x9F\x99\x80 { \xF0\x9F\x98\xBA \"b\" }";  // ❓ 0 { 😺 "a" } 🙀 { 😺 "b" }
    auto tokens = tokenize(source);
    Program p = parse(tokens);
    REQUIRE(p.size() == 1);
}

TEST_CASE("Parser parses comparison expressions", "[parser]") {
    std::string source = "\xF0\x9F\x98\xBA 1 == 1";  // 😺 1 == 1
    auto tokens = tokenize(source);
    Program p = parse(tokens);
    REQUIRE(p.size() == 1);
}

TEST_CASE("Interpreter runs print and variable", "[interpreter]") {
    std::string source = "\xF0\x9F\x93\xA6 n \xF0\x9F\x91\x88 42\n\xF0\x9F\x98\xBA n";  // 📦 n 👈 42 😺 n
    auto tokens = tokenize(source);
    Program p = parse(tokens);
    std::ostringstream out;
    Interpreter interp;
    interp.run(p, nullptr, &out);
    REQUIRE(out.str() == "42\n");
}

TEST_CASE("Interpreter math and comparison", "[interpreter]") {
    std::string source =
        "\xF0\x9F\x98\xBA 2 \xE2\x9E\x95 3\n"   // 😺 2 ➕ 3
        "\xF0\x9F\x98\xBA 1 == 1\n"             // 😺 1 == 1
        "\xF0\x9F\x98\xBA 1 != 0\n";            // 😺 1 != 0
    auto tokens = tokenize(source);
    Program p = parse(tokens);
    std::ostringstream out;
    Interpreter interp;
    interp.run(p, nullptr, &out);
    REQUIRE(out.str() == "5\n1\n1\n");
}

TEST_CASE("Interpreter if-else", "[interpreter]") {
    std::string source =
        "\xE2\x9D\x93 0 { \xF0\x9F\x98\xBA \"then\" } \xF0\x9F\x99\x80 { \xF0\x9F\x98\xBA \"else\" }";  // ❓ 0 { 😺 "then" } 🙀 { 😺 "else" }
    auto tokens = tokenize(source);
    Program p = parse(tokens);
    std::ostringstream out;
    Interpreter interp;
    interp.run(p, nullptr, &out);
    REQUIRE(out.str() == "else\n");
}

TEST_CASE("Interpreter repeat loop", "[interpreter]") {
    std::string source = "\xF0\x9F\x94\x84 2 { \xF0\x9F\x98\xBA \"x\" }";  // 🔄 2 { 😺 "x" }
    auto tokens = tokenize(source);
    Program p = parse(tokens);
    std::ostringstream out;
    Interpreter interp;
    interp.run(p, nullptr, &out);
    REQUIRE(out.str() == "x\nx\n");
}

TEST_CASE("Interpreter input expression", "[interpreter]") {
    std::string source = "\xF0\x9F\x98\xBA \xF0\x9F\x8E\xA4";  // 😺 🎤
    auto tokens = tokenize(source);
    Program p = parse(tokens);
    std::istringstream in(" -7.5 ");
    std::ostringstream out;
    Interpreter interp;
    interp.run(p, &in, &out);
    REQUIRE(out.str() == "-7.5\n");
}

TEST_CASE("Interpreter division by zero throws", "[interpreter]") {
    std::string source = "\xF0\x9F\x98\xBA 1 \xE2\x9E\x97 0";  // 😺 1 ➗ 0
    auto tokens = tokenize(source);
    Program p = parse(tokens);
    std::ostringstream out;
    Interpreter interp;
    REQUIRE_THROWS(interp.run(p, nullptr, &out));
}

TEST_CASE("Interpreter undefined variable throws", "[interpreter]") {
    std::string source = "\xF0\x9F\x98\xBA nosuch";  // 😺 nosuch
    auto tokens = tokenize(source);
    Program p = parse(tokens);
    std::ostringstream out;
    Interpreter interp;
    REQUIRE_THROWS(interp.run(p, nullptr, &out));
}
