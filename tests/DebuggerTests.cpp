/**
 * @file DebuggerTests.cpp
 * @brief Unit tests for the Time Travel Debugger (callback and step count).
 */

#include "Lexer.h"
#include "Parser.h"
#include "Interpreter.h"
#include <gtest/gtest.h>
#include <sstream>

using namespace kitty;

/**
 * Counts how many times the debug callback is invoked (once per statement execution).
 */
TEST(DebuggerTests, CallbackFiresBeforeEveryStatement) {
    std::string source = "\xF0\x9F\x93\xA6 x \xF0\x9F\x91\x88 1\n\xF0\x9F\x98\xBA x\n\xF0\x9F\x98\xBA 2";  // 📦 x 👈 1  😺 x  😺 2
    auto tokens = tokenize(source);
    Program program = parse(tokens);
    int callbackCount = 0;
    Interpreter interp;
    interp.setDebugCallback([&callbackCount](int, const std::unordered_map<std::string, double>&) {
        ++callbackCount;
    });
    std::ostringstream out;
    interp.run(program, nullptr, &out);
    EXPECT_EQ(callbackCount, 3) << "Expected 3 statements: VarDecl, Print, Print";
}

/**
 * For a repeat loop, callback must fire for the loop statement and for each
 * statement inside the loop body, for each iteration.
 */
TEST(DebuggerTests, CallbackFiresCorrectTimesForRepeatLoop) {
    std::string source = "\xF0\x9F\x94\x84 3 {\n\xF0\x9F\x98\xBA \"a\"\n}\n";  // 🔄 3 { 😺 "a" }
    auto tokens = tokenize(source);
    Program program = parse(tokens);
    int callbackCount = 0;
    Interpreter interp;
    interp.setDebugCallback([&callbackCount](int, const std::unordered_map<std::string, double>&) {
        ++callbackCount;
    });
    std::ostringstream out;
    interp.run(program, nullptr, &out);
    // 1 (REPEAT stmt) + 3 iterations * 1 (print) = 4
    EXPECT_EQ(callbackCount, 4) << "1 for REPEAT + 3 for each Print inside loop";
}

/**
 * Callback receives the correct line number for each statement.
 */
TEST(DebuggerTests, CallbackReceivesCorrectLineNumbers) {
    std::string source = "\xF0\x9F\x93\xA6 a \xF0\x9F\x91\x88 1\n\xF0\x9F\x98\xBA a\n\xF0\x9F\x98\xBA 2";  // 📦 a 👈 1  😺 a  😺 2
    auto tokens = tokenize(source);
    Program program = parse(tokens);
    std::vector<int> lines;
    Interpreter interp;
    interp.setDebugCallback([&lines](int line, const std::unordered_map<std::string, double>&) {
        lines.push_back(line);
    });
    std::ostringstream out;
    interp.run(program, nullptr, &out);
    ASSERT_EQ(lines.size(), 3u);
    EXPECT_EQ(lines[0], 1);
    EXPECT_EQ(lines[1], 2);
    EXPECT_EQ(lines[2], 3);
}

/**
 * Callback receives the current environment (variable map) at each step.
 */
TEST(DebuggerTests, CallbackReceivesEnvironmentSnapshot) {
    std::string source = "\xF0\x9F\x93\xA6 score \xF0\x9F\x91\x88 10\n\xF0\x9F\x93\xA6 x \xF0\x9F\x91\x88 5\n\xF0\x9F\x98\xBA score";  // 3 stmts
    auto tokens = tokenize(source);
    Program program = parse(tokens);
    std::vector<std::unordered_map<std::string, double>> envs;
    Interpreter interp;
    interp.setDebugCallback([&envs](int, const std::unordered_map<std::string, double>& env) {
        envs.push_back(env);
    });
    std::ostringstream out;
    interp.run(program, nullptr, &out);
    ASSERT_EQ(envs.size(), 3u) << "Three statements => three callbacks";
    EXPECT_EQ(envs[0].size(), 0u) << "Before first statement, env is empty";
    EXPECT_EQ(envs[1].at("score"), 10.0) << "After first stmt, score=10";
    EXPECT_EQ(envs[2].at("score"), 10.0);
    EXPECT_EQ(envs[2].at("x"), 5.0) << "After second stmt, both variables";
}
