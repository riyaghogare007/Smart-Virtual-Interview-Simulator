
#ifndef REGISTRATION_H
#define REGISTRATION_H

#include "httplib.h"

// Candidate registration
void registerCandidate(
    const httplib::Request& req,
    httplib::Response& res
);

// Candidate login
void loginCandidate(
    const httplib::Request& req,
    httplib::Response& res
);

// Candidate authentication
bool isCandidateAuthenticated(
    const httplib::Request& req
);

// Candidate logout
void logoutCandidate(
    const httplib::Request& req,
    httplib::Response& res
);

// Get authenticated candidate ID
int getAuthenticatedCandidateId(
    const httplib::Request& req
);

// Admin registration
void registerAdmin(
    const httplib::Request& req,
    httplib::Response& res
);

// Admin login
void loginAdmin(
    const httplib::Request& req,
    httplib::Response& res
);
// Admin password reset
void resetAdminPassword(
    const httplib::Request& req,
    httplib::Response& res
);

// Admin authentication
bool isAdminAuthenticated(
    const httplib::Request& req
);

// Admin logout
void logoutAdmin(
    const httplib::Request& req,
    httplib::Response& res
);

// Get authenticated admin ID
int getAuthenticatedAdminId(
    const httplib::Request& req
);

#endif
