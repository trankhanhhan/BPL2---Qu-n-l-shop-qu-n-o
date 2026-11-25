
#include "invoice_receipt.h"
#include <limits>

using namespace std;

// ================= CONSTRUCTOR =================

InvoiceReceipt::InvoiceReceipt()
    : invoiceID(""),
      invoiceDate(""),
      customerID(""),
      employeeID(""),
      status(InvoiceStatus::Draft) {
}

InvoiceReceipt::InvoiceReceipt(
    const string& invoiceID,
    const string& invoiceDate,
    const string& customerID,
    const string& employeeID
)
    : invoiceID(invoiceID),
      invoiceDate(invoiceDate),
      customerID(customerID),
      employeeID(employeeID),
      status(InvoiceStatus::Draft) {
}

// ================= GETTER =================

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

long long InvoiceReceipt::getTotalAmount() const {
    return calculateTotal();
}

InvoiceStatus InvoiceReceipt::getStatus() const {
    return status;
}

const DoublyLinkedList<InvoiceDetail>&
InvoiceReceipt::getDetails() const {
    return details;
}

// ================= SETTER =================

void InvoiceReceipt::setInvoiceDate(
    const string& invoiceDate) {

    if (status != InvoiceStatus::Draft)
        return;

    this->invoiceDate = invoiceDate;
}

void InvoiceReceipt::setCustomerID(
    const string& customerID) {

    if (status != InvoiceStatus::Draft)
        return;

    this->customerID = customerID;
}

void InvoiceReceipt::setEmployeeID(
    const string& employeeID) {

    if (status != InvoiceStatus::Draft)
        return;

    this->employeeID = employeeID;
}

// ================= DETAIL =================

// Them chi tiet hoa don
bool InvoiceReceipt::addDetail(
    const InvoiceDetail& detail) {

    if (status != InvoiceStatus::Draft)
        return false;

    if (invoiceID.empty())
        return false;

    // Kiem tra thong tin chi tiet
    if (detail.getInvoice_detailID().empty() ||
        detail.getInvoiceID() != invoiceID ||
        detail.getVariantID().empty() ||
        detail.getQuantity() <= 0 ||
        detail.getUnitPrice() < 0 ||
        detail.calculateTotal() < 0) {

        return false;
    }

    // Kiem tra trung ID chi tiet
    if (findDetail(detail.getInvoice_detailID())
        != nullptr) {

        return false;
    }

    // Kiem tra trung bien the
    if (details.findIf(
        [&](const InvoiceDetail& existing) {
            return existing.getVariantID()
                == detail.getVariantID();
        }) != nullptr) {

        return false;
    }

    // Kiem tra tran so
    long long currentTotal = calculateTotal();
    long long detailTotal = detail.calculateTotal();

    if (currentTotal < 0 ||
        detailTotal < 0 ||
        detailTotal >
        numeric_limits<long long>::max() - currentTotal) {

        return false;
    }

    details.pushBack(detail);
    return true;
}

// Xoa chi tiet hoa don
bool InvoiceReceipt::removeDetail(
    const string& detailID) {

    if (status != InvoiceStatus::Draft)
        return false;

    return details.removeIf(
        [&](const InvoiceDetail& detail) {
            return detail.getID() == detailID;
        });
}

// Tim chi tiet hoa don
const InvoiceDetail* InvoiceReceipt::findDetail(
    const string& detailID) const {

    return details.findIf(
        [&](const InvoiceDetail& detail) {
            return detail.getID() == detailID;
        });
}

// ================= CALCULATE =================

long long InvoiceReceipt::calculateTotal() const {

    long long total = 0;

    details.forEach(
        [&](const InvoiceDetail& detail) {
            total += detail.calculateTotal();
        });

    return total;
}

// ================= STATUS =================

// Hoan tat hoa don
bool InvoiceReceipt::complete() {

    if (status != InvoiceStatus::Draft)
        return false;

    if (invoiceID.empty() ||
        invoiceDate.empty() ||
        employeeID.empty() ||
        details.empty()) {

        return false;
    }

    if (calculateTotal() < 0)
        return false;

    status = InvoiceStatus::Completed;
    return true;
}

// Huy hoa don
bool InvoiceReceipt::cancel() {

    if (status != InvoiceStatus::Completed)
        return false;

    status = InvoiceStatus::Cancelled;
    return true;
}
