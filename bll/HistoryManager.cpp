
#include "HistoryManager.h"
#include "IDGenerator.h"
#include "ManagerUtils.h"
#include <climits>

const TransactionHistory* HistoryManager::findByID(
    const std::string& id) const {

    return histories.findIf(
        [&](const TransactionHistory& h) {
            return h.getID() == id;
        });
}

bool HistoryManager::addExisting(
    const TransactionHistory& history) {

    if (ManagerUtils::isBlank(history.getID()) ||
        ManagerUtils::isBlank(history.getDocumentID()) ||
        ManagerUtils::isBlank(history.getEmployeeID()) ||
        ManagerUtils::isBlank(history.getTimestamp()) ||
        findByID(history.getID()))
        return false;

    int n = ManagerUtils::sequenceOf(
        history.getID(), "LS");

    if (n == INT_MAX) return false;

    histories.pushBack(history);

    if (n >= nextNumber) nextNumber = n + 1;
    return true;
}

bool HistoryManager::addHistory(
    const std::string& documentID,
    const std::string& employeeID,
    TransactionType type,
    TransactionAction action,
    const std::string& timestamp,
    std::string& newID) {

    if (ManagerUtils::isBlank(documentID) ||
        ManagerUtils::isBlank(employeeID) ||
        ManagerUtils::isBlank(timestamp) ||
        nextNumber == INT_MAX)
        return false;

    std::string id =
        IDGenerator::generate("LS", nextNumber);

    TransactionHistory history(
        id, documentID, employeeID,
        type, action, timestamp);

    if (!addExisting(history)) return false;

    newID = id;
    return true;
}

DoublyLinkedList<TransactionHistory>
HistoryManager::findByDocument(
    const std::string& documentID) const {

    DoublyLinkedList<TransactionHistory> result;

    histories.forEach([&](const TransactionHistory& h) {
        if (h.getDocumentID() == documentID)
            result.pushBack(h);
    });

    return result;
}

DoublyLinkedList<TransactionHistory>
HistoryManager::findByEmployee(
    const std::string& employeeID) const {

    DoublyLinkedList<TransactionHistory> result;

    histories.forEach([&](const TransactionHistory& h) {
        if (h.getEmployeeID() == employeeID)
            result.pushBack(h);
    });

    return result;
}

DoublyLinkedList<TransactionHistory>
HistoryManager::findByType(
    TransactionType type) const {

    DoublyLinkedList<TransactionHistory> result;

    histories.forEach([&](const TransactionHistory& h) {
        if (h.getType() == type)
            result.pushBack(h);
    });

    return result;
}

DoublyLinkedList<TransactionHistory>
HistoryManager::findByAction(
    TransactionAction action) const {

    DoublyLinkedList<TransactionHistory> result;

    histories.forEach([&](const TransactionHistory& h) {
        if (h.getAction() == action)
            result.pushBack(h);
    });

    return result;
}

const DoublyLinkedList<TransactionHistory>&
HistoryManager::getAll() const {
    return histories;
}
