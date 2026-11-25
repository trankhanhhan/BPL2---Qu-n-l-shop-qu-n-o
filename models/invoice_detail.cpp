
#include "invoice_detail.h"
#include <climits>
#include <stdexcept>

// ================= CONSTRUCTOR =================

InvoiceDetail::InvoiceDetail()
    : invoice_detailID(""),
      invoiceID(""),
      variantID(""),
      quantity(0),
      unitPrice(0) {
}

InvoiceDetail::InvoiceDetail(
    const string& invoice_detailID,
    const string& invoiceID,
    const string& variantID,
    int quantity,
    long long unitPrice
)
    : invoice_detailID(invoice_detailID),
      invoiceID(invoiceID),
      variantID(variantID),
      quantity(0),
      unitPrice(0) {

    if (invoice_detailID.empty() ||
        invoiceID.empty() ||
        variantID.empty() ||
        quantity <= 0 ||
        unitPrice < 0 ||
        unitPrice > LLONG_MAX / quantity) {

        throw invalid_argument("Invalid invoice detail");
    }

    this->quantity = quantity;
    this->unitPrice = unitPrice;
}

// ================= GETTER =================

string InvoiceDetail::getID() const {
    return invoice_detailID;
}

string InvoiceDetail::getInvoice_detailID() const {
    return getID();
}

string InvoiceDetail::getInvoiceID() const {
    return invoiceID;
}

string InvoiceDetail::getVariantID() const {
    return variantID;
}

int InvoiceDetail::getQuantity() const {
    return quantity;
}

long long InvoiceDetail::getUnitPrice() const {
    return unitPrice;
}

long long InvoiceDetail::getTotalPrice() const {
    return calculateTotal();
}

// ================= SETTER =================

bool InvoiceDetail::setQuantity(int newQuantity) {

    if (newQuantity <= 0)
        return false;

    if (unitPrice > 0 &&
        newQuantity > LLONG_MAX / unitPrice)
        return false;

    quantity = newQuantity;
    return true;
}

bool InvoiceDetail::setUnitPrice(long long newUnitPrice) {

    if (newUnitPrice < 0)
        return false;

    if (quantity > 0 &&
        newUnitPrice > LLONG_MAX / quantity)
        return false;

    unitPrice = newUnitPrice;
    return true;
}

// ================= CALCULATE =================

long long InvoiceDetail::calculateTotal() const {
    return quantity * unitPrice;
}
