#pragma once
#include <string>

enum class TokenType {
    // punctuation
    LPAREN, RPAREN, LBRACE, RBRACE, LBRACKET, RBRACKET, COMMA, SEMICOLON,
    // operators
    PLUS, MINUS, STAR, SLASH, PERCENT,
    BANG, BANG_EQUAL, ASSIGN, EQUAL_EQUAL,
    LESS, LESS_EQUAL, GREATER, GREATER_EQUAL,
    // literals
    IDENTIFIER, NUMBER, STRING,
    // keywords
    LET, PRINT, IF, ELSE, WHILE, FOR, BREAK, CONTINUE, FN, RETURN,
    TRUE, FALSE, NUL, AND, OR,
    END
};

struct Token {
    TokenType type;
    std::string text;   // for STRING: the value without quotes
    int line;
    int col;
};
