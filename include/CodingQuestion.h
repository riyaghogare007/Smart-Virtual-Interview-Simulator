#ifndef CODINGQUESTION_H
#define CODINGQUESTION_H

#include "Question.h"
#include <string>
using namespace std;

class CodingQuestion : public Question {
private:
    string programmingLanguage;
    string difficulty;

public:
    CodingQuestion(
        int id,
        const string& text,
        const string& language,
        const string& difficulty
    );

    string getQuestionType() const override;

    string getProgrammingLanguage() const;
    string getDifficulty() const;
};

#endif