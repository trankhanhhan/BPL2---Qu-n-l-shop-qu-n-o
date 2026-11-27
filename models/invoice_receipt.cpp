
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

bool InvoiceReceipt::setTotalAmount(double totalAmount) {
    if (!details.empty() || status != InvoiceStatus::Draft) return false;
    if (std::isfinite(totalAmount) && totalAmount >= 0) {
        this->totalAmount = totalAmount;
        return true;
    }
    return false;
}

bool InvoiceReceipt::addDetail(const InvoiceDetail& detail) {
    if (status != InvoiceStatus::Draft || detail.getInvoiceID() != invoiceID ||
        detail.getQuantity() <= 0 || details.findIf([&](const InvoiceDetail& other) {
            return other.getInvoice_detailID() == detail.getInvoice_detailID();
        })) return false;
    double sum = (details.empty() ? 0.0 : totalAmount) + detail.getTotalPrice();
    if (!std::isfinite(sum)) return false;
    details.pushBack(detail);
    totalAmount = sum;
    return true;
}

bool InvoiceReceipt::complete() {
    if (status != InvoiceStatus::Draft || details.empty()) return false;
    status = InvoiceStatus::Completed;
    return true;
}

bool InvoiceReceipt::cancel() {
    if (status != InvoiceStatus::Draft) return false;
    status = InvoiceStatus::Cancelled;
    return true;
}
bool InvoiceReceipt::editDetail(const string& id, int count) {
    if (status != InvoiceStatus::Draft) return false;
    auto line = details.findIf([&](const InvoiceDetail& d) { return d.getInvoice_detailID() == id; });
    if (!line) return false;
    InvoiceDetail changed = *line;
    if (!changed.setQuantity(count)) return false;
    double sum = 0;
    details.forEach([&](const InvoiceDetail& d) { sum += (&d == line ? changed : d).getTotalPrice(); });
    if (!std::isfinite(sum)) return false;
    *line = std::move(changed);
    totalAmount = sum;
    return true;
}

bool InvoiceReceipt::removeDetail(const string& id) {
    if (status != InvoiceStatus::Draft || !details.removeIf([&](const InvoiceDetail& d) {
        return d.getInvoice_detailID() == id;
    })) return false;
    totalAmount = 0;
    details.forEach([&](const InvoiceDetail& d) { totalAmount += d.getTotalPrice(); });
    return true;
}

bool InvoiceReceipt::voidCompleted() {
    if (status != InvoiceStatus::Completed) return false;
    status = InvoiceStatus::Cancelled;
    return true;
}
