#include "MCQQuestion.h"

MCQQuestion::MCQQuestion(
    int id,
    const string& text,
    const string& a,
    const string& b,
    const string& c,
    const string& d,
    const string& answer
)
    : Question(id, text),
      optionA(a),
      optionB(b),
      optionC(c),
      optionD(d),
      correctAnswer(answer) {
}

// Return option A
string MCQQuestion::getOptionA() const {
    return optionA;
}

// Return option B
string MCQQuestion::getOptionB() const {
    return optionB;
}

// Return option C
string MCQQuestion::getOptionC() const {
    return optionC;
}

// Return option D
string MCQQuestion::getOptionD() const {
    return optionD;
}

// Return question type
string MCQQuestion::getQuestionType() const {
    return "MCQ";
}

// Check submitted answer
bool MCQQuestion::checkAnswer(const string& answer) const {
    return answer == correctAnswer;
}