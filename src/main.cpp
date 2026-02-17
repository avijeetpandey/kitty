#include "Lexer.h"
#include "Parser.h"
#include "Interpreter.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace {

std::string readFile(const std::string& path) {
    std::ifstream f(path);
    if (!f.is_open()) {
        throw std::runtime_error("Could not open file: " + path);
    }
    std::ostringstream out;
    out << f.rdbuf();
    return out.str();
}

void runFile(const std::string& path) {
    std::string source = readFile(path);
    std::vector<kitty::Token> tokens = kitty::tokenize(source);
    kitty::Program program = kitty::parse(tokens);
    kitty::Interpreter interpreter;
    interpreter.run(program);
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc >= 3 && std::string(argv[1]) == "run") {
        try {
            runFile(argv[2]);
            return 0;
        } catch (const kitty::ParseError& e) {
            std::cerr << "Parse error: " << e.what() << std::endl;
            return 1;
        } catch (const std::exception& e) {
            std::cerr << "Error: " << e.what() << std::endl;
            return 1;
        }
    }
    std::cerr << "Usage: kitty run <filename.kity>" << std::endl;
    return 1;
}
