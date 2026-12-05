
#ifndef USER_H
#define USER_H

#include <string>

class User
{
private:
    int userId;
    std::string fullName;
    std::string email;
    std::string phone;
    std::string passwordHash;

public:
    User();

    User(
        const std::string& fullName,
        const std::string& email,
        const std::string& phone,
        const std::string& passwordHash
    );

    int getUserId() const;
    std::string getFullName() const;
    std::string getEmail() const;
    std::string getPhone() const;
    std::string getPasswordHash() const;

    void setUserId(int id);
};

#endif
