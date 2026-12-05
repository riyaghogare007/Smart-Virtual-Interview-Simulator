#include "Admin.h"

Admin::Admin(
    int id,
    const std::string& name,
    const std::string& email,
    const std::string& phone
)
    : User(name, email, phone, ""), adminId(id) {
}

int Admin::getAdminId() const {
    return adminId;
}