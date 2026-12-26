#pragma once
#include <string>
#include <vector>
#include "Ast.h"
#include "Error.h"

// Recursive descent parser: tokens -> AST.
class Parser {
public:
    Parser(std::vector<Token> toks, bool replMode)
        : tokens(std::move(toks)), repl(replMode) {}

    std::vector<StmtPtr> parse();
    const std::vector<std::string>& errors() const { return messages; }

private:
    std::vector<Token> tokens;
    std::vector<std::string> messages;
    size_t current = 0;
    bool repl;
    int loopDepth = 0;
    int functionDepth = 0;

    const Token& peek() const { return tokens[current]; }
    const Token& previous() const { return tokens[current - 1]; }
    bool atEnd() const { return peek().type == TokenType::END; }
    bool check(TokenType t) const { return peek().type == t; }
    Token advance();
    bool match(TokenType t);
    Token consume(TokenType t, const std::string& message);
    KyroError error(const Token& t, const std::string& message) const;
    void synchronize();

    StmtPtr declaration();
    StmtPtr letStatement();
    StmtPtr functionStatement();
    StmtPtr statement();
    StmtPtr ifStatement();
    StmtPtr whileStatement();
    StmtPtr forStatement();
    StmtPtr loopBody();
    StmtPtr expressionStatement();
    std::vector<StmtPtr> block();

    ExprPtr expression() { return assignment(); }
    ExprPtr assignment();
    ExprPtr binary(int level);
    ExprPtr unary();
    ExprPtr postfix();
    ExprPtr primary();
    std::vector<ExprPtr> expressionList(TokenType closing);
};
