#ifndef LEXER_H
#define LEXER_H

#include "token.h"
#include <string>
#include <vector>

class Lexer {
private:
    std::string source;

    std::vector<Token> tokens;

    size_t start = 0;
    size_t current = 0;

    int line = 1;
    int column = 1;

    int startLine = 1;
    int startColumn = 1;

    bool isAtEnd();

    char advance();
    char peek();

    void skipWhitespace();
    void skipLineComment();
    void skipBlockComment();

    void scanToken();

    void scanString();
    void scanNumber();
    void scanIdentifier();

    void addToken(TokenType type);

public:
    explicit Lexer(const std::string& sourceCode);

    std::vector<Token> scanTokens();
};

#endif
