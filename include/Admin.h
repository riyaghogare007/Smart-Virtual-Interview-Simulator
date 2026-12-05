#ifndef ADMIN_H
#define ADMIN_H

#include "User.h"
#include <string>

class Admin : public User {
private:
    int adminId;

public:
    Admin(
        int id,
        const std::string& name,
        const std::string& email,
        const std::string& phone
    );

    int getAdminId() const;
};

#endif