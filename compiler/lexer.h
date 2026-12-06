#ifndef LEXER_H
#define LEXER_H

#include "token.h"
#include <string>
#include <vector>

class Lexer {
public:
    explicit Lexer(const std::string& sourceCode);
    std::vector<Token> scanTokens();
private:
    std::string source;
};

#endif
