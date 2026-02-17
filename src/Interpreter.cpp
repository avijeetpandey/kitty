#include "Interpreter.h"
#include <format>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <chrono>
#include <variant>

namespace kitty {

namespace {

class RuntimeError : public std::runtime_error {
public:
    explicit RuntimeError(const std::string& msg) : std::runtime_error(msg) {}
};

}  // namespace

void Interpreter::run(const Program& program,
                     std::istream* input,
                     std::ostream* output) {
    input_ = input ? input : &std::cin;
    output_ = output ? output : &std::cout;
    for (const Stmt& stmt : program)
        execute(stmt);
}

void Interpreter::onBeforeStatement(int line) {
    if (debugCallback_)
        debugCallback_(line, environment_);
    if (stepDelayMs_ > 0) {
        if (sleepFn_)
            sleepFn_(stepDelayMs_);
        else
            std::this_thread::sleep_for(std::chrono::milliseconds(stepDelayMs_));
    }
}

void Interpreter::execute(const Stmt& stmt) {
    onBeforeStatement(getStmtLine(stmt));
    std::visit([this](const auto& s) {
        using T = std::decay_t<decltype(s)>;
        if constexpr (std::is_same_v<T, std::shared_ptr<VarDeclStmt>>) {
            double value = evaluate(s->value);
            environment_[s->name] = value;
        } else if constexpr (std::is_same_v<T, std::shared_ptr<PrintStmt>>) {
            evalPrint(s->expression);
        } else if constexpr (std::is_same_v<T, std::shared_ptr<IfStmt>>) {
            double cond = evaluate(s->condition);
            if (cond != 0.0) {
                for (const Stmt& sub : s->thenBody) execute(sub);
            } else {
                for (const Stmt& sub : s->elseBody) execute(sub);
            }
        } else if constexpr (std::is_same_v<T, std::shared_ptr<RepeatStmt>>) {
            double countVal = evaluate(s->count);
            int times = static_cast<int>(countVal);
            if (times < 0) throw RuntimeError("Repeat count must be non-negative");
            for (int i = 0; i < times; ++i) {
                for (const Stmt& sub : s->body) execute(sub);
            }
        } else if constexpr (std::is_same_v<T, std::shared_ptr<BlockStmt>>) {
            for (const Stmt& sub : s->statements) execute(sub);
        }
    }, stmt);
}

double Interpreter::evaluate(const Expr& expr) {
    return std::visit([this](const auto& e) -> double {
        using T = std::decay_t<decltype(e)>;
        if constexpr (std::is_same_v<T, std::shared_ptr<BinaryExpr>>) return evalBinary(*e);
        if constexpr (std::is_same_v<T, std::shared_ptr<NumberExpr>>) return evalNumber(*e);
        if constexpr (std::is_same_v<T, std::shared_ptr<StringExpr>>) return 0.0;  // string for print only
        if constexpr (std::is_same_v<T, std::shared_ptr<VariableExpr>>) return evalVariable(*e);
        if constexpr (std::is_same_v<T, std::shared_ptr<InputExpr>>) { double v; *input_ >> v; return v; }
        return 0.0;
    }, expr);
}

double Interpreter::evalBinary(const BinaryExpr& e) {
    double left = evaluate(e.left);
    double right = evaluate(e.right);
    if (e.op == "+") return left + right;
    if (e.op == "-") return left - right;
    if (e.op == "*") return left * right;
    if (e.op == "/") {
        if (right == 0.0) throw RuntimeError("Division by zero");
        return left / right;
    }
    if (e.op == "==") return (left == right) ? 1.0 : 0.0;
    if (e.op == "!=") return (left != right) ? 1.0 : 0.0;
    if (e.op == "<") return (left < right) ? 1.0 : 0.0;
    if (e.op == ">") return (left > right) ? 1.0 : 0.0;
    if (e.op == "<=") return (left <= right) ? 1.0 : 0.0;
    if (e.op == ">=") return (left >= right) ? 1.0 : 0.0;
    throw RuntimeError(std::format("Unknown operator: {}", e.op));
}

double Interpreter::evalNumber(const NumberExpr& e) {
    return e.value;
}

double Interpreter::evalVariable(const VariableExpr& e) {
    auto it = environment_.find(e.name);
    if (it == environment_.end())
        throw RuntimeError(std::format("Variable '{}' is not defined", e.name));
    return it->second;
}

void Interpreter::evalPrint(const Expr& expr) {
    std::visit([this, &expr](const auto& e) {
        using T = std::decay_t<decltype(e)>;
        if constexpr (std::is_same_v<T, std::shared_ptr<StringExpr>>) {
            *output_ << e->value;
        } else {
            *output_ << evaluate(expr);
        }
        *output_ << std::endl;
    }, expr);
}

}  // namespace kitty
