#include "ShopManager.h"


namespace {
// Moc cuoi co the la ngay, thang hoac nam ISO; bao gom toan bo moc do.
bool within(const string& date, const string& from, const string& to) {
    return (from.empty() || date >= from) && (to.empty() || date.compare(0, to.size(), to) <= 0);
}
bool exact(const string& field, const string& filter) { return filter.empty() || field == filter; }

string confirmationDate(const FileHandler::Data& data, const string& id, const string& fallback) {
    auto log = data.history.findIf([&](const TransactionHistory& h) {
        return h.getDocumentID() == id && h.getAction() == TransactionAction::Completed;
    });
    return log ? log->getTimestamp() : fallback;
}

bool contains(const string& value, const string& text) { return value.find(text) != string::npos; }
}

DoublyLinkedList<Category> ShopManager::categories(const string& text) const {
    DoublyLinkedList<Category> matches;
    if (!query(Operation::Categories)) return matches;
    data->categories.getAll().forEach([&](const Category& r) {
        if (contains(r.getID(), text) || contains(r.getName(), text)) matches.pushBack(r);
    });
    return matches;
}

DoublyLinkedList<Product> ShopManager::products(const string& text, const string& category) const {
    DoublyLinkedList<Product> matches;
    if (!query(Operation::Products)) return matches;
    data->products.getAll().forEach([&](const Product& r) {
        if (exact(r.getCategoryID(), category) &&
            (contains(r.getID(), text) || contains(r.getName(), text))) {
            matches.pushBack(r);
        }
    });
    return matches;
}

bool ShopManager::isVariantAvailable(const string& id) const {
    return query(Operation::Stock) && data->variants.isVariantAvailable(id);
}

DoublyLinkedList<Variant> ShopManager::variants(const string& product, const string& color, const string& size, const string& id) const {
    DoublyLinkedList<Variant> matches;
    if (!query(Operation::Stock)) return matches;
    data->variants.getAll().forEach([&](const Variant& r) {
        if (exact(r.getProductID(), product) &&
            exact(r.getColor(), color) &&
            exact(r.getSize(), size) &&
            exact(r.getID(), id)) matches.pushBack(r);
    });
    return matches;
}

DoublyLinkedList<Customer> ShopManager::customers(const string& text) const {
    DoublyLinkedList<Customer> matches;
    if (!query(Operation::Customers)) return matches;
    data->customers.forEach([&](const Customer& r) {
        if (contains(r.getName(), text) || contains(r.getPhone(), text) || contains(r.getID(), text)) matches.pushBack(r);
    });
    return matches;
}

DoublyLinkedList<Employees> ShopManager::employees(const string& text) const {
    DoublyLinkedList<Employees> matches;
    if (!query(Operation::Employees)) return matches;
    data->employees.forEach([&](const Employees& r) {
        if (contains(r.getName(), text) || contains(r.getPhone(), text) || contains(r.getID(), text)) {
            Employees visible = r;
            visible.setPasswordHash("");
            matches.pushBack(visible);
        }
    });
    return matches;
}

DoublyLinkedList<InvoiceReceipt> ShopManager::invoices(const string& id, const string& customer, const string& employee, const string& from, const string& to) const {
    DoublyLinkedList<InvoiceReceipt> matches;
    if (!query(Operation::Invoices, id)) return matches;
    data->invoices.forEach([&](const InvoiceReceipt& r) {
        if (exact(r.getID(), id) &&
            exact(r.getCustomerID(), customer) &&
            exact(r.getEmployeeID(), employee) &&
            within(r.getInvoiceDate(), from, to)) matches.pushBack(r);
    });
    return matches;
}

DoublyLinkedList<ImportReceipt> ShopManager::imports(const string& id, const string& employee, const string& from, const string& to) const {
    DoublyLinkedList<ImportReceipt> matches;
    if (!query(employee.empty() ? Operation::Imports : Operation::ImportsByEmployee)) return matches;
    data->imports.getAll().forEach([&](const ImportReceipt& r) {
        if (exact(r.getId(), id) &&
            within(r.getDate(), from, to) && (employee.empty() || data->history.findIf([&](const TransactionHistory& h) { return h.getDocumentID() == r.getId() && h.getEmployeeID() == employee; }))) matches.pushBack(r);
    });
    return matches;
}

DoublyLinkedList<TransactionHistory> ShopManager::history(const string& document, const string& employee, const string& from, const string& to, std::optional<TransactionAction> action, std::optional<TransactionType> type) const {
    DoublyLinkedList<TransactionHistory> matches;
    if (!query(Operation::History)) return matches;
    data->history.forEach([&](const TransactionHistory& r) {
        if ((document.empty() || document == r.getDocumentID()) && (employee.empty() || employee == r.getEmployeeID()) && (!action || *action == r.getAction()) && (!type || *type == r.getType()) &&
            within(r.getTimestamp(), from, to)) matches.pushBack(r);
    });
    return matches;
}

DoublyLinkedList<TransactionHistory> ShopManager::recentTransactions(size_t limit) const {
    auto pending = history();
    DoublyLinkedList<TransactionHistory> recent;
    while (recent.size() < limit && !pending.empty()) {
        const TransactionHistory* latest = nullptr;
        pending.forEach([&](const TransactionHistory& row) {
            if (!latest || row.getTimestamp() >= latest->getTimestamp()) latest = &row;
        });
        recent.pushBack(*latest);
        pending.removeIf([&](const TransactionHistory& row) { return &row == latest; });
    }
    return recent;
}

long double ShopManager::customerSpending(const string& id) const {
    if (!hasPermission(Permission::ReadInvoices)) return 0;
    long double total = 0;
    invoices("", id).forEach([&](const InvoiceReceipt& r) {
        if (r.getStatus() == InvoiceStatus::Completed) total += r.getTotalAmount();
    });
    return total;
}

ShopStatistics ShopManager::statistics(const string& from, const string& to, int lowThreshold) const {
    ShopStatistics stats;
    if (!query(Operation::Reports)) return stats;
    stats.categories = data->categories.getAll().size();
    stats.products = data->products.getAll().size();
    stats.variants = data->variants.getAll().size();
    stats.customers = data->customers.size();
    stats.employees = data->employees.size();
    data->variants.getAll().forEach([&](const Variant& v) {
        int stock = v.getStockQuantity();
        stats.stock += stock;
        if (!data->variants.isVariantAvailable(v.getID())) return;
        if (stock == 0) stats.outOfStock.pushBack(v);
        else if (stock <= lowThreshold) stats.lowStock.pushBack(v);
    });
    data->imports.getAll().forEach([&](const ImportReceipt& r) {
        if ((r.getStatus() == ImportStatus::Confirmed || r.getStatus() == ImportStatus::Completed) &&
            within(confirmationDate(*data, r.getId(), r.getDate()), from, to)) {
            ++stats.imports;
            stats.importCost += r.calculateTotal();
        }
    });
    DoublyLinkedList<ProductSales> sales;
    data->invoices.forEach([&](const InvoiceReceipt& r) {
        if (r.getStatus() != InvoiceStatus::Completed || !within(confirmationDate(*data, r.getID(), r.getInvoiceDate()), from, to)) return;
        ++stats.invoices;
        stats.revenue += r.getTotalAmount();
        r.getDetails().forEach([&](const InvoiceDetail& line) {
            string product = data->variants.findByID(line.getVariantID())->getProductID();
            auto entry = sales.findIf([&](const ProductSales& item) { return item.productID == product; });
            if (entry) entry->quantity += line.getQuantity();
            else sales.pushBack({product, line.getQuantity()});
            stats.sold += line.getQuantity();
        });
    });
    while (!sales.empty()) {
        const ProductSales* best = nullptr;
        sales.forEach([&](const ProductSales& item) {
            if (!best || item.quantity > best->quantity) best = &item;
        });
        stats.bestSellers.pushBack(*best);
        sales.removeIf([&](const ProductSales& item) { return &item == best; });
    }
    return stats;
}
