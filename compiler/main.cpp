#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "lexer.h"
#include "parser.h"
#include "ast.h"
#include "semantic.h"
#include "codegen.h"

using namespace std;
namespace fs = std::filesystem;

namespace {

constexpr const char* kVersion = "1.0.0";

struct Options {
    string inputPath;
    string outputDirectory = "output";
    bool showAst = true;
    bool quiet = false;
    bool help = false;
    bool version = false;
};

void printUsage(const char* program) {

    cout
        << "Usage: " << program << " <file.quiz> [options]\n";
}

void printHelp(const char* program) {

    cout
        << "QuizForge " << kVersion << "\n"
        << "A C++ DSL compiler that turns .quiz files into interactive\n"
        << "HTML, CSS, and JavaScript quiz applications.\n\n";

    printUsage(program);

    cout
        << "\nOptions:\n"
        << "  -o, --output <directory>  Output directory (default: output)\n"
        << "      --output=<directory>  Same as --output <directory>\n"
        << "      --ast                 Print the generated AST (default)\n"
        << "      --no-ast              Suppress AST output\n"
        << "  -q, --quiet               Suppress progress and summary output\n"
        << "  -h, --help                Show this help message\n"
        << "  -V, --version             Show the compiler version\n"
        << "\nExamples:\n"
        << "  " << program << " examples/sample.quiz\n"
        << "  " << program << " examples/hard.quiz -o build/hard-quiz\n"
        << "  " << program << " examples/sample.quiz --no-ast --quiet\n";
}

bool parseArguments(
    int argc,
    char* argv[],
    Options& options,
    string& errorMessage
) {

    bool positionalOnly = false;

    for (int i = 1; i < argc; i++) {

        string argument = argv[i];

        if (!positionalOnly && argument == "--") {
            positionalOnly = true;
            continue;
        }

        if (!positionalOnly &&
            (argument == "--help" || argument == "-h")) {
            options.help = true;
            continue;
        }

        if (!positionalOnly &&
            (argument == "--version" || argument == "-V")) {
            options.version = true;
            continue;
        }

        if (!positionalOnly &&
            (argument == "--quiet" || argument == "-q")) {
            options.quiet = true;
            continue;
        }

        if (!positionalOnly && argument == "--ast") {
            options.showAst = true;
            continue;
        }

        if (!positionalOnly && argument == "--no-ast") {
            options.showAst = false;
            continue;
        }

        if (!positionalOnly &&
            (argument == "--output" || argument == "-o")) {

            if (i + 1 >= argc) {
                errorMessage = "Missing directory after " + argument + ".";
                return false;
            }

            options.outputDirectory = argv[++i];

            if (options.outputDirectory.empty()) {
                errorMessage = "Output directory cannot be empty.";
                return false;
            }

            continue;
        }

        if (!positionalOnly &&
            argument.rfind("--output=", 0) == 0) {

            options.outputDirectory =
                argument.substr(string("--output=").size());

            if (options.outputDirectory.empty()) {
                errorMessage = "Output directory cannot be empty.";
                return false;
            }

            continue;
        }

        if (!positionalOnly && !argument.empty() && argument[0] == '-') {
            errorMessage = "Unknown option: " + argument;
            return false;
        }

        if (!options.inputPath.empty()) {
            errorMessage =
                "Multiple input files were provided. Only one .quiz file is supported.";
            return false;
        }

        options.inputPath = argument;
    }

    return true;
}

string formatDuration(int seconds) {

    const int minutes = seconds / 60;
    const int remainder = seconds % 60;

    if (minutes == 0) {
        return to_string(remainder) + " seconds";
    }

    string result = to_string(minutes) + " minute";
    if (minutes != 1) {
        result += "s";
    }

    if (remainder != 0) {
        result += " " + to_string(remainder) + " seconds";
    }

    return result;
}

string absolutePathText(const fs::path& path) {

    std::error_code error;
    fs::path absolute = fs::absolute(path, error);

    return error ? path.string() : absolute.string();
}

} // namespace

int main(int argc, char* argv[]) {

    Options options;
    string argumentError;

    if (!parseArguments(argc, argv, options, argumentError)) {
        cerr << "QuizForge: " << argumentError << "\n\n";
        printUsage(argc > 0 ? argv[0] : "quizforge");
        return 1;
    }

    if (options.help) {
        printHelp(argc > 0 ? argv[0] : "quizforge");
        return 0;
    }

    if (options.version) {
        cout << "QuizForge " << kVersion << "\n";
        return 0;
    }

    if (options.inputPath.empty()) {
        cerr << "QuizForge: no input file was provided.\n\n";
        printUsage(argc > 0 ? argv[0] : "quizforge");
        return 1;
    }

    const bool verbose = !options.quiet;
    const auto startedAt = chrono::steady_clock::now();

    const fs::path inputPath(options.inputPath);
    std::error_code fileError;

    if (!fs::exists(inputPath, fileError) || fileError) {
        cerr << "QuizForge: cannot find source file: "
             << inputPath.string() << "\n";
        return 1;
    }

    if (!fs::is_regular_file(inputPath, fileError) || fileError) {
        cerr << "QuizForge: source path is not a regular file: "
             << inputPath.string() << "\n";
        return 1;
    }

    ifstream file(inputPath, ios::binary);

    if (!file.is_open()) {
        cerr << "QuizForge: cannot open source file: "
             << inputPath.string() << "\n";
        return 1;
    }

    stringstream buffer;
    buffer << file.rdbuf();

    if (file.bad()) {
        cerr << "QuizForge: failed while reading source file: "
             << inputPath.string() << "\n";
        return 1;
    }

    const string sourceCode = buffer.str();

    if (verbose) {
        cout << "================================\n";
        cout << "       QUIZFORGE COMPILER       \n";
        cout << "================================\n";
        cout << "Source: " << inputPath.string() << "\n";
    }

    try {

        // PHASE 1: LEXICAL ANALYSIS

        if (verbose) {
            cout << "\n[1/5] Running lexer...\n";
        }

        Lexer lexer(sourceCode);
        vector<Token> tokens = lexer.scanTokens();
        const size_t tokenCount =
            tokens.empty() ? 0 : tokens.size() - 1;

        if (verbose) {
            cout << "      " << tokenCount
                 << " token" << (tokenCount == 1 ? "" : "s")
                 << " produced.\n";
        }

        // PHASE 2: SYNTAX ANALYSIS

        if (verbose) {
            cout << "\n[2/5] Running parser...\n";
        }

        Parser parser(tokens);
        Quiz quiz = parser.parse();

        if (verbose) {
            cout << "      Parsed \"" << quiz.title << "\" with "
                 << quiz.questions.size()
                 << " question" << (quiz.questions.size() == 1 ? "" : "s")
                 << ".\n";
        }

        // PHASE 3: SEMANTIC ANALYSIS

        if (verbose) {
            cout << "\n[3/5] Running semantic analyzer...\n";
        }

        SemanticAnalyzer analyzer;
        vector<string> errors = analyzer.analyze(quiz);

        if (!errors.empty()) {

            cerr << "\nSemantic analysis failed with "
                 << errors.size()
                 << " error" << (errors.size() == 1 ? "" : "s")
                 << ":\n";

            for (const string& error : errors) {
                cerr << "  - " << error << "\n";
            }

            cerr << "\nCompilation aborted. No new output was generated.\n";
            return 1;
        }

        if (verbose) {
            cout << "      Semantic checks passed.\n";
        }

        // PHASE 4: AST OUTPUT

        if (options.showAst && verbose) {
            cout << "\n[4/5] AST output...\n";
            printQuiz(quiz);
        }
        else if (verbose) {
            cout << "\n[4/5] AST output suppressed.\n";
        }

        // PHASE 5: CODE GENERATION

        if (verbose) {
            cout << "\n[5/5] Generating quiz application...\n";
        }

        CodeGenerator generator;
        generator.generate(quiz, options.outputDirectory);

        const fs::path outputDirectory(options.outputDirectory);
        const vector<string> generatedFiles = {
            "index.html",
            "style.css",
            "script.js"
        };

        size_t totalBytes = 0;

        for (const string& fileName : generatedFiles) {

            const fs::path generatedPath =
                outputDirectory / fileName;

            std::error_code error;

            if (!fs::exists(generatedPath, error) || error) {
                throw runtime_error(
                    "Expected output file was not created: " +
                    generatedPath.string()
                );
            }

            const uintmax_t bytes = fs::file_size(generatedPath, error);

            if (!error) {
                totalBytes += static_cast<size_t>(bytes);
            }
        }

        const auto finishedAt = chrono::steady_clock::now();
        const auto elapsedMs =
            chrono::duration_cast<chrono::milliseconds>(
                finishedAt - startedAt
            ).count();

        const int secondsPerQuestion =
            CodeGenerator::secondsPerQuestionFor(quiz.difficulty);
        const int totalSeconds =
            secondsPerQuestion *
            static_cast<int>(quiz.questions.size());

        if (verbose) {
            cout << "\nCompilation summary\n";
            cout << "-------------------\n";
            cout << left << setw(20) << "Source" << ": "
                 << inputPath.string() << "\n";
            cout << left << setw(20) << "Quiz title" << ": "
                 << quiz.title << "\n";
            cout << left << setw(20) << "Questions" << ": "
                 << quiz.questions.size() << "\n";
            cout << left << setw(20) << "Difficulty" << ": "
                 << quiz.difficulty << "\n";
            cout << left << setw(20) << "Time per question" << ": "
                 << secondsPerQuestion << " seconds\n";
            cout << left << setw(20) << "Total time limit" << ": "
                 << formatDuration(totalSeconds)
                 << " (" << totalSeconds << " seconds)\n";
            cout << left << setw(20) << "Tokens" << ": "
                 << tokenCount << "\n";
            cout << left << setw(20) << "Output directory" << ": "
                 << absolutePathText(outputDirectory) << "\n";
            cout << left << setw(20) << "Generated files" << ": "
                 << "index.html, style.css, script.js ("
                 << totalBytes << " bytes)\n";
            cout << left << setw(20) << "Compilation time" << ": "
                 << elapsedMs << " ms\n";

            cout << "\nQuizForge compilation completed successfully.\n";
            cout << "Open "
                 << (outputDirectory / "index.html").string()
                 << " in a browser to run the quiz.\n";
        }

    }
    catch (const exception& error) {

        cerr << "\nCompilation failed: "
             << error.what() << "\n";
        return 1;
    }
    catch (...) {

        cerr << "\nCompilation failed: an unknown error occurred.\n";
        return 1;
    }

    return 0;
}
