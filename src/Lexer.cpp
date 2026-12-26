#include "Lexer.h"
#include <cctype>
#include <unordered_map>
#include "Error.h"

static bool isDigit(char c) { return std::isdigit(static_cast<unsigned char>(c)); }
static bool isAlpha(char c) {
    return std::isalpha(static_cast<unsigned char>(c)) || c == '_';
}

char Lexer::advance() {
    char c = src[pos++];
    if (c == '\n') { line++; col = 1; }
    else col++;
    return c;
}

bool Lexer::match(char expected) {
    if (atEnd() || peek() != expected) return false;
    advance();
    return true;
}

// Skips spaces, newlines and both kinds of comments.
void Lexer::skipIgnored() {
    while (!atEnd()) {
        char c = peek();
        if (std::isspace(static_cast<unsigned char>(c))) {
            advance();
        } else if (c == '/' && peek(1) == '/') {
            while (!atEnd() && peek() != '\n') advance();
        } else if (c == '/' && peek(1) == '*') {
            int startLine = line, startCol = col;
            advance(); advance();
            while (!atEnd() && !(peek() == '*' && peek(1) == '/')) advance();
            if (atEnd()) throw KyroError("Syntax", "unterminated comment", startLine, startCol);
            advance(); advance();
        } else {
            return;
        }
    }
}

Token Lexer::nextToken() {
    static const std::unordered_map<std::string, TokenType> keywords = {
        {"let", TokenType::LET},     {"print", TokenType::PRINT},
        {"if", TokenType::IF},       {"else", TokenType::ELSE},
        {"while", TokenType::WHILE}, {"for", TokenType::FOR},
        {"break", TokenType::BREAK}, {"continue", TokenType::CONTINUE},
        {"fn", TokenType::FN},       {"return", TokenType::RETURN},
        {"true", TokenType::TRUE},   {"false", TokenType::FALSE},
        {"null", TokenType::NUL},    {"and", TokenType::AND},
        {"or", TokenType::OR}};

    int startLine = line, startCol = col;
    size_t start = pos;
    auto make = [&](TokenType t) {
        return Token{t, src.substr(start, pos - start), startLine, startCol};
    };

    char c = advance();
    switch (c) {
        case '(': return make(TokenType::LPAREN);
        case ')': return make(TokenType::RPAREN);
        case '{': return make(TokenType::LBRACE);
        case '}': return make(TokenType::RBRACE);
        case '[': return make(TokenType::LBRACKET);
        case ']': return make(TokenType::RBRACKET);
        case ',': return make(TokenType::COMMA);
        case ';': return make(TokenType::SEMICOLON);
        case '+': return make(TokenType::PLUS);
        case '-': return make(TokenType::MINUS);
        case '*': return make(TokenType::STAR);
        case '/': return make(TokenType::SLASH);
        case '%': return make(TokenType::PERCENT);
        case '!': return make(match('=') ? TokenType::BANG_EQUAL : TokenType::BANG);
        case '=': return make(match('=') ? TokenType::EQUAL_EQUAL : TokenType::ASSIGN);
        case '<': return make(match('=') ? TokenType::LESS_EQUAL : TokenType::LESS);
        case '>': return make(match('=') ? TokenType::GREATER_EQUAL : TokenType::GREATER);
        default: break;
    }

    if (c == '"') {
        std::string value;
        while (!atEnd() && peek() != '"') {
            char ch = advance();
            if (ch == '\\' && !atEnd()) {
                char e = advance();
                if (e == 'n') ch = '\n';
                else if (e == 't') ch = '\t';
                else if (e == '"' || e == '\\') ch = e;
                else throw KyroError("Syntax", "unknown escape in string", line, col);
            }
            value += ch;
        }
        if (atEnd()) throw KyroError("Syntax", "unterminated string", startLine, startCol);
        advance();  // closing quote
        return Token{TokenType::STRING, value, startLine, startCol};
    }

    if (isDigit(c)) {
        while (isDigit(peek())) advance();
        if (peek() == '.' && isDigit(peek(1))) {
            advance();
            while (isDigit(peek())) advance();
        }
        return make(TokenType::NUMBER);
    }

    if (isAlpha(c)) {
        while (isAlpha(peek()) || isDigit(peek())) advance();
        Token token = make(TokenType::IDENTIFIER);
        auto it = keywords.find(token.text);
        if (it != keywords.end()) token.type = it->second;
        return token;
    }

    throw KyroError("Syntax", std::string("unexpected character '") + c + "'",
                    startLine, startCol);
}

std::vector<Token> Lexer::scan() {
    std::vector<Token> tokens;
    skipIgnored();
    while (!atEnd()) {
        tokens.push_back(nextToken());
        skipIgnored();
    }
    tokens.push_back({TokenType::END, "", line, col});
    return tokens;
}
