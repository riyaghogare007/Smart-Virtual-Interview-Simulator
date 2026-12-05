#ifndef INTERVIEW_H
#define INTERVIEW_H

#include "Question.h"
#include <vector>
#include <memory>
#include <string>

class Interview {
private:
    std::vector<std::unique_ptr<Question>> questions;
    std::string subject;
    int candidateId;

public:
    Interview(int candidateId, const std::string& subject);

    void addQuestion(std::unique_ptr<Question> question);

    const std::vector<std::unique_ptr<Question>>& getQuestions() const;

    std::string getSubject() const;
    int getCandidateId() const;

    int getQuestionCount() const;
};

#endif