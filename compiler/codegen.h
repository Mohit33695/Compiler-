#ifndef CODEGEN_H
#define CODEGEN_H

#include "ast.h"
#include <string>

class CodeGenerator {

public:

    void generate(const Quiz& quiz,
                  const std::string& outputDirectory);

    // Seconds allowed per question for a difficulty level.
    static int secondsPerQuestionFor(const std::string& difficulty);

private:

    std::string escapeHTML(const std::string& text);

    std::string escapeJS(const std::string& text);

    // Calculate total quiz time based on difficulty and question count
    int calculateQuizTime(const Quiz& quiz);

    void generateHTML(const Quiz& quiz,
                      const std::string& directory);

    void generateCSS(const std::string& directory);

    void generateJS(const Quiz& quiz,
                    const std::string& directory);
};

#endif
