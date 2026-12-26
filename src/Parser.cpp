#include "Parser.h"

Token Parser::advance() {
    if (!atEnd()) current++;
    return previous();
}

bool Parser::match(TokenType t) {
    if (!check(t)) return false;
    advance();
    return true;
}

Token Parser::consume(TokenType t, const std::string& message) {
    if (check(t)) return advance();
    throw error(peek(), message);
}

KyroError Parser::error(const Token& t, const std::string& message) const {
    std::string where = t.type == TokenType::END ? " at end" : " near '" + t.text + "'";
    return KyroError("Syntax", message + where, t.line, t.col);
}

// After an error, skip to the next statement so more errors can be reported.
void Parser::synchronize() {
    advance();
    while (!atEnd()) {
        if (previous().type == TokenType::SEMICOLON) return;
        switch (peek().type) {
            case TokenType::LET: case TokenType::PRINT: case TokenType::IF:
            case TokenType::WHILE: case TokenType::FOR: case TokenType::FN:
            case TokenType::RETURN:
                return;
            default:
                advance();
        }
    }
}

std::vector<StmtPtr> Parser::parse() {
    std::vector<StmtPtr> program;
    while (!atEnd()) {
        try {
            program.push_back(declaration());
        } catch (const KyroError& e) {
            messages.push_back(e.what());
            loopDepth = functionDepth = 0;
            synchronize();
        }
    }
    return program;
}

StmtPtr Parser::declaration() {
    if (match(TokenType::LET)) return letStatement();
    if (match(TokenType::FN)) return functionStatement();
    return statement();
}

StmtPtr Parser::letStatement() {
    Token name = consume(TokenType::IDENTIFIER, "expected a variable name");
    auto stmt = std::make_shared<Stmt>(StmtKind::Let, name);
    if (match(TokenType::ASSIGN)) stmt->expr = expression();
    consume(TokenType::SEMICOLON, "expected ';' after declaration");
    return stmt;
}

StmtPtr Parser::functionStatement() {
    Token name = consume(TokenType::IDENTIFIER, "expected a function name");
    auto stmt = std::make_shared<Stmt>(StmtKind::Function, name);
    consume(TokenType::LPAREN, "expected '(' after function name");
    if (!check(TokenType::RPAREN)) {
        do {
            stmt->params.push_back(
                consume(TokenType::IDENTIFIER, "expected a parameter name").text);
        } while (match(TokenType::COMMA));
    }
    consume(TokenType::RPAREN, "expected ')' after parameters");
    consume(TokenType::LBRACE, "expected '{' before function body");

    // A loop outside the function does not allow break inside it.
    int savedLoops = loopDepth;
    loopDepth = 0;
    functionDepth++;
    stmt->body = block();
    functionDepth--;
    loopDepth = savedLoops;
    return stmt;
}

StmtPtr Parser::statement() {
    if (match(TokenType::PRINT)) {
        auto stmt = std::make_shared<Stmt>(StmtKind::Print, previous());
        stmt->expr = expression();
        consume(TokenType::SEMICOLON, "expected ';' after value");
        return stmt;
    }
    if (match(TokenType::LBRACE)) {
        auto stmt = std::make_shared<Stmt>(StmtKind::Block, previous());
        stmt->body = block();
        return stmt;
    }
    if (match(TokenType::IF)) return ifStatement();
    if (match(TokenType::WHILE)) return whileStatement();
    if (match(TokenType::FOR)) return forStatement();
    if (match(TokenType::BREAK) || match(TokenType::CONTINUE)) {
        Token keyword = previous();
        if (loopDepth == 0) throw error(keyword, "only allowed inside a loop");
        consume(TokenType::SEMICOLON, "expected ';'");
        return std::make_shared<Stmt>(
            keyword.type == TokenType::BREAK ? StmtKind::Break : StmtKind::Continue,
            keyword);
    }
    if (match(TokenType::RETURN)) {
        Token keyword = previous();
        if (functionDepth == 0) throw error(keyword, "only allowed inside a function");
        auto stmt = std::make_shared<Stmt>(StmtKind::Return, keyword);
        if (!check(TokenType::SEMICOLON)) stmt->expr = expression();
        consume(TokenType::SEMICOLON, "expected ';' after return");
        return stmt;
    }
    return expressionStatement();
}

std::vector<StmtPtr> Parser::block() {
    std::vector<StmtPtr> statements;
    while (!check(TokenType::RBRACE) && !atEnd()) statements.push_back(declaration());
    consume(TokenType::RBRACE, "expected '}' after block");
    return statements;
}

StmtPtr Parser::ifStatement() {
    auto stmt = std::make_shared<Stmt>(StmtKind::If, previous());
    consume(TokenType::LPAREN, "expected '(' after if");
    stmt->expr = expression();
    consume(TokenType::RPAREN, "expected ')' after condition");
    stmt->thenBranch = statement();
    if (match(TokenType::ELSE)) stmt->elseBranch = statement();
    return stmt;
}

StmtPtr Parser::loopBody() {
    loopDepth++;
    StmtPtr body = statement();
    loopDepth--;
    return body;
}

StmtPtr Parser::whileStatement() {
    auto stmt = std::make_shared<Stmt>(StmtKind::Loop, previous());
    consume(TokenType::LPAREN, "expected '(' after while");
    stmt->expr = expression();
    consume(TokenType::RPAREN, "expected ')' after condition");
    stmt->thenBranch = loopBody();
    return stmt;
}

// for (init; condition; step) body  ->  { init; loop }
StmtPtr Parser::forStatement() {
    Token keyword = previous();
    consume(TokenType::LPAREN, "expected '(' after for");

    StmtPtr init;
    if (match(TokenType::LET)) init = letStatement();
    else if (!match(TokenType::SEMICOLON)) init = expressionStatement();

    auto loop = std::make_shared<Stmt>(StmtKind::Loop, keyword);
    if (!check(TokenType::SEMICOLON)) loop->expr = expression();
    consume(TokenType::SEMICOLON, "expected ';' after loop condition");
    if (!check(TokenType::RPAREN)) loop->step = expression();
    consume(TokenType::RPAREN, "expected ')' after for clauses");
    loop->thenBranch = loopBody();

    auto outer = std::make_shared<Stmt>(StmtKind::Block, keyword);
    if (init) outer->body.push_back(init);
    outer->body.push_back(loop);
    return outer;
}

StmtPtr Parser::expressionStatement() {
    Token start = peek();
    ExprPtr value = expression();
    // In the REPL, an expression without ';' is printed.
    StmtKind kind = StmtKind::Expression;
    if (repl && atEnd()) kind = StmtKind::Print;
    else consume(TokenType::SEMICOLON, "expected ';' after expression");
    auto stmt = std::make_shared<Stmt>(kind, start);
    stmt->expr = value;
    return stmt;
}

ExprPtr Parser::assignment() {
    ExprPtr left = binary(0);
    if (!match(TokenType::ASSIGN)) return left;

    Token equals = previous();
    ExprPtr value = assignment();  // right associative
    if (left->kind == ExprKind::Variable) {
        auto e = std::make_shared<Expr>(ExprKind::Assign, left->token);
        e->a = value;
        return e;
    }
    if (left->kind == ExprKind::Index) {
        auto e = std::make_shared<Expr>(ExprKind::IndexAssign, left->token);
        e->a = left->a;
        e->b = left->b;
        e->c = value;
        return e;
    }
    throw error(equals, "invalid assignment target");
}

// One function handles all binary operators. Lowest precedence comes first.
ExprPtr Parser::binary(int level) {
    static const std::vector<std::vector<TokenType>> levels = {
        {TokenType::OR},
        {TokenType::AND},
        {TokenType::EQUAL_EQUAL, TokenType::BANG_EQUAL},
        {TokenType::LESS, TokenType::LESS_EQUAL, TokenType::GREATER, TokenType::GREATER_EQUAL},
        {TokenType::PLUS, TokenType::MINUS},
        {TokenType::STAR, TokenType::SLASH, TokenType::PERCENT}};

    if (level == static_cast<int>(levels.size())) return unary();

    ExprPtr left = binary(level + 1);
    while (true) {
        bool found = false;
        for (TokenType t : levels[level]) {
            if (match(t)) { found = true; break; }
        }
        if (!found) return left;

        Token op = previous();
        ExprKind kind = level < 2 ? ExprKind::Logical : ExprKind::Binary;
        auto e = std::make_shared<Expr>(kind, op);
        e->a = left;
        e->b = binary(level + 1);
        left = e;
    }
}

ExprPtr Parser::unary() {
    if (match(TokenType::BANG) || match(TokenType::MINUS)) {
        auto e = std::make_shared<Expr>(ExprKind::Unary, previous());
        e->a = unary();
        return e;
    }
    return postfix();
}

// Function calls and array indexing: f(1)(2), a[0][1]
ExprPtr Parser::postfix() {
    ExprPtr expr = primary();
    while (true) {
        if (match(TokenType::LPAREN)) {
            auto call = std::make_shared<Expr>(ExprKind::Call, previous());
            call->a = expr;
            call->list = expressionList(TokenType::RPAREN);
            expr = call;
        } else if (match(TokenType::LBRACKET)) {
            auto index = std::make_shared<Expr>(ExprKind::Index, previous());
            index->a = expr;
            index->b = expression();
            consume(TokenType::RBRACKET, "expected ']' after index");
            expr = index;
        } else {
            return expr;
        }
    }
}

std::vector<ExprPtr> Parser::expressionList(TokenType closing) {
    std::vector<ExprPtr> items;
    if (!check(closing)) {
        do {
            items.push_back(expression());
        } while (match(TokenType::COMMA));
    }
    consume(closing, closing == TokenType::RPAREN ? "expected ')'" : "expected ']'");
    return items;
}

ExprPtr Parser::primary() {
    Token t = peek();
    auto literal = [&](Value v) {
        advance();
        auto e = std::make_shared<Expr>(ExprKind::Literal, t);
        e->literal = std::move(v);
        return e;
    };

    switch (t.type) {
        case TokenType::NUMBER:
            try {
                return literal(std::stod(t.text));
            } catch (const std::out_of_range&) {
                throw error(t, "number is too large");
            }
        case TokenType::STRING: return literal(t.text);
        case TokenType::TRUE: return literal(true);
        case TokenType::FALSE: return literal(false);
        case TokenType::NUL: return literal(std::monostate{});
        case TokenType::IDENTIFIER:
            advance();
            return std::make_shared<Expr>(ExprKind::Variable, t);
        case TokenType::LPAREN: {
            advance();
            ExprPtr inner = expression();
            consume(TokenType::RPAREN, "expected ')' after expression");
            return inner;
        }
        case TokenType::LBRACKET: {
            advance();
            auto e = std::make_shared<Expr>(ExprKind::Array, t);
            e->list = expressionList(TokenType::RBRACKET);
            return e;
        }
        default:
            throw error(t, "expected an expression");
    }
}
