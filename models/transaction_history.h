
#ifndef TRANSACTION_HISTORY_H
#define TRANSACTION_HISTORY_H

#include <string>
using namespace std;

enum class TransactionType {
    Import,
    Export
};

enum class TransactionAction {
    Created,
    Completed,
    Cancelled
};

class TransactionHistory {
    private:
        string historyID;
        string documentID;
        string employeeID;
        TransactionType type;
        TransactionAction action;
        string timestamp;
    public:
        TransactionHistory();
        TransactionHistory(
            const string& historyID,
            const string& documentID,
            const string& employeeID,
            TransactionType type,
            TransactionAction action,
            const string& timestamp
        );
        // Getter
        string getID() const;
        string getDocumentID() const;
        string getEmployeeID() const;
        TransactionType getType() const;
        TransactionAction getAction() const;
        string getTimestamp() const;
};

#endif
