#include "lexer.h"

#include <cctype>
#include <stdexcept>
#include <string>
#include <unordered_map>

using namespace std;

namespace {

bool isIdentifierStart(unsigned char c) {
    return isalpha(c) != 0 || c == '_';
}

bool isIdentifierPart(unsigned char c) {
    return isalnum(c) != 0 || c == '_';
}

string describeCharacter(unsigned char c) {
    if (isprint(c) != 0) {
        return "'" + string(1, static_cast<char>(c)) + "'";
    }

    static const char* hex = "0123456789ABCDEF";

    string description = "'\\x";
    description += hex[(c >> 4) & 0x0F];
    description += hex[c & 0x0F];
    description += "'";

    return description;
}

} // namespace

// Convert token type into readable text
string tokenTypeToString(TokenType type) {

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

// Constructor
Lexer::Lexer(const string& sourceCode) {
    source = sourceCode;

    // Ignore a UTF-8 byte order mark, which is common in files
    // created by Windows text editors.
    if (source.size() >= 3 &&
        static_cast<unsigned char>(source[0]) == 0xEF &&
        static_cast<unsigned char>(source[1]) == 0xBB &&
        static_cast<unsigned char>(source[2]) == 0xBF) {
        source.erase(0, 3);
    }
}

// Check whether the source has ended
bool Lexer::isAtEnd() {
    return current >= source.length();
}

// Read the current character
char Lexer::advance() {

    char c = source[current++];

    if (c == '\n') {
        line++;
        column = 1;
    } else {
        column++;
    }

    return c;
}

// Look at the current character without consuming it
char Lexer::peek() {

    if (isAtEnd()) {
        return '\0';
    }

    return source[current];
}

// Add a token
void Lexer::addToken(TokenType type) {

    string text = source.substr(start, current - start);

    tokens.push_back({
        type,
        text,
        startLine,
        startColumn
    });
}

// Skip spaces, tabs and newlines
void Lexer::skipWhitespace() {

    while (!isAtEnd()) {

        char c = peek();

        if (c == ' ' || c == '\r' || c == '\t' ||
            c == '\v' || c == '\f' || c == '\n') {
            advance();
        }
        else {
            break;
        }
    }
}

void Lexer::skipLineComment() {

    while (!isAtEnd() && peek() != '\n') {
        advance();
    }
}

void Lexer::skipBlockComment() {

    const int commentLine = startLine;
    const int commentColumn = startColumn;

    // The opening "/*" has already been consumed.
    while (!isAtEnd()) {

        if (peek() == '*' && current + 1 < source.length() &&
            source[current + 1] == '/') {
            advance(); // '*'
            advance(); // '/'
            return;
        }

        advance();
    }

    throw runtime_error(
        "Lexer Error at line " + to_string(commentLine) +
        ", column " + to_string(commentColumn) +
        ": Unterminated block comment."
    );
}

// Read a string
void Lexer::scanString() {

    while (!isAtEnd() && peek() != '"') {

        char c = peek();

        if (c == '\n' || c == '\r') {
            throw runtime_error(
                "Lexer Error at line " + to_string(startLine) +
                ", column " + to_string(startColumn) +
                ": Unterminated string literal. Strings cannot span multiple lines."
            );
        }

        if (c == '\\') {

            const int escapeLine = line;
            const int escapeColumn = column;

            advance(); // consume the backslash

            if (isAtEnd()) {
                break;
            }

            char escaped = peek();

            if (escaped == '\n' || escaped == '\r') {
                throw runtime_error(
                    "Lexer Error at line " + to_string(startLine) +
                    ", column " + to_string(startColumn) +
                    ": Unterminated string literal. Strings cannot span multiple lines."
                );
            }

            if (escaped == '"' || escaped == '\\' ||
                escaped == 'n' || escaped == 't' || escaped == 'r') {
                advance();
                continue;
            }

            throw runtime_error(
                "Lexer Error at line " + to_string(escapeLine) +
                ", column " + to_string(escapeColumn) +
                ": Invalid escape sequence '\\" + string(1, escaped) +
                "'. Supported escapes are \\\" \\\\ \\n \\t and \\r."
            );
        }

        advance();
    }

    if (isAtEnd()) {
        throw runtime_error(
            "Lexer Error at line " + to_string(startLine) +
            ", column " + to_string(startColumn) +
            ": Unterminated string literal."
        );
    }

    // Consume closing quotation mark
    advance();

    addToken(TokenType::STRING);
}

// Read a number
void Lexer::scanNumber() {

    while (!isAtEnd() &&
           isdigit(static_cast<unsigned char>(peek()))) {
        advance();
    }

    addToken(TokenType::NUMBER);
}

// Read keywords and identifiers
void Lexer::scanIdentifier() {

    while (!isAtEnd()) {

        char c = peek();

        if (isIdentifierPart(static_cast<unsigned char>(c))) {
            advance();
        } else {
            break;
        }
    }

    string text = source.substr(start, current - start);

    static const unordered_map<string, TokenType> keywords = {
        {"QUIZ", TokenType::QUIZ},
        {"DESCRIPTION", TokenType::DESCRIPTION},
        {"DIFFICULTY", TokenType::DIFFICULTY},
        {"SHUFFLE_QUESTIONS", TokenType::SHUFFLE_QUESTIONS},
        {"SHUFFLE_OPTIONS", TokenType::SHUFFLE_OPTIONS},
        {"IMAGE", TokenType::IMAGE},
        {"IMAGE_ALT", TokenType::IMAGE_ALT},
        {"ON", TokenType::ON},
        {"OFF", TokenType::OFF},

        {"EASY", TokenType::EASY},
        {"MEDIUM", TokenType::MEDIUM},
        {"HARD", TokenType::HARD},

        {"QUESTION", TokenType::QUESTION},
        {"OPTIONS", TokenType::OPTIONS},
        {"ANSWER", TokenType::ANSWER}
    };

    auto it = keywords.find(text);

    if (it != keywords.end()) {
        addToken(it->second);
    } else {
        addToken(TokenType::IDENTIFIER);
    }
}

// Scan one token
void Lexer::scanToken() {

    char c = advance();

    switch (c) {

        case '{':
            addToken(TokenType::LEFT_BRACE);
            break;

        case '}':
            addToken(TokenType::RIGHT_BRACE);
            break;

        case '"':
            scanString();
            break;

        case '/':
            if (peek() == '/') {
                skipLineComment();
            }
            else if (peek() == '*') {
                advance(); // consume '*'
                skipBlockComment();
            }
            else {
                throw runtime_error(
                    "Lexer Error at line " + to_string(startLine) +
                    ", column " + to_string(startColumn) +
                    ": Unexpected character '/'. Use // for a comment."
                );
            }
            break;

        case '#':
            skipLineComment();
            break;

        default:

            if (isdigit(static_cast<unsigned char>(c))) {
                scanNumber();
            }
            else if (isIdentifierStart(static_cast<unsigned char>(c))) {
                scanIdentifier();
            }
            else {
                throw runtime_error(
                    "Lexer Error at line " + to_string(startLine) +
                    ", column " + to_string(startColumn) +
                    ": Unexpected character " +
                    describeCharacter(static_cast<unsigned char>(c)) + "."
                );
            }

            break;
    }
}

// Main lexical analysis function
vector<Token> Lexer::scanTokens() {

    while (!isAtEnd()) {

        skipWhitespace();

        if (isAtEnd()) {
            break;
        }

        start = current;
        startLine = line;
        startColumn = column;

        scanToken();
    }

    tokens.push_back({
        TokenType::END_OF_FILE,
        "",
        line,
        column
    });

    return tokens;
}
