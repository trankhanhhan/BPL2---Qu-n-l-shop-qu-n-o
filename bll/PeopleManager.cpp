#include "PeopleManager.h"
#include "ManagerUtils.h"
namespace {
bool validPerson(const string& name, const string& phone) {
    return ManagerUtils::canStore(name) && !ManagerUtils::isBlank(name) && phone.size() >= 9 && phone.size() <= 15 &&
        phone.find_first_not_of("0123456789") == string::npos;
}
bool lastAdmin(const FileHandler::Data& data, const Employees& person) {
    return person.getStatus() && person.getPosition() == "ADMIN" &&
        !data.employees.findIf([&](const Employees& e) {
            return e.getID() != person.getID() && !e.getPasswordHash().empty() && e.getStatus() && e.getPosition() == "ADMIN";
        });
}
bool validRole(const string& role) { return role == "ADMIN" || role == "EMPLOYEE"; }
}

bool CustomerManager::add(const string& name, const string& phone, const string& address, string& id) {
    if (!validPerson(name, phone) || !ManagerUtils::canStore(address)) return false;
    auto next = data.nextCustomerID();
    if (next.empty()) return false;
    data.customers.pushBack(Customer(next, name, phone, address));
    id.swap(next);
    return true;
}
bool CustomerManager::update(const string& id, const string& name, const string& phone, const string& address) {
    auto person = data.customers.findIf([&](const Customer& p) { return p.getID() == id; });
    if (!person || !person->getStatus() || !validPerson(name, phone) || !ManagerUtils::canStore(address)) return false;
    Customer changed = *person;
    changed.setName(name);
    changed.setPhone(phone);
    changed.setAddress(address);
    *person = std::move(changed);
    return true;
}
bool CustomerManager::setActive(const string& id, bool active) {
    auto person = data.customers.findIf([&](const Customer& p) { return p.getID() == id; });
    if (!person || person->getStatus() == active) return false;
    person->setStatus(active);
    return true;
}

bool EmployeeManager::add(const string& name, const string& phone, const string& role, string& id) {
    if (!(validPerson(name, phone) && validRole(role))) return false;
    auto next = data.nextEmployeeID();
    if (next.empty()) return false;
    data.employees.pushBack(Employees(next, name, phone, role));
    id.swap(next);
    return true;
}
bool EmployeeManager::update(const string& id, const string& name, const string& phone, const string& role) {
    auto person = data.employees.findIf([&](const Employees& p) { return p.getID() == id; });
    if (!person || !person->getStatus() || !(validPerson(name, phone) && validRole(role))) return false;
    if (role != "ADMIN" && lastAdmin(data, *person)) return false;
    Employees changed = *person;
    changed.setName(name);
    changed.setPhone(phone);
    changed.setPosition(role);
    *person = std::move(changed);
    return true;
}
bool EmployeeManager::setActive(const string& id, bool active) {
    auto person = data.employees.findIf([&](const Employees& p) { return p.getID() == id; });
    if (!person || person->getStatus() == active) return false;
    if (!active && lastAdmin(data, *person)) return false;
    person->setStatus(active);
    return true;
}

bool EmployeeManager::setAttendance(const string& id, int days) {
    auto employee = data.employees.findIf([&](const Employees& e) { return e.getID() == id; });
    if (!employee || !employee->getStatus() || days < 0) return false;
    employee->setAttendance(days);
    return true;
}
Employees* EmployeeManager::findByID(const string& id) {
    return data.employees.findIf([&](const Employees& e) { return e.getID() == id; });
}
