#include "lexer.h"
#include <string>

std::vector<Token> runFlexLexer(const std::string& source);

Lexer::Lexer(const std::string& sourceCode) : source(sourceCode) {
    if (source.size() >= 3 && static_cast<unsigned char>(source[0]) == 0xEF &&
        static_cast<unsigned char>(source[1]) == 0xBB && static_cast<unsigned char>(source[2]) == 0xBF)
        source.erase(0, 3);
}

std::vector<Token> Lexer::scanTokens() { return runFlexLexer(source); }

std::string tokenTypeToString(TokenType type) {
    switch (type) {
        case TokenType::QUIZ: return "KEYWORD_QUIZ";
        case TokenType::DESCRIPTION: return "KEYWORD_DESCRIPTION";
        case TokenType::DIFFICULTY: return "KEYWORD_DIFFICULTY";
        case TokenType::SHUFFLE_QUESTIONS: return "KEYWORD_SHUFFLE_QUESTIONS";
        case TokenType::SHUFFLE_OPTIONS: return "KEYWORD_SHUFFLE_OPTIONS";
        case TokenType::IMAGE: return "KEYWORD_IMAGE";
        case TokenType::IMAGE_ALT: return "KEYWORD_IMAGE_ALT";
        case TokenType::ON: return "KEYWORD_ON";
        case TokenType::OFF: return "KEYWORD_OFF";
        case TokenType::EASY: return "KEYWORD_EASY";
        case TokenType::MEDIUM: return "KEYWORD_MEDIUM";
        case TokenType::HARD: return "KEYWORD_HARD";
        case TokenType::QUESTION: return "KEYWORD_QUESTION";
        case TokenType::OPTIONS: return "KEYWORD_OPTIONS";
        case TokenType::ANSWER: return "KEYWORD_ANSWER";
        case TokenType::STRING: return "STRING";
        case TokenType::NUMBER: return "NUMBER";
        case TokenType::IDENTIFIER: return "IDENTIFIER";
        case TokenType::LEFT_BRACE: return "LEFT_BRACE";
        case TokenType::RIGHT_BRACE: return "RIGHT_BRACE";
        case TokenType::END_OF_FILE: return "EOF";
    }
    return "UNKNOWN";
}
