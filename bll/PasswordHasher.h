#pragma once
#include <string>

namespace PasswordHasher {
    std::string hashPassword(const std::string& password);
    bool verifyPassword(const std::string& password, const std::string& stored);
    bool validFormat(const std::string& stored);
}
