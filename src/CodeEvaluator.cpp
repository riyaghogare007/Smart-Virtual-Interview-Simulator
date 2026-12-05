#include "CodeEvaluator.h"
#include "GeminiService.h"

#include <stdexcept>
#include <string>

std::string CodeEvaluator::evaluateCode(
    const std::string& code,
    const std::string& language,
    const std::string& question
) {
    // Validate submitted code
    if (code.empty()) {
        throw std::invalid_argument(
            "Code cannot be empty."
        );
    }

    // Validate programming language
    if (language != "C++" &&
        language != "Java" &&
        language != "Python") {

        throw std::invalid_argument(
            "Unsupported programming language."
        );
    }

    // Prepare evaluation question
    std::string evaluationQuestion =
        "Act as a programming interview coach.\n"
        "Evaluate the candidate's coding solution.\n"
        "Programming language: " + language + "\n"
        "Question: " + question + "\n"
        "Review the following aspects:\n"
        "1. Correctness of the solution.\n"
        "2. Logic and problem-solving approach.\n"
        "3. Code readability.\n"
        "4. Time complexity.\n"
        "5. Space complexity.\n"
        "Provide constructive feedback in simple language.\n"
        "Do not execute the code or make a hiring decision.";

    // Generate feedback using existing Gemini service
    return generateGeminiFeedback(
        evaluationQuestion,
        code
    );
}