#include "parser.h"
#include "parser.tab.hh"
#include <stdexcept>

int yylex(yy::parser::semantic_type* value, const std::vector<Token>& tokens, std::size_t& cursor) {
    const Token token = cursor < tokens.size() ? tokens[cursor++] : Token{TokenType::END_OF_FILE, "", 1, 1};
    value->emplace<Token>(token);
    using T = TokenType;
    switch (token.type) {
        case T::QUIZ: return yy::parser::token::QUIZ;
        case T::DESCRIPTION: return yy::parser::token::DESCRIPTION;
        case T::DIFFICULTY: return yy::parser::token::DIFFICULTY;
        case T::SHUFFLE_QUESTIONS: return yy::parser::token::SHUFFLE_QUESTIONS;
        case T::SHUFFLE_OPTIONS: return yy::parser::token::SHUFFLE_OPTIONS;
        case T::IMAGE: return yy::parser::token::IMAGE;
        case T::IMAGE_ALT: return yy::parser::token::IMAGE_ALT;
        case T::ON: return yy::parser::token::ON;
        case T::OFF: return yy::parser::token::OFF;
        case T::EASY: return yy::parser::token::EASY;
        case T::MEDIUM: return yy::parser::token::MEDIUM;
        case T::HARD: return yy::parser::token::HARD;
        case T::QUESTION: return yy::parser::token::QUESTION;
        case T::OPTIONS: return yy::parser::token::OPTIONS;
        case T::ANSWER: return yy::parser::token::ANSWER;
        case T::STRING: return yy::parser::token::STRING;
        case T::NUMBER: return yy::parser::token::NUMBER;
        case T::IDENTIFIER: return yy::parser::token::IDENTIFIER;
        case T::LEFT_BRACE: return yy::parser::token::LBRACE;
        case T::RIGHT_BRACE: return yy::parser::token::RBRACE;
        case T::END_OF_FILE: return 0;
    }
    return 0;
}

Parser::Parser(const std::vector<Token>& input) : tokens(input) {}

Quiz Parser::parse() {
    std::size_t cursor = 0;
    Quiz result;
    std::string error;
    yy::parser generated(tokens, cursor, result, error);
    if (generated.parse() != 0) {
        std::size_t at = cursor ? cursor - 1 : 0;
        if (at >= tokens.size()) at = tokens.empty() ? 0 : tokens.size() - 1;
        Token token = tokens.empty() ? Token{TokenType::END_OF_FILE, "", 1, 1} : tokens[at];
        if (error.empty()) error = "Invalid quiz syntax.";
        if (error.find("at least two options") != std::string::npos || error.find("at least 1") != std::string::npos || error.find("too large") != std::string::npos)
            throw std::runtime_error("Parser Error at line " + std::to_string(token.line) + ", column " + std::to_string(token.column) + ": " + error);
        if (error.find("RBRACE") != std::string::npos)
            error = "Expected '}' to close the OPTIONS block.";
        if ((error.find("END") != std::string::npos || error.find("end of file") != std::string::npos) && token.type != TokenType::END_OF_FILE)
            error = "Unexpected content after the last question.";
        if (token.type == TokenType::END_OF_FILE && error.find("QUESTION") != std::string::npos)
            error = "A quiz must contain at least one QUESTION.";
        if (at > 0 && tokens[at - 1].type == TokenType::ANSWER && token.type != TokenType::NUMBER)
            error = "Expected a numeric answer after ANSWER.";
        if (at > 0 && tokens[at - 1].type == TokenType::DIFFICULTY && token.type == TokenType::IDENTIFIER)
            error = "Invalid difficulty '" + token.lexeme + "'. Expected EASY, MEDIUM, or HARD.";
        throw std::runtime_error("Parser Error at line " + std::to_string(token.line) + ", column " + std::to_string(token.column) + ": " + error);
    }
    return result;
}

void yy::parser::error(const std::string& message) { parseError = message; }
