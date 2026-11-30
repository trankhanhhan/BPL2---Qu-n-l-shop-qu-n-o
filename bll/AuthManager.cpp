#include "AuthManager.h"
#include "PasswordHasher.h"
#include "ManagerUtils.h"

void AuthManager::bind(FileHandler::Data* source) {
    logout();
    data = source;
    rebuild();
}
void AuthManager::rebuild() {
    index.clear();
    if (data) data->employees.forEach([&](const Employees& e) {
        index.insert(e.getUsername(), e.getID());
    });
}
bool AuthManager::usernameAvailable(const string& username, const string& owner) const {
    if (ManagerUtils::isBlank(username) || !ManagerUtils::canStore(username)) return false;
    auto entry = index.search(username);
    return !entry || entry->employeeID == owner;
}
bool AuthManager::login(const string& username, const string& password) {
    logout();
    auto entry = index.search(username);
    if (!data || !entry) return false;
    auto employee = EmployeeManager(*data).findByID(entry->employeeID);
    if (!employee || !employee->getStatus() ||
        !PasswordHasher::verifyPassword(password, employee->getPasswordHash())) return false;
    session = Session{employee->getID()};
    return true;
}
void AuthManager::logout() { session.reset(); }

const Employees* AuthManager::current() const {
    if (!data || !session) return nullptr;
    auto employee = EmployeeManager(*data).findByID(session->employeeID);
    return employee && employee->getStatus() ? employee : nullptr;
}
bool AuthManager::isLoggedIn() const { return current() != nullptr; }
bool AuthManager::isAdmin() const {
    auto employee = current();
    return employee && employee->getPosition() == "ADMIN";
}
bool AuthManager::hasPermission(Permission permission) const {
    auto employee = current();
    if (!employee) return false;
    auto role = employee->getPosition() == "ADMIN" ? Role::Admin : Role::Employee;
    return roleHasPermission(role, permission);
}
