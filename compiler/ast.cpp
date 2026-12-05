#include "ast.h"

#include <iostream>

void printQuiz(const Quiz& quiz) {

    std::cout << "\n========== AST OUTPUT ==========\n";

    std::cout << "Quiz Title: "
              << quiz.title << "\n";

    std::cout << "Description: "
              << quiz.description << "\n";

    std::cout << "Difficulty: "
              << quiz.difficulty << "\n";

    std::cout << "Shuffle questions: " << (quiz.shuffleQuestions ? "ON" : "OFF") << "\n";
    std::cout << "Shuffle options: " << (quiz.shuffleOptions ? "ON" : "OFF") << "\n";

    std::cout << "Total Questions: "
              << quiz.questions.size() << "\n";

    for (size_t i = 0; i < quiz.questions.size(); i++) {

        const Question& question = quiz.questions[i];

        std::cout << "\nQuestion "
                  << i + 1 << ": "
                  << question.prompt << "\n";

        if (question.line > 0) {
            std::cout << "  Location: line "
                      << question.line
                      << ", column "
                      << question.column << "\n";
        }

        for (size_t j = 0; j < question.options.size(); j++) {

            std::cout << "  "
                      << j + 1 << ". "
                      << question.options[j];

            if (static_cast<int>(j) == question.answerIndex) {
                std::cout << "  [CORRECT]";
            }

            std::cout << "\n";
        }
    }

    std::cout << "\n===============================\n";
}
