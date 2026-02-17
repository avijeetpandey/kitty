#ifndef KITTY_AST_H
#define KITTY_AST_H

#include "SourceLocation.h"
#include <memory>
#include <string>
#include <vector>

namespace kitty {

struct ASTNode;

// Expressions
struct BinaryExpr;
struct NumberExpr;
struct StringExpr;
struct VariableExpr;
struct InputExpr;

using Expr = std::variant<
    std::shared_ptr<BinaryExpr>,
    std::shared_ptr<NumberExpr>,
    std::shared_ptr<StringExpr>,
    std::shared_ptr<VariableExpr>,
    std::shared_ptr<InputExpr>
>;

struct BinaryExpr {
    Expr left;
    std::string op;  // "+", "-", "*", "/", "==", "!=", "<", ">", "<=", ">="
    Expr right;
};

struct NumberExpr {
    double value;
};

struct StringExpr {
    std::string value;
};

struct VariableExpr {
    std::string name;
};

struct InputExpr {};

// Statements (each carries SourceLocation for debugger and errors)
struct VarDeclStmt;
struct PrintStmt;
struct IfStmt;
struct RepeatStmt;
struct BlockStmt;

using Stmt = std::variant<
    std::shared_ptr<VarDeclStmt>,
    std::shared_ptr<PrintStmt>,
    std::shared_ptr<IfStmt>,
    std::shared_ptr<RepeatStmt>,
    std::shared_ptr<BlockStmt>
>;

struct VarDeclStmt {
    SourceLocation location;
    std::string name;
    Expr value;
};

struct PrintStmt {
    SourceLocation location;
    Expr expression;
};

struct IfStmt {
    SourceLocation location;
    Expr condition;
    std::vector<Stmt> thenBody;
    std::vector<Stmt> elseBody;
};

struct RepeatStmt {
    SourceLocation location;
    Expr count;
    std::vector<Stmt> body;
};

struct BlockStmt {
    SourceLocation location;
    std::vector<Stmt> statements;
};

// Program = list of statements
using Program = std::vector<Stmt>;

// Helper constructors (location set by parser)
inline std::shared_ptr<NumberExpr> makeNumber(double v) {
    return std::make_shared<NumberExpr>(NumberExpr{v});
}
inline std::shared_ptr<StringExpr> makeString(std::string s) {
    return std::make_shared<StringExpr>(StringExpr{std::move(s)});
}
inline std::shared_ptr<VariableExpr> makeVariable(std::string name) {
    return std::make_shared<VariableExpr>(VariableExpr{std::move(name)});
}
inline std::shared_ptr<BinaryExpr> makeBinary(Expr l, std::string op, Expr r) {
    return std::make_shared<BinaryExpr>(BinaryExpr{std::move(l), std::move(op), std::move(r)});
}
inline std::shared_ptr<InputExpr> makeInput() {
    return std::make_shared<InputExpr>(InputExpr{});
}

/** Returns the source line number of the given statement (for debugger). */
inline int getStmtLine(const Stmt& stmt) {
    return std::visit([](const auto& s) { return s->location.line; }, stmt);
}

}  // namespace kitty

#endif  // KITTY_AST_H
