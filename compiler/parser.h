#ifndef PARSER_H
#define PARSER_H
#include "token.h"
#include "ast.h"
#include <string>
#include <vector>
class Parser {
    std::vector<Token> tokens;
public:
    explicit Parser(const std::vector<Token>& inputTokens);
    Quiz parse();
};
#endif
