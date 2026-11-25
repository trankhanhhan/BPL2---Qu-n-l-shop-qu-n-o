
#ifndef CUSTOMER_MANAGER_H
#define CUSTOMER_MANAGER_H

#include <string>
#include "../models/Customers.h"
#include "../structures/double_linked_list.h"

class CustomerManager {
private:
    DoublyLinkedList<Customer> customers;
    int nextNumber = 1;

    Customer* findMutable(const std::string& id);

public:
    bool createCustomer(
        const std::string& name,
        const std::string& phone,
        const std::string& address,
        std::string& newID
    );

    bool addExisting(const Customer& customer);

    const Customer* findByID(
        const std::string& id) const;

    bool updateCustomer(
        const std::string& id,
        const std::string& name,
        const std::string& phone,
        const std::string& address
    );

    bool updateLoyaltyPoints(
        const std::string& id, int points);

    bool deleteCustomer(const std::string& id);
    bool restoreCustomer(const std::string& id);

    const DoublyLinkedList<Customer>& getAll() const;
};

#endif
