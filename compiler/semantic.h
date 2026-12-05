#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"
#include <string>
#include <vector>

class SemanticAnalyzer {

public:

    std::vector<std::string> analyze(const Quiz& quiz);

private:

    bool isBlank(const std::string& text);

    bool isValidDifficulty(const std::string& difficulty);

    std::string normalizeOption(const std::string& text);
};

#endif
