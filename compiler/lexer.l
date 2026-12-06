%option noyywrap yylineno nodefault
%{
#include "token.h"
#include <stdexcept>
#include <string>
#include <vector>

static std::vector<Token>* outputTokens;
static int scanLine = 1, scanColumn = 1, tokenLine = 1, tokenColumn = 1;
static void advanceLocation(const char* text, int length) {
    tokenLine = scanLine; tokenColumn = scanColumn;
    for (int i = 0; i < length; ++i) {
        if (text[i] == '\n') { ++scanLine; scanColumn = 1; }
        else ++scanColumn;
    }
}
#define YY_USER_ACTION advanceLocation(yytext, yyleng);
static void addToken(TokenType type, const char* text, int length) {
    outputTokens->push_back({type, std::string(text, length), tokenLine, tokenColumn});
}
static TokenType keyword(const std::string& s) {
    if (s == "QUIZ") return TokenType::QUIZ;
    if (s == "DESCRIPTION") return TokenType::DESCRIPTION;
    if (s == "DIFFICULTY") return TokenType::DIFFICULTY;
    if (s == "SHUFFLE_QUESTIONS") return TokenType::SHUFFLE_QUESTIONS;
    if (s == "SHUFFLE_OPTIONS") return TokenType::SHUFFLE_OPTIONS;
    if (s == "IMAGE") return TokenType::IMAGE;
    if (s == "IMAGE_ALT") return TokenType::IMAGE_ALT;
    if (s == "ON") return TokenType::ON;
    if (s == "OFF") return TokenType::OFF;
    if (s == "EASY") return TokenType::EASY;
    if (s == "MEDIUM") return TokenType::MEDIUM;
    if (s == "HARD") return TokenType::HARD;
    if (s == "QUESTION") return TokenType::QUESTION;
    if (s == "OPTIONS") return TokenType::OPTIONS;
    if (s == "ANSWER") return TokenType::ANSWER;
    return TokenType::IDENTIFIER;
}
static std::string where() { return "line " + std::to_string(tokenLine) + ", column " + std::to_string(tokenColumn); }
%}
%%
[ \t\r\v\f\n]+                { }
"//"[^\n]*                       { }
"#"[^\n]*                        { }
"/*"([^*]|\*+[^*/])*"*/"          { }
"/*"([^*]|\*+[^*/])*             { throw std::runtime_error("Lexer Error at " + where() + ": Unterminated block comment."); }
\"([^\"\\\n\r]|\\.)*\"     {
    for (int i = 1; i < yyleng - 1; ++i) if (yytext[i] == '\\') {
        const char e = yytext[++i];
        if (e != '"' && e != '\\' && e != 'n' && e != 't' && e != 'r')
            throw std::runtime_error("Lexer Error at " + where() + ": Invalid escape sequence.");
    }
    addToken(TokenType::STRING, yytext, yyleng);
}
\"([^\"\\\n\r]|\\.)*             { throw std::runtime_error("Lexer Error at " + where() + ": Unterminated string literal. Strings cannot span multiple lines."); }
[0-9]+                           { addToken(TokenType::NUMBER, yytext, yyleng); }
[A-Za-z_][A-Za-z_0-9]*           { addToken(keyword(std::string(yytext, yyleng)), yytext, yyleng); }
"{"                              { addToken(TokenType::LEFT_BRACE, yytext, yyleng); }
"}"                              { addToken(TokenType::RIGHT_BRACE, yytext, yyleng); }
"/"                              { throw std::runtime_error("Lexer Error at " + where() + ": Unexpected character '/'. Use // for a comment."); }
.                                { throw std::runtime_error("Lexer Error at " + where() + ": Unexpected character '" + std::string(yytext, yyleng) + "'."); }
%%
std::vector<Token> runFlexLexer(const std::string& source) {
    std::vector<Token> result;
    outputTokens = &result; scanLine = scanColumn = 1;
    YY_BUFFER_STATE buffer = yy_scan_bytes(source.data(), static_cast<int>(source.size()));
    try { yylex(); }
    catch (...) { yy_delete_buffer(buffer); outputTokens = nullptr; throw; }
    yy_delete_buffer(buffer); outputTokens = nullptr;
    result.push_back({TokenType::END_OF_FILE, "", scanLine, scanColumn});
    return result;
}
