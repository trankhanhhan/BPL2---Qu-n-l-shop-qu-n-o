#include "invoice_detail.h"
#include <cmath>
#include <stdexcept>

namespace {
bool validPrice(double price) {
    return std::isfinite(price) && price >= 0;
}

double roundedTotal(int quantity, double price) {
    double total = quantity * price;
    // From 2^46 onward a double has spacing greater than one cent.
    if (total >= 0x1p46) return total;
    return std::round(total * 100.0) / 100.0;
}
}

InvoiceDetail::InvoiceDetail() : quantity(0), unitPrice(0), totalPrice(0) {}

InvoiceDetail::InvoiceDetail(const string& id, const string& invoice,
                             const string& variant, int count, double price)
    : invoice_detailID(id), invoiceID(invoice), variantID(variant),
      quantity(count), unitPrice(price), totalPrice(roundedTotal(count, price)) {
    if (id.empty() || invoice.empty() || variant.empty() || count <= 0 ||
        !validPrice(price) || !std::isfinite(totalPrice)) {
        throw std::invalid_argument("Invalid invoice detail");
    }
}

string InvoiceDetail::getInvoice_detailID() const { return invoice_detailID; }
string InvoiceDetail::getInvoiceID() const { return invoiceID; }
string InvoiceDetail::getVariantID() const { return variantID; }
int InvoiceDetail::getQuantity() const { return quantity; }
double InvoiceDetail::getUnitPrice() const { return unitPrice; }
double InvoiceDetail::getTotalPrice() const { return totalPrice; }

bool InvoiceDetail::setQuantity(int count) {
    double total = roundedTotal(count, unitPrice);
    if (count <= 0 || !std::isfinite(total)) return false;
    quantity = count;
    totalPrice = total;
    return true;
}

bool InvoiceDetail::setUnitPrice(double price) {
    double total = roundedTotal(quantity, price);
    if (!validPrice(price) || !std::isfinite(total)) return false;
    unitPrice = price;
    totalPrice = total;
    return true;
}
