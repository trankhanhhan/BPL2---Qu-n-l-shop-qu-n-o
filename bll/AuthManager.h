#pragma once
#include "PeopleManager.h"
#include "../structures/HashTable.h"

class AuthManager {
public:
    void bind(FileHandler::Data* source);
    void rebuild();
    bool login(const string& username, const string& password);
    void logout();
    bool isLoggedIn() const;
    bool isAdmin() const;
    const string& getCurrentEmployeeID() const { return currentID; }
    const Employees* current() const;
    bool changePassword(const string& oldPassword, const string& newPassword);
    bool resetPassword(const string& id, const string& newPassword);
    bool usernameAvailable(const string& username, const string& owner = {}) const;
private:
    FileHandler::Data* data = nullptr;
    HashTable index;
    string currentID;
};
