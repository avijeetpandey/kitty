# 🐱 Kitty

**Kitty** is a simple, interpreted programming language designed for children. It uses emojis for keywords and runs from `.kity` source files.

- **Standard:** C++20  
- **Build:** CMake  
- **Parser:** Hand-written recursive descent (no Bison/Yacc)  
- **Lexer:** UTF-8–aware tokenizer for emoji keywords  

---

## Requirements

- **C++20** compiler (GCC 10+, Clang 10+, MSVC 2019+)
- **CMake** 3.16 or newer

On macOS with Xcode Command Line Tools:

```bash
xcode-select --install   # if needed
```

---

## Build

### 1. Configure

From the project root:

```bash
cd /path/to/kitty
cmake -B build -S .
```

- `-B build`: use the `build` directory for generated files.  
- `-S .`: use current directory as source tree.

To use a different generator (e.g. Ninja):

```bash
cmake -B build -G Ninja -S .
```

### 2. Compile

```bash
cmake --build build
```

The executable is produced at:

- **Unix/macOS:** `build/kitty`
- **Windows:** `build/Debug/kitty.exe` or `build/Release/kitty.exe` (depending on config)

### 3. One-shot build (configure + compile)

```bash
cmake -B build -S . && cmake --build build
```

---

## Run

### Run a Kitty program

```bash
./build/kitty run <file.kity>
```

Examples:

```bash
./build/kitty run examples/hello.kity
./build/kitty run examples/guess.kity
```

### CLI usage

- **Run a file:** `kitty run <filename.kity>`
- **No arguments / wrong args:** prints usage and exits with non-zero status:

  ```
  Usage: kitty run <filename.kity>
  ```

---

## Language reference

- **File extension:** `.kity`
- **Encoding:** UTF-8
- **Comments:** from 🧶 to end of line (ignored by the lexer).

### Variables

- **Declare/assign:** `📦 name 👈 value`
- Names are identifiers (letters, digits, `_`; can include Unicode).

Example:

```
📦 score 👈 10
📦 name 👈 "Kitty"
```

### Printing

- **Print:** `😺 expression`
- Prints the value of the expression (number or string) followed by a newline.

Example:

```
😺 "Hello World"
😺 score
😺 3 ➕ 5
```

### Math

- **Operators:** ➕ or `+`, ➖ or `-`, ✖️ or `*`, ➗ or `/`
- **Grouping:** `(` and `)`

Example:

```
😺 (10 + 2) * 3
```

### Comparisons (conditions)

- **Operators:** `==` `!=` `<` `>` `<=` `>=`
- Result is 1 (true) or 0 (false).

Example:

```
📦 x 👈 5
❓ x == 5 { 😺 "x is 5" }
❓ x != 0 { 😺 "x is not zero" }
```

### Logic

- **If:** `❓ condition { ... }`
- **Else:** `🙀 { ... }` (optional, after the if block)
- Condition: any expression; **0** is false, **non-zero** is true (e.g. comparison results).

Example:

```
❓ 1 {
    😺 "true branch"
}
🙀 {
    😺 "false branch"
}
```

### Loops

- **Repeat:** `🔄 count { ... }`
- Runs the block `count` times (count must be a non-negative number).

Example:

```
🔄 3 {
    😺 "Meow!"
}
```

### Input

- **Read number:** `🎤`
- Used as an expression; reads one number from stdin.

Example:

```
📦 n 👈 🎤
😺 n ➕ 1
```

---

## Keyword / symbol cheat sheet

| Emoji / symbol | Meaning        |
|----------------|----------------|
| 📦             | variable       |
| 👈             | assign         |
| 😺             | print          |
| ➕ ➖ ✖️ ➗ or `+` `-` `*` `/` | add, sub, mul, div |
| ❓             | if             |
| 🙀             | else           |
| 🔄             | repeat         |
| 🧶             | comment        |
| 🎤             | input (read number) |
| `==` `!=` `<` `>` `<=` `>=` | comparisons |

---

## Time Travel Debugger & Web Playground

- **Source mapping:** Every AST statement has a `SourceLocation` (line, column). The lexer tracks line and column; the interpreter reports the current line to a debug callback.
- **Debug callback:** Before each statement the interpreter can call `DebugCallback(line_number, environment)`. Use `Interpreter::setDebugCallback()` and `setStepDelayMs()` for Slow Mode.
- **WebAssembly build:** Build with Emscripten to get `kitty.js` and `kitty.wasm` for the browser:
  ```bash
  emcmake cmake -B build_wasm -S .
  emmake cmake --build build_wasm
  cp build_wasm/kitty.js build_wasm/kitty.wasm web/
  ```
  Then serve the `web/` directory (e.g. `npx serve web`) and open the playground. Use **Run** and **Debug / Slow Mode**; output and variables appear in the right pane.
- **Tests:** `./build/debugger_tests` runs the debugger unit tests (GTest).

## Project layout

```
kitty/
├── CMakeLists.txt
├── README.md
├── include/
│   ├── TokenType.h
│   ├── SourceLocation.h
│   ├── Lexer.h
│   ├── Parser.h
│   └── Interpreter.h
├── src/
│   ├── main.cpp
│   ├── Lexer.cpp
│   ├── Parser.cpp
│   ├── Interpreter.cpp
│   ├── bindings.cpp   # Emscripten (WASM)
│   └── AST.h
├── web/
│   ├── index.html
│   ├── style.css
│   └── app.js
├── examples/
│   ├── hello.kity
│   ├── guess.kity
│   └── ...
├── tests/
│   ├── test_kitty.cpp
│   └── DebuggerTests.cpp
└── build/                # created by cmake -B build
    └── kitty
```

---

## Tests

Build and run the test suite:

```bash
cmake -B build -S . -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build
```

Or run the test executable directly:

```bash
./build/kitty_tests
```

---

## Error handling

- **Parse errors:** e.g. `Expected 😺 at line 3` — fix the syntax and run again.
- **Runtime errors:** e.g. `Variable 'x' is not defined`, `Division by zero` — fix the program logic.
- **File errors:** e.g. `Could not open file: foo.kity` — check path and file name.

All errors are printed to stderr; the process exits with a non-zero status.

---

## License

This project is provided as-is for educational use.
