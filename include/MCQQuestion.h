#ifndef MCQQUESTION_H
#define MCQQUESTION_H

#include "Question.h"
#include <string>

using namespace std;

class MCQQuestion : public Question {
private:
    string optionA;
    string optionB;
    string optionC;
    string optionD;
    string correctAnswer;

public:
    MCQQuestion(
        int id,
        const string& text,
        const string& a,
        const string& b,
        const string& c,
        const string& d,
        const string& answer
    );

    // Getters for MCQ options
    string getOptionA() const;
    string getOptionB() const;
    string getOptionC() const;
    string getOptionD() const;

    // Question type
    string getQuestionType() const override;

    // Check candidate's answer
    bool checkAnswer(const string& answer) const;
};

#endif