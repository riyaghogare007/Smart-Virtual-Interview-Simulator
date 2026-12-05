
#include "../include/User.h"

// Default constructor
User::User()
{
    userId = 0;
    fullName = "";
    email = "";
    phone = "";
    passwordHash = "";
}

// Parameterized constructor
User::User(
    const std::string& fullName,
    const std::string& email,
    const std::string& phone,
    const std::string& passwordHash
)
{
    this->userId = 0;
    this->fullName = fullName;
    this->email = email;
    this->phone = phone;
    this->passwordHash = passwordHash;
}

// Getter methods
int User::getUserId() const
{
    return userId;
}

std::string User::getFullName() const
{
    return fullName;
}

std::string User::getEmail() const
{
    return email;
}

std::string User::getPhone() const
{
    return phone;
}

std::string User::getPasswordHash() const
{
    return passwordHash;
}

// Setter method
void User::setUserId(int id)
{
    userId = id;
}
