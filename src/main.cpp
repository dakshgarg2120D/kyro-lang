#include <fstream>
#include <iostream>
#include <sstream>
#include "Interpreter.h"
#include "Lexer.h"
#include "Parser.h"

// Returns 0 on success, 65 for syntax errors, 70 for runtime errors.
static int run(Interpreter& interpreter, const std::string& source, bool repl) {
    std::vector<StmtPtr> program;
    try {
        Parser parser(Lexer(source).scan(), repl);
        program = parser.parse();
        for (const std::string& message : parser.errors()) std::cerr << message << "\n";
        if (!parser.errors().empty()) return 65;
    } catch (const KyroError& e) {  // lexer errors
        std::cerr << e.what() << "\n";
        return 65;
    }

    try {
        interpreter.run(program);
    } catch (const KyroError& e) {
        std::cerr << e.what() << "\n";
        return 70;
    }
    return 0;
}

// True while a { ( or [ is still open, so the REPL reads another line.
static bool isIncomplete(const std::string& source) {
    try {
        int open = 0;
        for (const Token& t : Lexer(source).scan()) {
            if (t.type == TokenType::LBRACE || t.type == TokenType::LPAREN ||
                t.type == TokenType::LBRACKET) open++;
            if (t.type == TokenType::RBRACE || t.type == TokenType::RPAREN ||
                t.type == TokenType::RBRACKET) open--;
        }
        return open > 0;
    } catch (const KyroError&) {
        return false;
    }
}

static void repl() {
    Interpreter interpreter;
    std::string buffer, line;
    std::cout << "Kyro REPL. Type 'exit' to quit.\n";
    while (true) {
        std::cout << (buffer.empty() ? "kyro> " : "....> ") << std::flush;
        if (!std::getline(std::cin, line)) break;
        if (buffer.empty() && line == "exit") break;
        buffer += line + "\n";
        if (isIncomplete(buffer)) continue;
        run(interpreter, buffer, true);
        buffer.clear();
    }
}

int main(int argc, char* argv[]) {
    if (argc == 1) {
        repl();
        return 0;
    }
    if (argc != 2) {
        std::cerr << "Usage: kyro [file.ky]\n";
        return 64;
    }
    std::ifstream file(argv[1]);
    if (!file) {
        std::cerr << "Cannot open file: " << argv[1] << "\n";
        return 66;
    }
    std::stringstream source;
    source << file.rdbuf();
    Interpreter interpreter;
    return run(interpreter, source.str(), false);
}
