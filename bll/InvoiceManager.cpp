#include "InvoiceManager.h"
#include <stdexcept>

InvoiceReceipt* InvoiceManager::find(const string& id) {
    return data.invoices.findIf([&](const InvoiceReceipt& r) { return r.getID() == id; });
}

bool InvoiceManager::create(const string& id, const string& date, const string& customer, const string& employee) {
    if (id.empty() || find(id) || !data.customers.findIf([&](const Customer& c) {
        return c.getID() == customer && c.getStatus();
    }) || !data.employees.findIf([&](const Employees& e) {
        return e.getID() == employee && e.getStatus();
    })) return false;
    data.invoices.pushBack(InvoiceReceipt(id, date, customer, employee));
    return true;
}

bool InvoiceManager::fits(const InvoiceReceipt& invoice, const string& variant, int count, const string& replacing) const {
    if (invoice.getStatus() != InvoiceStatus::Draft || count <= 0 || !data.variants.isVariantAvailable(variant)) return false;
    int available = data.variants.findByID(variant)->getStockQuantity();
    invoice.getDetails().forEach([&](const InvoiceDetail& line) {
        if (line.getVariantID() == variant && line.getInvoice_detailID() != replacing && available >= 0)
            available -= line.getQuantity();
    });
    return count <= available;
}

bool InvoiceManager::addLine(const string& invoice, const string& variant, int count, string& detail) {
    auto receipt = find(invoice);
    if (!receipt || !fits(*receipt, variant, count, "")) return false;
    auto product = data.products.findByID(data.variants.findByID(variant)->getProductID());
    string next = data.nextInvoiceDetailID();
    if (next.empty()) return false;
    try {
        if (!receipt->addDetail(InvoiceDetail(next, invoice, variant, count, product->getSalePrice()))) return false;
    } catch (const std::invalid_argument&) { return false; }
    detail.swap(next);
    return true;
}

bool InvoiceManager::editLine(const string& invoice, const string& detail, int count) {
    auto receipt = find(invoice);
    if (!receipt) return false;
    auto line = receipt->getDetails().findIf([&](const InvoiceDetail& d) { return d.getInvoice_detailID() == detail; });
    return line && fits(*receipt, line->getVariantID(), count, detail) && receipt->editDetail(detail, count);
}
bool InvoiceManager::removeLine(const string& invoice, const string& detail) {
    auto receipt = find(invoice);
    return receipt && receipt->removeDetail(detail);
}
bool InvoiceManager::complete(const string& id, bool lockImports) {
    auto r = find(id);
    if (!r || r->getStatus() != InvoiceStatus::Draft || !data.customers.findIf([&](const Customer& c) {
        return c.getID() == r->getCustomerID() && c.getStatus();
    })) return false;
    auto matches = lockImports ? data.imports.matchingConfirmed(r->getDetails()) : DoublyLinkedList<ImportReceipt*>{};
    if (!data.variants.applyDocument(r->getDetails(), StockOperation::Sell)) return false;
    r->complete();
    matches.forEach([](ImportReceipt* receipt) { receipt->lockConfirmed(); });
    return true;
}
bool InvoiceManager::cancel(const string& id) {
    auto r = find(id);
    if (!r) return false;
    if (r->getStatus() == InvoiceStatus::Draft) return r->cancel();
    return r->getStatus() == InvoiceStatus::Completed &&
           data.variants.applyDocument(r->getDetails(), StockOperation::CancelSale) && r->voidCompleted();
}
