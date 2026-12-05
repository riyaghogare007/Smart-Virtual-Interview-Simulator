#ifndef THEORYQUESTION_H
#define THEORYQUESTION_H

#include "Question.h"
#include <string>
using namespace std;

class TheoryQuestion : public Question {
public:
    TheoryQuestion(int id, const string& text);

    string getQuestionType() const override;
};

#endif