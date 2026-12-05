#include "Interview.h"
#include <utility>

Interview::Interview(int candidateId, const std::string& subject)
    : candidateId(candidateId), subject(subject) {
}

void Interview::addQuestion(std::unique_ptr<Question> question) {
    if (question != nullptr) {
        questions.push_back(std::move(question));
    }
}

const std::vector<std::unique_ptr<Question>>& Interview::getQuestions() const {
    return questions;
}

std::string Interview::getSubject() const {
    return subject;
}

int Interview::getCandidateId() const {
    return candidateId;
}

int Interview::getQuestionCount() const {
    return static_cast<int>(questions.size());
}