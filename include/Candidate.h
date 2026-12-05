#ifndef CANDIDATE_H
#define CANDIDATE_H

#include "User.h"
#include <string>

class Candidate : public User {
private:
    int candidateId;

public:
    Candidate(
        int id,
        const std::string& name,
        const std::string& email,
        const std::string& phone
    );

    int getCandidateId() const;
};

#endif