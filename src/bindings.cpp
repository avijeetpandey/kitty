/**
 * @file bindings.cpp
 * @brief Emscripten bindings for Kitty interpreter (WASM playground).
 * Redirects print output to JS and supports Asyncify for Slow Mode.
 */

#include "Lexer.h"
#include "Parser.h"
#include "Interpreter.h"
#include <emscripten.h>
#include <emscripten/bind.h>
#include <sstream>
#include <string>

namespace {

int g_stepDelayMs = 0;
std::string g_lastError;

/** Custom streambuf that sends each line to JS via kitty_js_output. */
class JsLineStreambuf : public std::streambuf {
public:
    explicit JsLineStreambuf(void (*callback)(const char*)) : out_(callback) {}

protected:
    std::streamsize xsputn(const char_type* s, std::streamsize n) override {
        for (std::streamsize i = 0; i < n; ++i)
            if (s[i] == '\n') {
                buf_.push_back('\n');
                flushLine();
            } else
                buf_.push_back(s[i]);
        return n;
    }

    int_type overflow(int_type c) override {
        if (c == traits_type::eof()) return traits_type::eof();
        if (c == '\n') {
            buf_.push_back(static_cast<char>(c));
            flushLine();
        } else
            buf_.push_back(static_cast<char>(c));
        return c;
    }

    int sync() override {
        if (!buf_.empty()) {
            flushLine();
        }
        return 0;
    }

private:
    void (*out_)(const char*);
    std::string buf_;

    void flushLine() {
        if (buf_.empty()) return;
        out_(buf_.c_str());
        buf_.clear();
    }
};

void kitty_js_output(const char* text);
void kitty_js_debug(int line, const char* envJson);

}  // namespace

EM_JS(void, kitty_js_output, (const char* text), {
    if (typeof Module !== 'undefined' && Module.kittyOutputCallback) {
        Module.kittyOutputCallback(UTF8ToString(text));
    }
});

EM_JS(void, kitty_js_debug, (int line, const char* envStr), {
    if (typeof Module !== 'undefined' && Module.kittyDebugCallback) {
        Module.kittyDebugCallback(line, UTF8ToString(envStr));
    }
});

/**
 * Runs Kitty source code. Uses a fresh interpreter; output is sent to the
 * JS callback set via Module.kittyOutputCallback. Exceptions are caught and
 * returned as error strings (no WASM abort).
 */
std::string run_code(const std::string& source) {
    g_lastError.clear();
    try {
        std::vector<kitty::Token> tokens = kitty::tokenize(source);
        kitty::Program program = kitty::parse(tokens);

        JsLineStreambuf jsBuf(kitty_js_output);
        std::ostream jsOut(&jsBuf);

        kitty::Interpreter interp;
        interp.setStepDelayMs(g_stepDelayMs);
        interp.setSleepFn([](int ms) {
            emscripten_sleep(ms);  /* Asyncify: yields to browser */
        });
        interp.setDebugCallback([](int line, const std::unordered_map<std::string, double>& env) {
            std::string s;
            for (const auto& p : env)
                s += p.first + "=" + std::to_string(p.second) + "\n";
            kitty_js_debug(line, s.c_str());
        });

        interp.run(program, nullptr, &jsOut);
        jsOut.flush();
        return "";
    } catch (const kitty::ParseError& e) {
        g_lastError = e.what();
        return g_lastError;
    } catch (const std::exception& e) {
        g_lastError = e.what();
        return g_lastError;
    } catch (...) {
        g_lastError = "Unknown error";
        return g_lastError;
    }
}

/** Sets delay in ms between steps (0 = no delay). Used for Slow/Debug mode. */
void set_speed(int ms) {
    g_stepDelayMs = (ms >= 0) ? ms : 0;
}

EMSCRIPTEN_BINDINGS(kitty) {
    emscripten::function("run_code", &run_code);
    emscripten::function("set_speed", &set_speed);
}
