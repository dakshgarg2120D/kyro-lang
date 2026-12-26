#pragma once
#include <string>
#include <vector>
#include "Token.h"

// Turns source code into a list of tokens.
class Lexer {
public:
    explicit Lexer(const std::string& source) : src(source) {}
    std::vector<Token> scan();

private:
    std::string src;
    size_t pos = 0;
    int line = 1;
    int col = 1;

    bool atEnd() const { return pos >= src.size(); }
    char peek(size_t ahead = 0) const {
        return pos + ahead < src.size() ? src[pos + ahead] : '\0';
    }
    char advance();
    bool match(char expected);
    void skipIgnored();
    Token nextToken();
};
