#include "Question.h"

Question::Question(int id, const string& text)
    : questionId(id), questionText(text) {
}

int Question::getQuestionId() const {
    return questionId;
}

string Question::getQuestionText() const {
    return questionText;
}