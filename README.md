# Kyro

A small interpreted programming language, written from scratch in C++17.

## Build

    g++ -std=c++17 -O2 src/*.cpp -o kyro

Windows (MinGW), PowerShell:

    g++ -std=c++17 -O2 -static "-Wl,--stack,16777216" src/main.cpp src/Lexer.cpp src/Parser.cpp src/Value.cpp src/Interpreter.cpp -o kyro

Or with CMake:

    cmake -B build
    cmake --build build
## Project Structure

    kyro-lang/
```text
├── src/
│   ├── main.cpp                        file mode aur REPL
│   ├── Token.h, Lexer.h, Lexer.cpp     code → tokens
│   ├── Ast.h, Parser.h, Parser.cpp     tokens → AST
│   ├── Value.h, Value.cpp              data types
│   ├── Environment.h                   variables aur scope
│   ├── Interpreter.h, Interpreter.cpp  execution
│   └── Error.h                         errors with line/column
├── examples/   fibonacci.ky, features.ky, input.ky
├── tests/      .ky programs, .out files, run_tests.sh
├── CMakeLists.txt
├── .gitignore
└── README.md
```
## Run

    ./kyro examples/fibonacci.ky    # run a file
    ./kyro                          # REPL

## Syntax

    let x = 10;                       // variables
    x = x + 1;
    let s = "hi";  let t = true;  let n = null;
    if (x > 5 and !n) print x; else print "small";
    while (x > 0) x = x - 1;
    for (let i = 0; i < 3; i = i + 1) print i;   // break, continue
    fn add(a, b) { return a + b; }
    let list = [1, 2, 3];  list[0] = 10;
    // line comment   /* block comment */

Operators, lowest to highest precedence: `=`, `or`, `and`, `== !=`,
`< <= > >=`, `+ -`, `* / %`, unary `! -`, call and index.

`+` joins values if either side is a string.

Built-in functions: `input`, `num`, `str`, `len`, `push`, `pop`, `floor`, `clock`.
## Truthiness

Only `false` and `null` are falsey. Everything else is truthy, including `0`,
the empty string `""` and the empty array `[]`.

    if (0) print "yes"; else print "no";    // prints: yes

This differs from C++ and Python, where `0` is false. It is a language design
choice, similar to Lox. The rule is implemented in `isTruthy()` in
`src/Value.cpp`.
## Design

    source -> Lexer -> tokens -> Parser -> AST -> Interpreter + Environment

- Lexer: scans characters and records line and column.
- Parser: recursive descent; one function handles all binary precedence levels.
  `for` is turned into a block containing a loop.
- Interpreter: walks the tree. `break`, `continue` and `return` use C++ exceptions.
- Environment: a map per scope with a pointer to the parent scope.

## Tests

    sh tests/run_tests.sh ./kyro

On Windows, run this in Git Bash with `./kyro.exe`.

## Limitations

- Function calls are limited to a depth of 1000.
- A closure sees variables declared later in its enclosing scope (no resolver pass).
- Closures and self-containing arrays can form `shared_ptr` cycles that are not freed.
- Very deeply nested source code can crash the parser.

## AI usage

TODO: describe honestly, as the problem statement requires.

## Demo video

TODO: add link.
