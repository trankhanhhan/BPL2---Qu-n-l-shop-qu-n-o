#pragma once
#include "PeopleManager.h"
#include "../structures/HashTable.h"
#include "Permission.h"
#include <optional>

class AuthManager {
public:
    void bind(FileHandler::Data* source);
    void rebuild();
    bool login(const string& username, const string& password);
    void logout();
    bool isLoggedIn() const;
    bool isAdmin() const;
    bool hasPermission(Permission permission) const;
    string getCurrentEmployeeID() const { return session ? session->employeeID : ""; }
    const Employees* current() const;
    bool usernameAvailable(const string& username, const string& owner = {}) const;
private:
    FileHandler::Data* data = nullptr;
    HashTable index;
    struct Session { string employeeID; };
    std::optional<Session> session;
};
