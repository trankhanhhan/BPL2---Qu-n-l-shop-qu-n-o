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
    currentID = employee->getID();
    return true;
}
void AuthManager::logout() { currentID.clear(); }

const Employees* AuthManager::current() const {
    if (!data || currentID.empty()) return nullptr;
    auto employee = EmployeeManager(*data).findByID(currentID);
    return employee && employee->getStatus() ? employee : nullptr;
}
bool AuthManager::isLoggedIn() const { return current() != nullptr; }
bool AuthManager::isAdmin() const {
    auto employee = current();
    return employee && employee->getPosition() == "ADMIN";
}
bool AuthManager::changePassword(const string& oldPassword, const string& newPassword) {
    if (!isLoggedIn() || newPassword.empty()) return false;
    auto employee = EmployeeManager(*data).findByID(currentID);
    if (!PasswordHasher::verifyPassword(oldPassword, employee->getPasswordHash())) return false;
    employee->setPasswordHash(PasswordHasher::hashPassword(newPassword));
    return true;
}
bool AuthManager::resetPassword(const string& id, const string& newPassword) {
    if (!isAdmin() || newPassword.empty()) return false;
    auto employee = EmployeeManager(*data).findByID(id);
    if (!employee) return false;
    employee->setPasswordHash(PasswordHasher::hashPassword(newPassword));
    return true;
}
