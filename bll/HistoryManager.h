
#ifndef HISTORY_MANAGER_H
#define HISTORY_MANAGER_H

#include <string>
#include "../models/transaction_history.h"
#include "../structures/double_linked_list.h"

class HistoryManager {
private:
    DoublyLinkedList<TransactionHistory> histories;
    int nextNumber = 1;

public:
    bool addHistory(
        const std::string& documentID,
        const std::string& employeeID,
        TransactionType type,
        TransactionAction action,
        const std::string& timestamp,
        std::string& newID
    );

    bool addExisting(const TransactionHistory& history);

    const TransactionHistory* findByID(
        const std::string& id) const;

    DoublyLinkedList<TransactionHistory> findByDocument(
        const std::string& documentID) const;

    DoublyLinkedList<TransactionHistory> findByEmployee(
        const std::string& employeeID) const;

    DoublyLinkedList<TransactionHistory> findByType(
        TransactionType type) const;

    DoublyLinkedList<TransactionHistory> findByAction(
        TransactionAction action) const;

    const DoublyLinkedList<TransactionHistory>&
    getAll() const;
};

#endif
