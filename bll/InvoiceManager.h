#pragma once
#include "../filehandler/FileHandler.h"

class InvoiceManager {
public:
    explicit InvoiceManager(FileHandler::Data& source) : data(source) {}
    bool create(const string& id, const string& date, const string& customer, const string& employee);
    bool addLine(const string& invoice, const string& variant, int count, string& detail);
    bool editLine(const string& invoice, const string& detail, int count);
    bool removeLine(const string& invoice, const string& detail);
    bool complete(const string& id, bool lockImports = true);
    bool cancel(const string& id);
private:
    FileHandler::Data& data;
    InvoiceReceipt* find(const string& id);
    bool fits(const InvoiceReceipt& invoice, const string& variant, int count, const string& replacing) const;
};
