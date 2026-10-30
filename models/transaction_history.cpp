#include "transaction_history.h"

TransactionHistory::TransactionHistory()
    : historyID(""),
    documentID(""),
    employeeID(""),
    type(TransactionType::Import),
    action(TransactionAction::Created),
    timestamp("") {}

TransactionHistory::TransactionHistory(
    const string& historyID,
    const string& documentID,
    const string& employeeID,
    TransactionType type,
    TransactionAction action,
    const string& timestamp)
    : historyID(historyID),
    documentID(documentID),
    employeeID(employeeID),
    type(type),
    action(action),
    timestamp(timestamp) {}

// Getter
string TransactionHistory::getID() const {
    return historyID;
}

string TransactionHistory::getDocumentID() const {
    return documentID;
}

string TransactionHistory::getEmployeeID() const {
    return employeeID;
}

TransactionType TransactionHistory::getType() const {
    return type;
}

TransactionAction TransactionHistory::getAction() const {
    return action;
}

string TransactionHistory::getTimestamp() const {
    return timestamp;
}
