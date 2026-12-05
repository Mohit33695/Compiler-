#include <chrono>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "ast.h"
#include "codegen.h"
#include "lexer.h"
#include "parser.h"
#include "semantic.h"

using namespace std;
namespace fs = std::filesystem;

namespace {

int checksRun = 0;
int checksFailed = 0;

void expect(bool condition, const string& description) {

    checksRun++;

    if (!condition) {
        checksFailed++;
        cout << "  [FAIL] " << description << "\n";
    }
}

void expectContains(
    const string& haystack,
    const string& needle,
    const string& description
) {

    expect(
        haystack.find(needle) != string::npos,
        description + " (expected to find: " + needle + ")"
    );
}

void expectNotContains(
    const string& haystack,
    const string& needle,
    const string& description
) {

    expect(
        haystack.find(needle) == string::npos,
        description + " (unexpected content: " + needle + ")"
    );
}

template <typename Callable>
void expectThrowsContaining(
    Callable action,
    const string& expectedText,
    const string& description
) {

    try {
        action();
        expect(false, description + " (no exception was thrown)");
    }
    catch (const exception& error) {

        const string message = error.what();

        expect(
            message.find(expectedText) != string::npos,
            description + " (message was: " + message + ")"
        );
    }
    catch (...) {
        expect(false, description + " (non-standard exception was thrown)");
    }
}

void runTest(
    const string& name,
    const function<void()>& test
) {

    cout << "\n[ RUN      ] " << name << "\n";

    const int failuresBefore = checksFailed;

    try {
        test();
    }
    catch (const exception& error) {
        checksFailed++;
        cout << "  [FAIL] Unexpected exception: "
             << error.what() << "\n";
    }
    catch (...) {
        checksFailed++;
        cout << "  [FAIL] Unexpected non-standard exception.\n";
    }

    if (checksFailed == failuresBefore) {
        cout << "[       OK ]\n";
    }
    else {
        cout << "[  FAILED  ]\n";
    }
}

vector<Token> lexSource(const string& source) {
    Lexer lexer(source);
    return lexer.scanTokens();
}

Quiz parseSource(const string& source) {
    Parser parser(lexSource(source));
    return parser.parse();
}

string validQuizSource(const string& difficulty = "MEDIUM") {

    string source =
        "QUIZ \"Test Quiz\"\n"
        "DESCRIPTION \"A quiz used by the test suite\"\n";

    if (!difficulty.empty()) {
        source += "DIFFICULTY " + difficulty + "\n";
    }

    source +=
        "QUESTION \"What is 2 + 2?\"\n"
        "OPTIONS {\n"
        "    \"3\"\n"
        "    \"4\"\n"
        "    \"5\"\n"
        "}\n"
        "ANSWER 2\n";

    return source;
}

string readFile(const fs::path& path) {

    ifstream file(path, ios::binary);

    if (!file.is_open()) {
        throw runtime_error("Cannot open generated file: " + path.string());
    }

    stringstream buffer;
    buffer << file.rdbuf();

    return buffer.str();
}

size_t characterCount(const string& text, char character) {

    size_t count = 0;

    for (char c : text) {
        if (c == character) {
            count++;
        }
    }

    return count;
}

class TempDirectory {
public:
    TempDirectory() {

        const auto stamp = chrono::steady_clock::now()
            .time_since_epoch()
            .count();

        path = fs::temp_directory_path() /
               ("quizforge-tests-" + to_string(stamp));

        fs::create_directories(path);
    }

    ~TempDirectory() {
        std::error_code error;
        fs::remove_all(path, error);
    }

    fs::path path;
};

Quiz makeCodegenQuiz(
    const string& difficulty,
    int questionCount
) {

    Quiz quiz;
    quiz.title = "Compiled <Quiz> & \"Test\"";
    quiz.description = "A </script> & <b> description";
    quiz.difficulty = difficulty;
    quiz.titleLine = 2;
    quiz.titleColumn = 6;
    quiz.descriptionLine = 3;
    quiz.descriptionColumn = 13;

    for (int i = 0; i < questionCount; i++) {

        Question question;
        question.prompt =
            "Question " + to_string(i + 1) +
            " with <tag> & \"quotes\" and </script>";
        question.options = {
            "Correct </script> option",
            "Wrong <option>",
            "Another & option"
        };
        question.answerIndex = 0;
        question.line = 10 + i * 6;
        question.column = 1;

        quiz.questions.push_back(question);
    }

    return quiz;
}

void lexerKeywords() {

    const vector<Token> tokens = lexSource(
        "QUIZ DESCRIPTION DIFFICULTY EASY MEDIUM HARD "
        "QUESTION OPTIONS ANSWER"
    );

    const vector<TokenType> expected = {
        TokenType::QUIZ,
        TokenType::DESCRIPTION,
        TokenType::DIFFICULTY,
        TokenType::EASY,
        TokenType::MEDIUM,
        TokenType::HARD,
        TokenType::QUESTION,
        TokenType::OPTIONS,
        TokenType::ANSWER,
        TokenType::END_OF_FILE
    };

    expect(tokens.size() == expected.size(),
           "All keywords should be recognized and followed by EOF.");

    for (size_t i = 0; i < expected.size() && i < tokens.size(); i++) {
        expect(tokens[i].type == expected[i],
               "Keyword token " + to_string(i) + " should have the expected type.");
    }
}

void lexerStringsNumbersAndLocations() {

    const vector<Token> tokens = lexSource(
        "QUIZ \"Hello world\"\nANSWER 1\n"
    );

    expect(tokens.size() == 5, "Lexer should produce four tokens plus EOF.");
    expect(tokens[0].type == TokenType::QUIZ, "First token should be QUIZ.");
    expect(tokens[1].type == TokenType::STRING, "Second token should be a string.");
    expect(tokens[1].lexeme == "\"Hello world\"",
           "String token should retain its quotes.");
    expect(tokens[1].line == 1 && tokens[1].column == 6,
           "String token should start at line 1, column 6.");
    expect(tokens[2].type == TokenType::ANSWER, "Third token should be ANSWER.");
    expect(tokens[2].line == 2 && tokens[2].column == 1,
           "ANSWER should start at line 2, column 1.");
    expect(tokens[3].type == TokenType::NUMBER, "Fourth token should be a number.");
    expect(tokens[3].lexeme == "1", "Number lexeme should be 1.");
    expect(tokens[3].line == 2 && tokens[3].column == 8,
           "Number should start at line 2, column 8.");
    expect(tokens[4].type == TokenType::END_OF_FILE,
           "The final token should be EOF.");
}

void lexerRejectsUnexpectedCharacter() {

    expectThrowsContaining(
        [] { lexSource("QUIZ @"); },
        "line 1, column 6",
        "Unexpected character should report its line and column."
    );

    expectThrowsContaining(
        [] { lexSource("QUIZ @"); },
        "Unexpected character '@'",
        "Unexpected character should identify the character."
    );
}

void lexerRejectsUnterminatedString() {

    expectThrowsContaining(
        [] { lexSource("QUIZ \"broken"); },
        "Unterminated string literal",
        "Unterminated strings should be rejected."
    );

    expectThrowsContaining(
        [] { lexSource("QUIZ \"broken"); },
        "line 1, column 6",
        "Unterminated string errors should include line and column."
    );

    expectThrowsContaining(
        [] { lexSource("QUIZ \"broken\nmore"); },
        "cannot span multiple lines",
        "Strings spanning lines should be rejected."
    );
}

void lexerHandlesEscapesAndComments() {

    const vector<Token> tokens = lexSource(
        "// line comment\n"
        "# hash comment\n"
        "/* block\n"
        "   comment */\n"
        "QUIZ \"A \\\"quoted\\\" \\\\ value\"\n"
    );

    expect(tokens.size() == 3, "Comments should not produce tokens.");
    expect(tokens[0].type == TokenType::QUIZ,
           "QUIZ should follow the comments.");
    expect(tokens[1].lexeme == "\"A \\\"quoted\\\" \\\\ value\"",
           "Escaped characters should be preserved in the raw string token.");

    expectThrowsContaining(
        [] { lexSource("QUIZ \"bad \\q\""); },
        "Invalid escape sequence",
        "Unsupported escapes should be rejected."
    );

    expectThrowsContaining(
        [] { lexSource("/* unfinished"); },
        "Unterminated block comment",
        "Unterminated block comments should be rejected."
    );
}

void lexerHandlesBomAndCrLf() {

    const string bom = string("\xEF\xBB\xBF", 3);
    const vector<Token> tokens = lexSource(
        bom + "QUIZ \"x\"\r\nDESCRIPTION \"y\"\r\n"
    );

    expect(tokens[0].type == TokenType::QUIZ,
           "A UTF-8 BOM should be ignored.");
    expect(tokens[2].type == TokenType::DESCRIPTION,
           "CRLF input should be tokenized correctly.");
    expect(tokens[2].line == 2 && tokens[2].column == 1,
           "CRLF input should keep accurate line tracking.");
}

void parserParsesCompleteQuiz() {

    const string source =
        "QUIZ \"C++ Basics\"\n"
        "DESCRIPTION \"A test quiz\"\n"
        "DIFFICULTY HARD\n"
        "QUESTION \"Q1?\"\n"
        "OPTIONS {\n"
        "    \"A\"\n"
        "    \"B\"\n"
        "    \"C\"\n"
        "}\n"
        "ANSWER 2\n"
        "QUESTION \"Q2?\"\n"
        "OPTIONS {\n"
        "    \"Yes\"\n"
        "    \"No\"\n"
        "}\n"
        "ANSWER 1\n";

    const Quiz quiz = parseSource(source);

    expect(quiz.title == "C++ Basics", "Quiz title should be parsed.");
    expect(quiz.description == "A test quiz",
           "Quiz description should be parsed.");
    expect(quiz.difficulty == "HARD", "Difficulty should be parsed.");
    expect(quiz.questions.size() == 2,
           "Two questions should be parsed.");
    expect(quiz.questions[0].prompt == "Q1?",
           "First question prompt should be parsed.");
    expect(quiz.questions[0].options.size() == 3,
           "First question should have three options.");
    expect(quiz.questions[0].answerIndex == 1,
           "ANSWER 2 should map to zero-based index 1.");
    expect(quiz.questions[0].line == 4 && quiz.questions[0].column == 1,
           "Question source location should be recorded.");
    expect(quiz.questions[1].answerIndex == 0,
           "ANSWER 1 should map to zero-based index 0.");
}

void parserSupportsAllDifficultiesAndDefault() {

    const vector<string> difficulties = {"EASY", "MEDIUM", "HARD"};

    for (const string& difficulty : difficulties) {
        const Quiz quiz = parseSource(validQuizSource(difficulty));
        expect(quiz.difficulty == difficulty,
               "Parser should accept " + difficulty + ".");
    }

    const Quiz defaultQuiz = parseSource(validQuizSource(""));
    expect(defaultQuiz.difficulty == "MEDIUM",
           "Missing DIFFICULTY should default to MEDIUM.");
}

void parserReadsCreatorShuffleSettings() {
    const Quiz defaults = parseSource(validQuizSource());
    expect(!defaults.shuffleQuestions && !defaults.shuffleOptions,
           "Legacy quiz files should keep shuffling disabled by default.");

    string source = validQuizSource();
    const size_t questions = source.find("QUESTION");
    source.insert(questions,
        "SHUFFLE_QUESTIONS ON\nSHUFFLE_OPTIONS OFF\n");
    const Quiz configured = parseSource(source);
    expect(configured.shuffleQuestions,
           "SHUFFLE_QUESTIONS ON should be retained by the parser.");
    expect(!configured.shuffleOptions,
           "SHUFFLE_OPTIONS OFF should be retained by the parser.");

    source.replace(source.find("SHUFFLE_OPTIONS OFF"),
                   string("SHUFFLE_OPTIONS OFF").size(),
                   "SHUFFLE_OPTIONS ON");
    expect(parseSource(source).shuffleOptions,
           "SHUFFLE_OPTIONS ON should be retained by the parser.");
}

void parserReadsQuestionImages() {
    string source = validQuizSource();
    const size_t promptEnd = source.find("\nOPTIONS");
    source.insert(promptEnd,
        "\nIMAGE \"data:image/png;base64,aGVsbG8=\"\n"
        "IMAGE_ALT \"A diagram\"");
    const Quiz quiz = parseSource(source);
    expect(quiz.questions[0].imageData == "data:image/png;base64,aGVsbG8=",
           "IMAGE should preserve the embedded image data.");
    expect(quiz.questions[0].imageAlt == "A diagram",
           "IMAGE_ALT should preserve accessible alternative text.");
}

void parserRejectsInvalidDifficulty() {

    expectThrowsContaining(
        [] { parseSource(validQuizSource("EXPERT")); },
        "Invalid difficulty",
        "An unknown difficulty should be rejected."
    );

    expectThrowsContaining(
        [] { parseSource(validQuizSource("medium")); },
        "Expected EASY, MEDIUM, or HARD",
        "Difficulty keywords should be case-sensitive."
    );
}

void parserRejectsMissingKeywordsAndBraces() {

    expectThrowsContaining(
        [] { parseSource("DESCRIPTION \"x\"\n"); },
        "QUIZ",
        "A missing QUIZ keyword should be reported."
    );

    expectThrowsContaining(
        [] {
            parseSource(
                "QUIZ \"x\"\n"
                "QUESTION \"q?\"\n"
                "OPTIONS { \"a\" \"b\" }\n"
                "ANSWER 1\n"
            );
        },
        "DESCRIPTION",
        "A missing DESCRIPTION keyword should be reported."
    );

    expectThrowsContaining(
        [] {
            parseSource(
                "QUIZ \"x\"\n"
                "DESCRIPTION \"d\"\n"
                "QUESTION \"q?\"\n"
                "{\n"
                "  \"a\"\n"
                "  \"b\"\n"
                "}\n"
                "ANSWER 1\n"
            );
        },
        "OPTIONS",
        "A missing OPTIONS keyword should be reported."
    );

    expectThrowsContaining(
        [] {
            parseSource(
                "QUIZ \"x\"\n"
                "DESCRIPTION \"d\"\n"
                "QUESTION \"q?\"\n"
                "OPTIONS {\n"
                "  \"a\"\n"
                "  \"b\"\n"
                "ANSWER 1\n"
            );
        },
        "OPTIONS block",
        "A missing closing brace should be reported."
    );

    expectThrowsContaining(
        [] {
            parseSource(
                "QUIZ \"x\"\n"
                "DESCRIPTION \"d\"\n"
                "QUESTION \"q?\"\n"
                "OPTIONS {\n"
                "  \"only one\"\n"
                "}\n"
                "ANSWER 1\n"
            );
        },
        "at least two options",
        "A single option should be rejected."
    );

    expectThrowsContaining(
        [] {
            parseSource(
                "QUIZ \"x\"\n"
                "DESCRIPTION \"d\"\n"
                "QUESTION \"q?\"\n"
                "OPTIONS {\n"
                "  \"a\"\n"
                "  \"b\"\n"
                "}\n"
            );
        },
        "ANSWER",
        "A missing ANSWER keyword should be reported."
    );
}

void parserRejectsInvalidAnswersAndQuestions() {

    expectThrowsContaining(
        [] {
            parseSource(
                "QUIZ \"x\"\n"
                "DESCRIPTION \"d\"\n"
                "QUESTION \"q?\"\n"
                "OPTIONS { \"a\" \"b\" }\n"
                "ANSWER 0\n"
            );
        },
        "at least 1",
        "ANSWER 0 should be rejected."
    );

    expectThrowsContaining(
        [] {
            parseSource(
                "QUIZ \"x\"\n"
                "DESCRIPTION \"d\"\n"
                "QUESTION \"q?\"\n"
                "OPTIONS { \"a\" \"b\" }\n"
                "ANSWER \"1\"\n"
            );
        },
        "numeric answer",
        "A non-numeric answer should be rejected."
    );

    expectThrowsContaining(
        [] {
            parseSource(
                "QUIZ \"x\"\n"
                "DESCRIPTION \"d\"\n"
                "QUESTION \"q?\"\n"
                "OPTIONS { \"a\" \"b\" }\n"
                "ANSWER 999999999999\n"
            );
        },
        "too large",
        "An overflowing answer should be rejected."
    );

    expectThrowsContaining(
        [] {
            parseSource(
                "QUIZ \"x\"\n"
                "DESCRIPTION \"d\"\n"
            );
        },
        "at least one QUESTION",
        "A quiz without questions should be rejected."
    );

    expectThrowsContaining(
        [] {
            parseSource(validQuizSource() + "BOGUS\n");
        },
        "Unexpected content",
        "Trailing content should be rejected."
    );
}

void parserUnescapesStrings() {

    const string source =
        "QUIZ \"A \\\"quoted\\\" title\"\n"
        "DESCRIPTION \"Line\\nBreak\"\n"
        "QUESTION \"Tab\\tseparated?\"\n"
        "OPTIONS {\n"
        "  \"slash \\\\ value\"\n"
        "  \"plain\"\n"
        "}\n"
        "ANSWER 1\n";

    const Quiz quiz = parseSource(source);

    expect(quiz.title == "A \"quoted\" title",
           "Escaped quotes should be unescaped in the AST.");
    expect(quiz.description == "Line\nBreak",
           "Escaped newlines should be unescaped in the AST.");
    expect(quiz.questions[0].prompt == "Tab\tseparated?",
           "Escaped tabs should be unescaped in the AST.");
    expect(quiz.questions[0].options[0] == "slash \\ value",
           "Escaped backslashes should be unescaped in the AST.");
}

void semanticAcceptsValidQuiz() {

    SemanticAnalyzer analyzer;
    const Quiz quiz = parseSource(validQuizSource());

    const vector<string> errors = analyzer.analyze(quiz);

    expect(errors.empty(), "A valid quiz should have no semantic errors.");
}

void semanticValidatesHeader() {

    SemanticAnalyzer analyzer;
    Quiz quiz = parseSource(validQuizSource());

    quiz.title = "   ";
    quiz.description = "\t\n";
    quiz.titleLine = 2;
    quiz.titleColumn = 6;
    quiz.descriptionLine = 3;
    quiz.descriptionColumn = 13;

    const vector<string> errors = analyzer.analyze(quiz);

    bool titleError = false;
    bool descriptionError = false;
    bool locationError = false;

    for (const string& error : errors) {
        if (error.find("title cannot be empty") != string::npos) {
            titleError = true;
        }
        if (error.find("description cannot be empty") != string::npos) {
            descriptionError = true;
        }
        if (error.find("Line 2, column 6") != string::npos) {
            locationError = true;
        }
    }

    expect(titleError, "Blank quiz titles should be rejected.");
    expect(descriptionError, "Blank descriptions should be rejected.");
    expect(locationError, "Header errors should include source locations.");
}

void semanticValidatesDifficulty() {

    SemanticAnalyzer analyzer;
    Quiz quiz = parseSource(validQuizSource());

    quiz.difficulty = "EXPERT";

    const vector<string> errors = analyzer.analyze(quiz);

    bool found = false;

    for (const string& error : errors) {
        if (error.find("difficulty") != string::npos ||
            error.find("Difficulty") != string::npos) {
            found = true;
        }
    }

    expect(found, "An invalid difficulty should be reported.");
}

void semanticValidatesQuestions() {

    SemanticAnalyzer analyzer;
    Quiz quiz = parseSource(validQuizSource());

    quiz.questions[0].prompt = " ";
    quiz.questions[0].options = {"A", "B"};
    quiz.questions[0].answerIndex = 5;

    vector<string> errors = analyzer.analyze(quiz);

    bool emptyPrompt = false;
    bool outOfRange = false;

    for (const string& error : errors) {
        if (error.find("Question text cannot be empty") != string::npos) {
            emptyPrompt = true;
        }
        if (error.find("out of range") != string::npos) {
            outOfRange = true;
        }
    }

    expect(emptyPrompt, "Blank question prompts should be rejected.");
    expect(outOfRange, "Out-of-range answers should be rejected.");

    quiz = parseSource(validQuizSource());
    quiz.questions[0].options = {"only"};
    quiz.questions[0].answerIndex = 0;

    errors = analyzer.analyze(quiz);

    bool tooFew = false;

    for (const string& error : errors) {
        if (error.find("At least two options") != string::npos) {
            tooFew = true;
        }
    }

    expect(tooFew, "Questions with fewer than two options should be rejected.");

    quiz = parseSource(validQuizSource());
    quiz.questions[0].answerIndex = -1;

    errors = analyzer.analyze(quiz);
    bool negativeAnswer = false;

    for (const string& error : errors) {
        if (error.find("at least 1") != string::npos) {
            negativeAnswer = true;
        }
    }

    expect(negativeAnswer, "Negative answer indexes should be rejected.");
}

void semanticDetectsDuplicateAndBlankOptions() {

    SemanticAnalyzer analyzer;
    Quiz quiz = parseSource(validQuizSource());

    quiz.questions[0].options = {
        "  Paris ",
        "paris",
        ""
    };
    quiz.questions[0].answerIndex = 0;

    const vector<string> errors = analyzer.analyze(quiz);

    bool duplicate = false;
    bool blank = false;

    for (const string& error : errors) {
        if (error.find("Duplicate option") != string::npos) {
            duplicate = true;
        }
        if (error.find("cannot be empty") != string::npos) {
            blank = true;
        }
    }

    expect(duplicate,
           "Duplicate options should be detected case-insensitively and ignoring whitespace.");
    expect(blank, "Blank options should be rejected.");
}

void codegenCreatesApplicationFiles() {

    TempDirectory temp;
    const fs::path output = temp.path / "easy-quiz";

    CodeGenerator generator;
    const Quiz quiz = makeCodegenQuiz("EASY", 3);

    generator.generate(quiz, output.string());

    const fs::path htmlPath = output / "index.html";
    const fs::path cssPath = output / "style.css";
    const fs::path jsPath = output / "script.js";

    expect(fs::exists(htmlPath), "Code generation should create index.html.");
    expect(fs::exists(cssPath), "Code generation should create style.css.");
    expect(fs::exists(jsPath), "Code generation should create script.js.");
    expect(fs::file_size(htmlPath) > 1000,
           "Generated HTML should contain a complete page.");
    expect(fs::file_size(cssPath) > 1000,
           "Generated CSS should contain the full stylesheet.");
    expect(fs::file_size(jsPath) > 1000,
           "Generated JavaScript should contain the full application.");
}

void codegenGeneratesSafeHTML() {

    TempDirectory temp;
    const fs::path output = temp.path / "safe";

    CodeGenerator generator;
    generator.generate(makeCodegenQuiz("MEDIUM", 2), output.string());

    const string html = readFile(output / "index.html");

    expect(html.rfind("<!DOCTYPE html>", 0) == 0,
           "Generated HTML should start with a doctype.");
    expectContains(html, "</html>", "Generated HTML should be complete.");
    expectContains(html, "data-question-count=\"2\"",
                   "HTML should expose the question count.");
    expectContains(html, "data-difficulty=\"MEDIUM\"",
                   "HTML should expose the selected difficulty.");
    expectContains(html, "data-seconds-per-question=\"60\"",
                   "MEDIUM should use 60 seconds per question.");
    expectContains(html, "data-total-time=\"120\"",
                   "Two MEDIUM questions should total 120 seconds.");
    expectContains(html, "Compiled &lt;Quiz&gt; &amp; &quot;Test&quot;",
                   "The quiz title should be HTML-escaped.");
    expectNotContains(html, "Compiled <Quiz>",
                      "Raw HTML in the quiz title must not be emitted.");
    expectNotContains(html, "id=\"difficulty-group\"",
                      "Learners should not see creator settings controls.");
    expectContains(html, "How this quiz works",
                   "Welcome screen should provide learner instructions.");
    expectContains(html, "id=\"timer\"",
                   "Quiz screen should include a visible timer.");
    expectContains(html, "id=\"confirm-modal\"",
                   "Submission confirmation should be present.");
    expectContains(html, "id=\"review-list\"",
                   "Result review section should be present.");
    expectContains(html, "id=\"time-taken\"",
                   "Result screen should include time taken.");
    expectContains(html, "script src=\"script.js\"",
                   "HTML should load the generated script.");
}

void codegenLocksCreatorSelectedSettings() {
    TempDirectory temp;
    Quiz quiz = makeCodegenQuiz("HARD", 2);
    quiz.shuffleQuestions = true;
    quiz.shuffleOptions = false;

    CodeGenerator generator;
    generator.generate(quiz, temp.path.string());
    const string html = readFile(temp.path / "index.html");
    const string js = readFile(temp.path / "script.js");

    expectContains(html, "data-difficulty=\"HARD\"",
                   "The generated learner quiz should retain the creator's difficulty.");
    expectNotContains(html, "id=\"shuffle-questions\"",
                      "Shuffle settings should be hidden from learners.");
    expectNotContains(html, "id=\"shuffle-options\"",
                      "Shuffle settings should be hidden from learners.");
    expectContains(js, "shuffleQuestions: true", "The generated quiz should retain question shuffling.");
    expectContains(js, "shuffleOptions: false", "The generated quiz should retain option shuffling.");
    expectContains(js, "state.shuffleQuestionsEnabled = quizData.shuffleQuestions",
                   "Learner controls should not override creator shuffle settings.");
    expectNotContains(js, "difficultyInputs",
                      "Generated startup must not attach removed learner difficulty controls.");

    quiz.questions[0].imageData = "data:image/png;base64,aGVsbG8=";
    quiz.questions[0].imageAlt = "A small test image";
    generator.generate(quiz, temp.path.string());
    const string imageScript = readFile(temp.path / "script.js");
    expectContains(imageScript, "data:image/png;base64,aGVsbG8=",
                   "Embedded question image should be preserved in generated quiz data.");
    expectContains(imageScript, "question-image",
                   "Generated quiz should render uploaded question images.");
}

void codegenGeneratesStylesAndScripts() {

    TempDirectory temp;
    const fs::path output = temp.path / "assets";

    CodeGenerator generator;
    generator.generate(makeCodegenQuiz("HARD", 2), output.string());

    const string css = readFile(output / "style.css");
    const string js = readFile(output / "script.js");

    expectContains(css, ".timer.is-warning",
                   "CSS should style the 30-second warning state.");
    expectContains(css, "@media (max-width: 620px)",
                   "CSS should include a mobile breakpoint.");
    expectContains(css, "prefers-reduced-motion",
                   "CSS should respect reduced-motion preferences.");
    expectContains(css, ".score-ring",
                   "CSS should style the result score ring.");
    expect(characterCount(css, '{') == characterCount(css, '}'),
           "CSS braces should be balanced.");

    expectContains(js, "defaultDifficulty: \"HARD\"",
                   "JavaScript should receive the DSL difficulty.");
    expectContains(js, "EASY: 30, MEDIUM: 60, HARD: 90",
                   "JavaScript should contain all difficulty durations.");
    expectContains(js, "function resetTimer",
                   "The timer reset logic should be generated.");
    expectContains(js, "function stopTimer",
                   "The timer stop logic should be generated.");
    expectContains(js, "function finishQuiz",
                   "The quiz completion logic should be generated.");
    expectContains(js, "function requestSubmit",
                   "Submission confirmation logic should be generated.");
    expectContains(js, "window.clearInterval",
                   "Timers should be cleared explicitly.");
    expectContains(js, "deadline",
                   "The timer should use an absolute deadline.");
    expectNotContains(js, "innerHTML",
                      "Dynamic content must not use innerHTML.");
    expectNotContains(js, "</script>",
                      "Generated JavaScript must not contain a raw script terminator.");
    expectContains(js, "\\u003c/script\\u003e",
                   "Angle brackets from quiz text should be Unicode-escaped.");
    expectContains(js, "\\\"quotes\\\"",
                   "Quotes from quiz text should be escaped in JavaScript strings.");
    expect(characterCount(js, '{') == characterCount(js, '}'),
           "JavaScript braces should be balanced.");
}

void codegenCalculatesTimerForEveryDifficulty() {

    struct TimerCase {
        const char* difficulty;
        int questions;
        int expectedSeconds;
    };

    const TimerCase cases[] = {
        {"EASY", 1, 30},
        {"EASY", 5, 150},
        {"MEDIUM", 2, 120},
        {"MEDIUM", 4, 240},
        {"HARD", 3, 270},
        {"HARD", 6, 540}
    };

    TempDirectory temp;
    CodeGenerator generator;

    int index = 0;

    for (const TimerCase& timerCase : cases) {

        const fs::path output =
            temp.path / ("case-" + to_string(index++));

        generator.generate(
            makeCodegenQuiz(timerCase.difficulty, timerCase.questions),
            output.string()
        );

        const string html = readFile(output / "index.html");

        expectContains(
            html,
            "data-seconds-per-question=\"" +
                to_string(timerCase.expectedSeconds / timerCase.questions) + "\"",
            string("Per-question time should match ") + timerCase.difficulty + "."
        );

        expectContains(
            html,
            "data-total-time=\"" + to_string(timerCase.expectedSeconds) + "\"",
            string("Total timer should be questions x per-question time for ") +
                timerCase.difficulty + "."
        );
    }

    expect(CodeGenerator::secondsPerQuestionFor("EASY") == 30,
           "EASY should map to 30 seconds per question.");
    expect(CodeGenerator::secondsPerQuestionFor("MEDIUM") == 60,
           "MEDIUM should map to 60 seconds per question.");
    expect(CodeGenerator::secondsPerQuestionFor("HARD") == 90,
           "HARD should map to 90 seconds per question.");
    expect(CodeGenerator::secondsPerQuestionFor("UNKNOWN") == 60,
           "Unknown difficulties should fall back to MEDIUM.");
}

void codegenValidatesOutputDirectory() {

    TempDirectory temp;
    const fs::path blocker = temp.path / "not-a-directory";

    {
        ofstream file(blocker);
        file << "blocking file";
    }

    CodeGenerator generator;

    expectThrowsContaining(
        [&] { generator.generate(makeCodegenQuiz("EASY", 1), blocker.string()); },
        "not a directory",
        "An output path that is a file should be rejected."
    );

    const fs::path nested = temp.path / "nested" / "deeper" / "quiz";

    generator.generate(makeCodegenQuiz("EASY", 1), nested.string());

    expect(fs::exists(nested / "index.html"),
           "Nested output directories should be created automatically.");
}

} // namespace

int main() {

    cout << "========================================\n";
    cout << "       QUIZFORGE TEST SUITE            \n";
    cout << "========================================\n";

    runTest("Lexer: recognizes all keywords", lexerKeywords);
    runTest("Lexer: strings, numbers, locations",
            lexerStringsNumbersAndLocations);
    runTest("Lexer: rejects unexpected characters",
            lexerRejectsUnexpectedCharacter);
    runTest("Lexer: rejects unterminated strings",
            lexerRejectsUnterminatedString);
    runTest("Lexer: escapes and comments", lexerHandlesEscapesAndComments);
    runTest("Lexer: BOM and CRLF handling", lexerHandlesBomAndCrLf);

    runTest("Parser: parses a complete quiz", parserParsesCompleteQuiz);
    runTest("Parser: all difficulties and MEDIUM default",
            parserSupportsAllDifficultiesAndDefault);
    runTest("Parser: creator shuffle settings", parserReadsCreatorShuffleSettings);
    runTest("Parser: question image metadata", parserReadsQuestionImages);
    runTest("Parser: rejects invalid difficulty",
            parserRejectsInvalidDifficulty);
    runTest("Parser: missing keywords and braces",
            parserRejectsMissingKeywordsAndBraces);
    runTest("Parser: invalid answers and questions",
            parserRejectsInvalidAnswersAndQuestions);
    runTest("Parser: unescapes strings", parserUnescapesStrings);

    runTest("Semantic: accepts a valid quiz", semanticAcceptsValidQuiz);
    runTest("Semantic: validates title and description",
            semanticValidatesHeader);
    runTest("Semantic: validates difficulty", semanticValidatesDifficulty);
    runTest("Semantic: validates questions and answers",
            semanticValidatesQuestions);
    runTest("Semantic: duplicate and blank options",
            semanticDetectsDuplicateAndBlankOptions);

    runTest("Codegen: creates application files",
            codegenCreatesApplicationFiles);
    runTest("Codegen: safe HTML", codegenGeneratesSafeHTML);
    runTest("Codegen: creator settings are locked", codegenLocksCreatorSelectedSettings);
    runTest("Codegen: CSS and JavaScript", codegenGeneratesStylesAndScripts);
    runTest("Codegen: timer for every difficulty",
            codegenCalculatesTimerForEveryDifficulty);
    runTest("Codegen: validates output directory",
            codegenValidatesOutputDirectory);

    cout << "\n========================================\n";
    cout << "Assertions: " << checksRun
         << "  Failures: " << checksFailed << "\n";

    if (checksFailed == 0) {
        cout << "RESULT: ALL TESTS PASSED\n";
        return 0;
    }

    cout << "RESULT: TESTS FAILED\n";
    return 1;
}
