
#include "CustomerManager.h"
#include "IDGenerator.h"
#include "ManagerUtils.h"
#include <climits>

Customer* CustomerManager::findMutable(
    const std::string& id) {
    return customers.findIf(
        [&](const Customer& c) {
            return c.getID() == id;
        });
}

const Customer* CustomerManager::findByID(
    const std::string& id) const {
    return customers.findIf(
        [&](const Customer& c) {
            return c.getID() == id;
        });
}

bool CustomerManager::addExisting(
    const Customer& customer) {

    if (ManagerUtils::isBlank(customer.getID()) ||
        ManagerUtils::isBlank(customer.getName()) ||
        ManagerUtils::isBlank(customer.getPhone()) ||
        customer.getLoyaltyPoints() < 0 ||
        findByID(customer.getID()))
        return false;

    bool duplicate = false;
    customers.forEach([&](const Customer& c) {
        if (c.getPhone() == customer.getPhone())
            duplicate = true;
    });
    if (duplicate) return false;

    int n = ManagerUtils::sequenceOf(
        customer.getID(), "KH");
    if (n == INT_MAX) return false;

    customers.pushBack(customer);

    if (n >= nextNumber) nextNumber = n + 1;
    return true;
}

bool CustomerManager::createCustomer(
    const std::string& name,
    const std::string& phone,
    const std::string& address,
    std::string& newID) {

    if (ManagerUtils::isBlank(name) ||
        ManagerUtils::isBlank(phone) ||
        nextNumber == INT_MAX)
        return false;

    std::string id =
        IDGenerator::generate("KH", nextNumber);

    if (findByID(id)) return false;

    Customer customer(id, name, phone, address);

    if (!addExisting(customer)) return false;

    newID = id;
    return true;
}

bool CustomerManager::updateCustomer(
    const std::string& id,
    const std::string& name,
    const std::string& phone,
    const std::string& address) {

    Customer* customer = findMutable(id);

    if (!customer || !customer->getStatus() ||
        ManagerUtils::isBlank(name) ||
        ManagerUtils::isBlank(phone))
        return false;

    bool duplicate = false;
    customers.forEach([&](const Customer& c) {
        if (c.getID() != id && c.getPhone() == phone)
            duplicate = true;
    });
    if (duplicate) return false;

    customer->setName(name);
    customer->setPhone(phone);
    customer->setAddress(address);
    return true;
}

bool CustomerManager::updateLoyaltyPoints(
    const std::string& id, int points) {

    Customer* customer = findMutable(id);

    if (!customer || !customer->getStatus() ||
        points < 0)
        return false;

    customer->setLoyaltyPoints(points);
    return true;
}

bool CustomerManager::deleteCustomer(
    const std::string& id) {

    Customer* customer = findMutable(id);
    if (!customer || !customer->getStatus())
        return false;

    customer->setStatus(false);
    return true;
}

bool CustomerManager::restoreCustomer(
    const std::string& id) {

    Customer* customer = findMutable(id);
    if (!customer || customer->getStatus())
        return false;

    customer->setStatus(true);
    return true;
}

const DoublyLinkedList<Customer>&
CustomerManager::getAll() const {
    return customers;
}
