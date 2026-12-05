#ifndef AST_H
#define AST_H

#include <string>
#include <vector>

// Represents one quiz question
struct Question {
    std::string prompt;

    std::string imageData;
    std::string imageAlt;

    std::vector<std::string> options;

    // Zero-based index of the correct option
    int answerIndex = -1;

    // Source location of the QUESTION keyword (1-based)
    int line = 0;
    int column = 0;
};

// Represents the complete quiz
struct Quiz {
    std::string title;

    std::string description;

    // Quiz difficulty: EASY, MEDIUM, or HARD
    std::string difficulty = "MEDIUM";

    // Creator-controlled presentation settings, defaulting to the original behavior.
    bool shuffleQuestions = false;
    bool shuffleOptions = false;

    // Source locations of the title and description strings (1-based)
    int titleLine = 0;
    int titleColumn = 0;
    int descriptionLine = 0;
    int descriptionColumn = 0;

    std::vector<Question> questions;
};

void printQuiz(const Quiz& quiz);

#endif
