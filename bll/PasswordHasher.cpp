#include "PasswordHasher.h"
#include <cstdint>
#include <iomanip>
#include <random>
#include <sstream>

namespace {
// FNV-1a 64 bit de minh hoa bai hoc. Ham nay qua nhanh cho mat khau thuc te.
std::string digest(const std::string& salt, const std::string& password) {
    std::uint64_t hash = 14695981039346656037ULL;
    for (unsigned char c : salt + password) {
        hash ^= c;
        hash *= 1099511628211ULL;
    }
    std::ostringstream out;
    out << std::hex << std::setw(16) << std::setfill('0') << hash;
    return out.str();
}
}
std::string PasswordHasher::hashPassword(const std::string& password) {
    if (password.empty()) return {};
    std::random_device random;
    std::uniform_int_distribution<int> digit(0, 15);
    std::string salt;
    for (int i = 0; i < 32; ++i) salt += "0123456789abcdef"[digit(random)];
    return salt + "$" + digest(salt, password);
}
bool PasswordHasher::validFormat(const std::string& stored) {
    return stored.size() == 49 && stored[32] == '$' &&
        stored.substr(0, 32).find_first_not_of("0123456789abcdef") == std::string::npos &&
        stored.substr(33).find_first_not_of("0123456789abcdef") == std::string::npos;
}
bool PasswordHasher::verifyPassword(const std::string& password, const std::string& stored) {
    return !password.empty() && validFormat(stored) &&
        digest(stored.substr(0, 32), password) == stored.substr(33);
}
