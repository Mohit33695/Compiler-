#include "parser.h"

#include <climits>
#include <stdexcept>
#include <string>

using namespace std;

namespace {

string locationOf(const Token& token) {
    return "line " + to_string(token.line) +
           ", column " + to_string(token.column);
}

string describeToken(const Token& token) {

    switch (token.type) {

        case TokenType::END_OF_FILE:
            return "end of file";

        case TokenType::STRING: {
            string text = token.lexeme;
            if (text.size() > 42) {
                text = text.substr(0, 39) + "...\"";
            }
            return "string " + text;
        }

        case TokenType::NUMBER:
            return "number " + token.lexeme;

        case TokenType::IDENTIFIER:
            return "identifier '" + token.lexeme + "'";

        case TokenType::LEFT_BRACE:
            return "'{'";

        case TokenType::RIGHT_BRACE:
            return "'}'";

        default:
            return "'" + token.lexeme + "'";
    }
}

[[noreturn]] void fail(const Token& token, const string& message) {
    throw runtime_error(
        "Parser Error at " + locationOf(token) + ": " + message
    );
}

string unescapeString(const string& raw) {

    string result;
    result.reserve(raw.size());

    for (size_t i = 0; i < raw.size(); i++) {

        char c = raw[i];

        if (c != '\\' || i + 1 >= raw.size()) {
            result += c;
            continue;
        }

        char escaped = raw[++i];

        switch (escaped) {
            case 'n': result += '\n'; break;
            case 't': result += '\t'; break;
            case 'r': result += '\r'; break;
            case '"': result += '"'; break;
            case '\\': result += '\\'; break;
            default:
                // The lexer validates escape sequences, so this path is
                // only a safety net.
                result += escaped;
                break;
        }
    }

    return result;
}

int parseAnswerNumber(const Token& token) {

    long long value = 0;

    for (char c : token.lexeme) {

        if (c < '0' || c > '9') {
            fail(token, "ANSWER must be a positive whole number.");
        }

        value = value * 10 + (c - '0');

        if (value > INT_MAX) {
            fail(token, "Answer number is too large.");
        }
    }

    if (value < 1) {
        fail(
            token,
            "ANSWER must be at least 1 because options are numbered starting at 1."
        );
    }

    return static_cast<int>(value);
}

} // namespace

// Constructor
Parser::Parser(const vector<Token>& inputTokens) {
    tokens = inputTokens;

    if (tokens.empty()) {
        tokens.push_back({
            TokenType::END_OF_FILE,
            "",
            1,
            1
        });
    }
}

// Check whether all tokens are consumed
bool Parser::isAtEnd() {
    return peek().type == TokenType::END_OF_FILE;
}

// Get current token
Token Parser::peek() {
    return tokens[current];
}

// Get previous token
Token Parser::previous() {
    return tokens[current - 1];
}

// Move to next token
Token Parser::advance() {

    Token token = peek();

    if (!isAtEnd()) {
        current++;
    }

    return token;
}

// Check token type
bool Parser::check(TokenType type) {

    if (isAtEnd()) {
        return type == TokenType::END_OF_FILE;
    }

    return peek().type == type;
}

// Consume expected token
Token Parser::consume(
    TokenType type,
    const string& message
) {

    if (check(type)) {
        return advance();
    }

    fail(
        peek(),
        message + " Found " + describeToken(peek()) + "."
    );
}

// Extract string without quotation marks
string Parser::consumeString(const string& message) {

    Token token = consume(
        TokenType::STRING,
        message
    );

    return unescapeString(
        token.lexeme.substr(1, token.lexeme.length() - 2)
    );
}

// Parse difficulty
void Parser::parseDifficulty(Quiz& quiz) {

    consume(
        TokenType::DIFFICULTY,
        "Expected the DIFFICULTY keyword."
    );

    if (check(TokenType::EASY) ||
        check(TokenType::MEDIUM) ||
        check(TokenType::HARD)) {

        quiz.difficulty = advance().lexeme;
        return;
    }

    Token token = peek();

    fail(
        token,
        "Invalid difficulty " +
        (token.lexeme.empty()
            ? string("value")
            : "'" + token.lexeme + "'") +
        ". Expected EASY, MEDIUM, or HARD, but found " +
        describeToken(token) + "."
    );
}

// Parse options
void Parser::parseOptions(Question& question) {

    consume(
        TokenType::OPTIONS,
        "Expected the OPTIONS keyword after the question text."
    );

    consume(
        TokenType::LEFT_BRACE,
        "Expected '{' to open the OPTIONS block."
    );

    while (check(TokenType::STRING)) {

        question.options.push_back(
            consumeString("Expected option text as a quoted string.")
        );
    }

    if (question.options.size() < 2) {

        fail(
            peek(),
            "A question must have at least two options; found " +
            to_string(question.options.size()) + "."
        );
    }

    if (!check(TokenType::RIGHT_BRACE)) {
        fail(
            peek(),
            "Expected '}' to close the OPTIONS block. Found " +
            describeToken(peek()) + "."
        );
    }

    advance();
}

// Parse one question
Question Parser::parseQuestion() {

    Token questionToken = consume(
        TokenType::QUESTION,
        "Expected the QUESTION keyword."
    );

    Question question;

    question.line = questionToken.line;
    question.column = questionToken.column;

    question.prompt = consumeString(
        "Expected question text as a quoted string after QUESTION. "
    );

    if (check(TokenType::IMAGE)) {
        advance();
        question.imageData = consumeString("Expected a quoted embedded image after IMAGE.");
        if (check(TokenType::IMAGE_ALT)) {
            advance();
            question.imageAlt = consumeString("Expected quoted alternative text after IMAGE_ALT.");
        }
    }

    parseOptions(question);

    consume(
        TokenType::ANSWER,
        "Expected ANSWER after the OPTIONS block."
    );

    Token answerToken = consume(
        TokenType::NUMBER,
        "Expected a numeric answer after ANSWER."
    );

    question.answerIndex = parseAnswerNumber(answerToken) - 1;

    return question;
}

// Parse complete quiz
Quiz Parser::parse() {

    Quiz quiz;

    consume(
        TokenType::QUIZ,
        "Expected the QUIZ keyword at the beginning of the file."
    );

    quiz.title = consumeString(
        "Expected the quiz title as a quoted string after QUIZ. "
    );
    quiz.titleLine = previous().line;
    quiz.titleColumn = previous().column;

    consume(
        TokenType::DESCRIPTION,
        "Expected the DESCRIPTION keyword after the quiz title."
    );

    quiz.description = consumeString(
        "Expected the quiz description as a quoted string after DESCRIPTION. "
    );
    quiz.descriptionLine = previous().line;
    quiz.descriptionColumn = previous().column;

    while (check(TokenType::DIFFICULTY) ||
           check(TokenType::SHUFFLE_QUESTIONS) ||
           check(TokenType::SHUFFLE_OPTIONS)) {
        if (check(TokenType::DIFFICULTY)) {
            parseDifficulty(quiz);
        } else {
            const bool questions = check(TokenType::SHUFFLE_QUESTIONS);
            advance();
            if (!check(TokenType::ON) && !check(TokenType::OFF)) {
                fail(peek(), "Expected ON or OFF after shuffle setting.");
            }
            const bool enabled = advance().type == TokenType::ON;
            if (questions) quiz.shuffleQuestions = enabled;
            else quiz.shuffleOptions = enabled;
        }
    }

    if (!check(TokenType::QUESTION)) {
        fail(
            peek(),
            "A quiz must contain at least one QUESTION. Found " +
            describeToken(peek()) + "."
        );
    }

    while (check(TokenType::QUESTION)) {
        quiz.questions.push_back(parseQuestion());
    }

    if (!check(TokenType::END_OF_FILE)) {
        fail(
            peek(),
            "Unexpected content after the last question: found " +
            describeToken(peek()) + "."
        );
    }

    return quiz;
}
