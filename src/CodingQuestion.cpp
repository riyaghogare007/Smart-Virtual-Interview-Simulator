#include "CodingQuestion.h"

CodingQuestion::CodingQuestion(
    int id,
    const string& text,
    const string& language,
    const string& difficulty
)
    : Question(id, text),
      programmingLanguage(language),
      difficulty(difficulty) {
}

string CodingQuestion::getQuestionType() const {
    return "Coding";
}

string CodingQuestion::getProgrammingLanguage() const {
    return programmingLanguage;
}

string CodingQuestion::getDifficulty() const {
    return difficulty;
}