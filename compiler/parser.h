
#ifndef PARSER_H
#define PARSER_H

#include "token.h"
#include "ast.h"

#include <vector>
#include <string>

class Parser {

private:

    std::vector<Token> tokens;

    size_t current = 0;

    bool isAtEnd();

    Token peek();

    Token previous();

    Token advance();

    bool check(TokenType type);

    Token consume(
        TokenType type,
        const std::string& message
    );

    std::string consumeString(
        const std::string& message
    );

    void parseDifficulty(Quiz& quiz);

    void parseOptions(Question& question);

    Question parseQuestion();

public:

    explicit Parser(const std::vector<Token>& tokens);

    Quiz parse();

};

#endif
