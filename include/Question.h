#ifndef QUESTION_H
#define QUESTION_H

#include <string>
using namespace std;

class Question {
protected:
    int questionId;
    string questionText;

public:
    Question(int id, const string& text);

    virtual ~Question() = default;

    int getQuestionId() const;
    string getQuestionText() const;

    virtual string getQuestionType() const = 0;
};

#endif