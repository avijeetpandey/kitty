#ifndef KITTY_INTERPRETER_H
#define KITTY_INTERPRETER_H

#include "AST.h"
#include <functional>
#include <iosfwd>
#include <unordered_map>

namespace kitty {

/** Callback invoked before each statement execution: (line_number, environment snapshot). */
using DebugCallback = std::function<void(int line_number, const std::unordered_map<std::string, double>& env)>;

/** Optional sleep function (used by WASM Asyncify); signature (milliseconds). */
using SleepFn = std::function<void(int ms)>;

/**
 * Interpreter for Kitty programs. Supports optional debug callback and step delay
 * for time-travel debugging and web playground Slow Mode.
 */
class Interpreter {
public:
    /** Runs the program; optional streams for I/O (default stdin/stdout). */
    void run(const Program& program,
            std::istream* input = nullptr,
            std::ostream* output = nullptr);

    /** @brief Sets callback invoked before every statement (for time-travel debugger). */
    void setDebugCallback(DebugCallback cb) { debugCallback_ = std::move(cb); }
    /** @brief Sets delay in ms between steps (0 = no delay). Slow Mode uses this. */
    void setStepDelayMs(int ms) { stepDelayMs_ = ms; }
    /** @brief Sets custom sleep (e.g. Asyncify in WASM). If not set, uses std::this_thread::sleep_for. */
    void setSleepFn(SleepFn fn) { sleepFn_ = std::move(fn); }

    /** @brief Read-only access to current environment (for UI variable inspector). */
    const std::unordered_map<std::string, double>& environment() const { return environment_; }

private:
    std::unordered_map<std::string, double> environment_;
    std::istream* input_{nullptr};
    std::ostream* output_{nullptr};
    DebugCallback debugCallback_;
    int stepDelayMs_{0};
    SleepFn sleepFn_;

    void execute(const Stmt& stmt);
    void onBeforeStatement(int line);
    double evaluate(const Expr& expr);

    double evalBinary(const BinaryExpr& e);
    double evalNumber(const NumberExpr& e);
    double evalVariable(const VariableExpr& e);
    void evalPrint(const Expr& expr);
};

}  // namespace kitty

#endif  // KITTY_INTERPRETER_H
