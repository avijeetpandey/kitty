#ifndef KITTY_INTERPRETER_H
#define KITTY_INTERPRETER_H

#include "AST.h"
#include <iosfwd>
#include <unordered_map>

namespace kitty {

class Interpreter {
public:
    void run(const Program& program,
            std::istream* input = nullptr,
            std::ostream* output = nullptr);

private:
    std::unordered_map<std::string, double> environment_;
    std::istream* input_{nullptr};
    std::ostream* output_{nullptr};

    void execute(const Stmt& stmt);
    double evaluate(const Expr& expr);

    double evalBinary(const BinaryExpr& e);
    double evalNumber(const NumberExpr& e);
    double evalVariable(const VariableExpr& e);
    void evalPrint(const Expr& expr);
};

}  // namespace kitty

#endif  // KITTY_INTERPRETER_H
