%skeleton "lalr1.cc"
%require "3.0"
%define api.namespace {yy}
%define api.parser.class {parser}
%define api.value.type variant
%define parse.error detailed
%parse-param { const std::vector<Token>& tokens }
%parse-param { std::size_t& cursor }
%parse-param { Quiz& result }
%parse-param { std::string& parseError }
%lex-param { const std::vector<Token>& tokens }
%lex-param { std::size_t& cursor }
%code requires {
  #include "token.h"
  #include "ast.h"
  #include <string>
  #include <vector>
  #include <utility>
  struct ParseSettings { std::string difficulty = "MEDIUM"; bool shuffleQuestions = false; bool shuffleOptions = false; };
}
%code {
  static std::string unquote(const std::string& raw) {
    std::string out;
    for (std::size_t i = 1; i + 1 < raw.size(); ++i) {
      char c = raw[i];
      if (c == '\\' && i + 2 < raw.size()) {
        char e = raw[++i];
        if (e == 'n') out += '\n'; else if (e == 't') out += '\t'; else if (e == 'r') out += '\r'; else out += e;
      } else out += c;
    }
    return out;
  }
}
%code provides {
  int yylex(yy::parser::semantic_type*, const std::vector<Token>&, std::size_t&);
}
%token <Token> QUIZ DESCRIPTION DIFFICULTY SHUFFLE_QUESTIONS SHUFFLE_OPTIONS IMAGE IMAGE_ALT ON OFF EASY MEDIUM HARD QUESTION OPTIONS ANSWER STRING NUMBER IDENTIFIER LBRACE RBRACE
%type <std::string> difficulty
%type <std::vector<std::string>> option_list
%type <std::vector<Question>> questions
%type <ParseSettings> settings
%type <std::pair<std::string, std::string>> image
%type <Question> question
%type <Quiz> document
%start document
%%
document:
    QUIZ STRING DESCRIPTION STRING settings questions {
      $$ = Quiz{};
      $$.title = unquote($2.lexeme);
      $$.description = unquote($4.lexeme);
      $$.titleLine = $2.line; $$.titleColumn = $2.column;
      $$.descriptionLine = $4.line; $$.descriptionColumn = $4.column;
      $$.difficulty = $5.difficulty;
      $$.shuffleQuestions = $5.shuffleQuestions;
      $$.shuffleOptions = $5.shuffleOptions;
      $$.questions = std::move($6);
      result = std::move($$);
    }
;
settings:
    %empty { $$ = ParseSettings{}; }
  | settings DIFFICULTY difficulty { $$ = $1; $$.difficulty = $3; }
  | settings SHUFFLE_QUESTIONS ON { $$ = $1; $$.shuffleQuestions = true; }
  | settings SHUFFLE_QUESTIONS OFF { $$ = $1; $$.shuffleQuestions = false; }
  | settings SHUFFLE_OPTIONS ON { $$ = $1; $$.shuffleOptions = true; }
  | settings SHUFFLE_OPTIONS OFF { $$ = $1; $$.shuffleOptions = false; }
;
difficulty:
    EASY { $$ = "EASY"; }
  | MEDIUM { $$ = "MEDIUM"; }
  | HARD { $$ = "HARD"; }
  | IDENTIFIER { parseError = "Invalid difficulty '" + $1.lexeme + "'. Expected EASY, MEDIUM, or HARD."; YYERROR; }
;
questions:
    question { $$ = std::vector<Question>{}; $$.push_back(std::move($1)); }
  | questions question { $$ = std::move($1); $$.push_back(std::move($2)); }
;
question:
    QUESTION STRING image OPTIONS LBRACE option_list RBRACE ANSWER NUMBER {
      if ($6.size() < 2) { parseError = "A question must have at least two options"; YYERROR; }
      long long n = 0;
      for (char c : $9.lexeme) { if (n > (2147483647LL - (c - '0')) / 10) { parseError = "Answer number is too large."; YYERROR; } n = n * 10 + (c - '0'); }
      if (n < 1) { parseError = "ANSWER must be at least 1 because options are numbered starting at 1."; YYERROR; }
      $$.line = $1.line; $$.column = $1.column; $$.prompt = unquote($2.lexeme);
      $$.imageData = $3.first; $$.imageAlt = $3.second; $$.options = std::move($6); $$.answerIndex = static_cast<int>(n - 1);
    }
;
image:
    %empty { $$ = std::pair<std::string, std::string>{"", ""}; }
  | IMAGE STRING { $$ = {unquote($2.lexeme), ""}; }
  | IMAGE STRING IMAGE_ALT STRING { $$ = {unquote($2.lexeme), unquote($4.lexeme)}; }
;
option_list:
    STRING { $$ = std::vector<std::string>{}; $$.push_back(unquote($1.lexeme)); }
  | option_list STRING { $$ = std::move($1); $$.push_back(unquote($2.lexeme)); }
;
%%
