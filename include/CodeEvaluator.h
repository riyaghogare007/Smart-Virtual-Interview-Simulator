#ifndef CODEEVALUATOR_H
#define CODEEVALUATOR_H

#include <string>

class CodeEvaluator {
public:
    std::string evaluateCode(
        const std::string& code,
        const std::string& language,
        const std::string& question
    );
};

#endif