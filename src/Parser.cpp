#include "Parser.h"
#include "SourceLocation.h"
#include <format>
#include <stdexcept>

namespace kitty {

namespace {

class ParserImpl {
public:
    explicit ParserImpl(const std::vector<Token>& tokens) : tokens_(tokens), current_(0) {}

    Program parseProgram() {
        Program program;
        while (!isAtEnd()) {
            if (peek().type == TokenType::END_OF_FILE) break;
            program.push_back(parseStatement());
        }
        return program;
    }

private:
    const std::vector<Token>& tokens_;
    size_t current_;

    const Token& peek() const {
        if (current_ >= tokens_.size()) return tokens_.back();
        return tokens_[current_];
    }

    const Token& previous() const {
        if (current_ == 0) return tokens_.front();
        return tokens_[current_ - 1];
    }

    bool isAtEnd() const {
        return current_ >= tokens_.size() || peek().type == TokenType::END_OF_FILE;
    }

    bool check(TokenType type) const {
        return !isAtEnd() && peek().type == type;
    }

    const Token& advance() {
        if (!isAtEnd()) ++current_;
        return previous();
    }

    void expect(TokenType type, const std::string& expectedDesc) {
        if (check(type)) {
            advance();
            return;
        }
        int line = isAtEnd() ? (tokens_.empty() ? 1 : tokens_.back().line) : peek().line;
        throw ParseError(std::format("Expected {} at line {}", expectedDesc, line));
    }

    Stmt parseStatement() {
        if (check(TokenType::VAR_DECL)) return parseVarDecl();
        if (check(TokenType::PRINT)) return parsePrint();
        if (check(TokenType::IF)) return parseIf();
        if (check(TokenType::REPEAT)) return parseRepeat();
        int line = peek().line;
        throw ParseError(std::format("Expected statement (📦/😺/❓/🔄) at line {}", line));
    }

    static bool isComparison(TokenType t) {
        return t == TokenType::EQ || t == TokenType::NE || t == TokenType::LT ||
               t == TokenType::GT || t == TokenType::LE || t == TokenType::GE;
    }

    Stmt parseVarDecl() {
        SourceLocation loc{peek().line, peek().column};
        advance();  // VAR_DECL
        if (!check(TokenType::IDENTIFIER))
            throw ParseError(std::format("Expected variable name at line {}", peek().line));
        std::string name = advance().lexeme;
        expect(TokenType::ASSIGN, "👈");
        Expr value = parseExpression();
        return std::make_shared<VarDeclStmt>(VarDeclStmt{loc, name, value});
    }

    Stmt parsePrint() {
        SourceLocation loc{peek().line, peek().column};
        advance();  // PRINT
        Expr expr = parseExpression();
        return std::make_shared<PrintStmt>(PrintStmt{loc, expr});
    }

    Stmt parseIf() {
        SourceLocation loc{peek().line, peek().column};
        advance();  // IF
        Expr condition = parseExpression();
        expect(TokenType::LEFT_BRACE, "{");
        std::vector<Stmt> thenBody = parseBlock();
        expect(TokenType::RIGHT_BRACE, "}");
        std::vector<Stmt> elseBody;
        if (check(TokenType::ELSE)) {
            advance();  // ELSE
            expect(TokenType::LEFT_BRACE, "{");
            elseBody = parseBlock();
            expect(TokenType::RIGHT_BRACE, "}");
        }
        return std::make_shared<IfStmt>(IfStmt{loc, condition, thenBody, elseBody});
    }

    Stmt parseRepeat() {
        SourceLocation loc{peek().line, peek().column};
        advance();  // REPEAT
        Expr count = parseExpression();
        expect(TokenType::LEFT_BRACE, "{");
        std::vector<Stmt> body = parseBlock();
        expect(TokenType::RIGHT_BRACE, "}");
        return std::make_shared<RepeatStmt>(RepeatStmt{loc, count, body});
    }

    std::vector<Stmt> parseBlock() {
        std::vector<Stmt> stmts;
        while (!check(TokenType::RIGHT_BRACE) && !isAtEnd() && peek().type != TokenType::END_OF_FILE)
            stmts.push_back(parseStatement());
        return stmts;
    }

    Expr parseExpression() {
        return parseComparison();
    }

    Expr parseComparison() {
        Expr left = parseAdditive();
        while (isComparison(peek().type)) {
            Token op = advance();
            std::string opStr = op.lexeme;
            Expr right = parseAdditive();
            left = makeBinary(left, opStr, right);
        }
        return left;
    }

    Expr parseAdditive() {
        Expr left = parseMultiplicative();
        while (check(TokenType::PLUS) || check(TokenType::MINUS)) {
            Token op = advance();
            Expr right = parseMultiplicative();
            std::string opStr = (op.type == TokenType::PLUS) ? "+" : "-";
            left = makeBinary(left, opStr, right);
        }
        return left;
    }

    Expr parseMultiplicative() {
        Expr left = parseUnary();
        while (check(TokenType::MUL) || check(TokenType::DIV)) {
            Token op = advance();
            Expr right = parseUnary();
            std::string opStr = (op.type == TokenType::MUL) ? "*" : "/";
            left = makeBinary(left, opStr, right);
        }
        return left;
    }

    Expr parseUnary() {
        if (check(TokenType::PLUS)) {
            advance();
            return parseUnary();
        }
        if (check(TokenType::MINUS)) {
            advance();
            Expr operand = parseUnary();
            return makeBinary(makeNumber(0), "-", operand);
        }
        return parsePrimary();
    }

    Expr parsePrimary() {
        if (check(TokenType::NUMBER)) {
            double v = advance().numberValue;
            return makeNumber(v);
        }
        if (check(TokenType::STRING)) {
            std::string lex = advance().lexeme;
            if (lex.size() >= 2) lex = lex.substr(1, lex.size() - 2);
            return makeString(lex);
        }
        if (check(TokenType::IDENTIFIER)) {
            std::string name = advance().lexeme;
            return makeVariable(name);
        }
        if (check(TokenType::LEFT_PAREN)) {
            advance();
            Expr e = parseExpression();
            expect(TokenType::RIGHT_PAREN, ")");
            return e;
        }
        if (check(TokenType::INPUT)) {
            advance();
            return makeInput();
        }
        throw ParseError(std::format("Expected expression at line {}", peek().line));
    }
};

}  // namespace

Program parse(const std::vector<Token>& tokens) {
    ParserImpl p(tokens);
    return p.parseProgram();
}

}  // namespace kitty
