#include "TheoryQuestion.h"

TheoryQuestion::TheoryQuestion(int id, const string& text)
    : Question(id, text) {
}

string TheoryQuestion::getQuestionType() const {
    return "Theory";
}