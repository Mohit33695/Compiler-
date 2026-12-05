#include "semantic.h"

#include <cctype>
#include <string>
#include <unordered_map>

using namespace std;

namespace {

string locationPrefix(int line, int column) {

    if (line <= 0) {
        return "";
    }

    return "Line " + to_string(line) +
           ", column " + to_string(column) + ": ";
}

string trimCopy(const string& text) {

    size_t first = 0;

    while (first < text.size() &&
           isspace(static_cast<unsigned char>(text[first])) != 0) {
        first++;
    }

    size_t last = text.size();

    while (last > first &&
           isspace(static_cast<unsigned char>(text[last - 1])) != 0) {
        last--;
    }

    return text.substr(first, last - first);
}

} // namespace

// Check whether a string is empty or contains only whitespace
bool SemanticAnalyzer::isBlank(const string& text) {

    for (unsigned char c : text) {

        if (isspace(c) == 0) {
            return false;
        }
    }

    return true;
}

// Check whether difficulty is valid
bool SemanticAnalyzer::isValidDifficulty(const string& difficulty) {

    return difficulty == "EASY" ||
           difficulty == "MEDIUM" ||
           difficulty == "HARD";
}

// Normalize option text so duplicates are caught regardless of
// surrounding whitespace or letter case.
string SemanticAnalyzer::normalizeOption(const string& text) {

    string normalized = trimCopy(text);

    for (char& c : normalized) {
        c = static_cast<char>(
            tolower(static_cast<unsigned char>(c))
        );
    }

    return normalized;
}

// Perform semantic analysis
vector<string> SemanticAnalyzer::analyze(const Quiz& quiz) {

    vector<string> errors;

    // Validate quiz title
    if (isBlank(quiz.title)) {
        errors.push_back(
            locationPrefix(quiz.titleLine, quiz.titleColumn) +
            "Quiz title cannot be empty."
        );
    }

    // Validate description
    if (isBlank(quiz.description)) {
        errors.push_back(
            locationPrefix(quiz.descriptionLine, quiz.descriptionColumn) +
            "Quiz description cannot be empty."
        );
    }

    // Validate difficulty
    if (!isValidDifficulty(quiz.difficulty)) {
        errors.push_back(
            "Quiz difficulty '" + quiz.difficulty +
            "' is invalid. Use EASY, MEDIUM, or HARD."
        );
    }

    // Validate number of questions
    if (quiz.questions.empty()) {

        errors.push_back(
            "Quiz must contain at least one question."
        );
    }

    // Validate every question
    for (size_t i = 0; i < quiz.questions.size(); i++) {

        const Question& question = quiz.questions[i];

        string questionLabel =
            "Question " + to_string(i + 1);

        if (question.line > 0) {
            questionLabel +=
                " (line " + to_string(question.line) +
                ", column " + to_string(question.column) + ")";
        }

        // Validate question text
        if (isBlank(question.prompt)) {

            errors.push_back(
                questionLabel + ": Question text cannot be empty."
            );
        }

        if (!question.imageData.empty()) {
            const bool allowedImage =
                question.imageData.rfind("data:image/png;base64,", 0) == 0 ||
                question.imageData.rfind("data:image/jpeg;base64,", 0) == 0 ||
                question.imageData.rfind("data:image/webp;base64,", 0) == 0 ||
                question.imageData.rfind("data:image/gif;base64,", 0) == 0;
            if (!allowedImage) {
                errors.push_back(questionLabel +
                    ": Image must be an embedded PNG, JPEG, WebP, or GIF file.");
            }
            if (isBlank(question.imageAlt)) {
                errors.push_back(questionLabel +
                    ": Image alternative text cannot be empty.");
            }
        }

        // Validate minimum options
        if (question.options.size() < 2) {

            errors.push_back(
                questionLabel + ": At least two options are required."
            );
        }

        // Validate correct answer index
        if (question.answerIndex < 0) {

            errors.push_back(
                questionLabel +
                ": Correct answer must be at least 1."
            );
        }
        else if (question.answerIndex >=
                 static_cast<int>(question.options.size())) {

            errors.push_back(
                questionLabel +
                ": Correct answer " +
                to_string(question.answerIndex + 1) +
                " is out of range; this question has " +
                to_string(question.options.size()) +
                " option" +
                (question.options.size() == 1 ? "" : "s") + "."
            );
        }

        // Detect blank and duplicate options
        unordered_map<string, size_t> seenOptions;

        for (size_t j = 0; j < question.options.size(); j++) {

            const string& option = question.options[j];

            if (isBlank(option)) {

                errors.push_back(
                    questionLabel +
                    ": Option " + to_string(j + 1) +
                    " cannot be empty."
                );

                continue;
            }

            string normalized = normalizeOption(option);

            auto existing = seenOptions.find(normalized);

            if (existing != seenOptions.end()) {

                errors.push_back(
                    questionLabel +
                    ": Duplicate option \"" + trimCopy(option) +
                    "\" found at positions " +
                    to_string(existing->second) +
                    " and " + to_string(j + 1) + "."
                );
            }
            else {
                seenOptions[normalized] = j + 1;
            }
        }
    }

    return errors;
}
