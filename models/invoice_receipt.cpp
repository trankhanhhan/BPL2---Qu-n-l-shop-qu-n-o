
#include "invoice_receipt.h"
#include <cmath>

// Constructor mac dinh
InvoiceReceipt::InvoiceReceipt() {
    invoiceID = "";
    invoiceDate = "";
    customerID = "";
    employeeID = "";
    totalAmount = 0.0;
}

// Constructor co tham so
InvoiceReceipt::InvoiceReceipt(
    const string& invoiceID,
    const string& invoiceDate,
    const string& customerID,
    const string& employeeID
) {
    this->invoiceID = invoiceID;
    this->invoiceDate = invoiceDate;
    this->customerID = customerID;
    this->employeeID = employeeID;
    totalAmount = 0.0;
}

// Getter
string InvoiceReceipt::getID() const {
    return invoiceID;
}

string InvoiceReceipt::getInvoiceDate() const {
    return invoiceDate;
}

string InvoiceReceipt::getCustomerID() const {
    return customerID;
}

string InvoiceReceipt::getEmployeeID() const {
    return employeeID;
}

double InvoiceReceipt::getTotalAmount() const {
    return totalAmount;
}

// Setter
void InvoiceReceipt::setInvoiceDate(const string& invoiceDate) {
    this->invoiceDate = invoiceDate;
}

void InvoiceReceipt::setCustomerID(const string& customerID) {
    this->customerID = customerID;
}

void InvoiceReceipt::setEmployeeID(const string& employeeID) {
    this->employeeID = employeeID;
}

void InvoiceReceipt::setTotalAmount(double totalAmount) {
    if (std::isfinite(totalAmount) && totalAmount >= 0) {
        this->totalAmount = totalAmount;
    }
}
