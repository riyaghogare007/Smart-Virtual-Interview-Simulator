#include "Candidate.h"

Candidate::Candidate(
    int id,
    const std::string& name,
    const std::string& email,
    const std::string& phone
)
    : User(name, email, phone, ""), candidateId(id) {
}

int Candidate::getCandidateId() const {
    return candidateId;
}
