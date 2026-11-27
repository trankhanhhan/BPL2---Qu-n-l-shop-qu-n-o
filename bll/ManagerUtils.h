
#ifndef MANAGER_UTILS_H
#define MANAGER_UTILS_H

#include <string>
#include <cctype>
#include <climits>

namespace ManagerUtils {

    inline bool canStore(const std::string& value) {
        return value.find_first_of("|\r\n") == std::string::npos;
    }

    // [THEM] Kiem tra chuoi rong
    inline bool isBlank(const std::string& value) {
        for (unsigned char c : value) {
            if (!std::isspace(c)) {
                return false;
            }
        }
        return true;
    }

    // [THEM] Doc so thu tu tu ID
    inline int sequenceOf(
        const std::string& id,
        const std::string& prefix) {
        if (id.compare(0, prefix.size(), prefix) != 0 ||
            id.size() <= prefix.size()) {
            return -1;
        }
        int number = 0;
        for (std::size_t i = prefix.size();
            i < id.size(); ++i) {
            char c = id[i];
            if (c < '0' || c > '9') {
                return -1;
            }
            int digit = c - '0';
            if (number > (INT_MAX - digit) / 10) {
                return -1;
            }
            number = number * 10 + digit;
        }
        return number > 0 ? number : -1;
    }
}

#endif
