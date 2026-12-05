
#ifndef TOKEN_H
#define TOKEN_H

#include <string>

enum class TokenType {
    QUIZ,
    DESCRIPTION,
    DIFFICULTY,
    SHUFFLE_QUESTIONS,
    SHUFFLE_OPTIONS,
    IMAGE,
    IMAGE_ALT,
    ON,
    OFF,

    EASY,
    MEDIUM,
    HARD,

    QUESTION,
    OPTIONS,
    ANSWER,

    STRING,
    NUMBER,
    IDENTIFIER,

    LEFT_BRACE,
    RIGHT_BRACE,

    END_OF_FILE
};

struct Token {
    TokenType type;
    std::string lexeme;
    int line;
    int column;
};

std::string tokenTypeToString(TokenType type);

#endif
