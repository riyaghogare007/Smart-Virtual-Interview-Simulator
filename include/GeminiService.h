
#ifndef GEMINI_SERVICE_H
#define GEMINI_SERVICE_H

#include <string>
#include <vector>

struct InterviewAnswer
{
    std::string question;
    std::string answer;
};

std::string generateGeminiFeedback(
    const std::string& question,
    const std::string& answer
);

std::vector<std::string> generateGeminiBatchFeedback(
    const std::vector<InterviewAnswer>& answers
);

#endif
