#pragma once
#include "../filehandler/FileHandler.h"
#include <optional>
#include "AuthManager.h"

struct ProductSales { string productID; long long quantity; };
struct ShopStatistics {
    size_t categories{}, products{}, variants{}, customers{}, employees{}, invoices{}, imports{};
    long long stock{}, sold{};
    long double revenue{}, importCost{};
    DoublyLinkedList<ProductSales> bestSellers;
    DoublyLinkedList<Variant> lowStock, outOfStock;
};

class ShopManager {
public:
    explicit ShopManager(std::filesystem::path directory);
    ShopManager(const ShopManager&) = delete;
    ShopManager& operator=(const ShopManager&) = delete;
    bool initialize();
    bool shutdown();
    bool hasAdmin() const { return accounts.adminInitialized; }
    bool needsAdminSetup() const { return initialized && !hasAdmin(); }
    bool setupAdmin(const string& name, const string& phone, const string& username,
                    const string& password, const string& confirmation);
    bool login(const string& username, const string& password);
    void logout();
    bool isLoggedIn() const { return auth.isLoggedIn(); }
    bool isAdmin() const { return auth.isAdmin(); }
    bool hasPermission(Permission permission) const { return auth.hasPermission(permission); }
    string getCurrentEmployeeID() const { return auth.getCurrentEmployeeID(); }
    string currentEmployeeName() const {
        const Employees* employee = current();
        return employee ? employee->getName() : "";
    }
    bool isVariantAvailable(const string& id) const;
    bool changePassword(const string& oldPassword, const string& newPassword);
    bool resetPassword(const string& id, const string& newPassword);
    bool renameUsername(const string& id, const string& username);
    const string& lastError() const { return error; }
    bool addCategory(const string& name, string& id);
    bool updateCategory(const string& id, const string& name);
    bool addProduct(const string& name, const string& category, const string& brand, const string& material, double cost, double price, string& id);
    bool updateProduct(const string& id, const string& name, const string& category, const string& brand, const string& material, double cost, double price);
    bool addVariant(const string& product, const string& color, const string& size, string& id);
    bool updateVariant(const string& id, const string& color, const string& size);
    bool deleteCategory(const string& id);
    bool restoreCategory(const string& id);
    bool deleteProduct(const string& id);
    bool restoreProduct(const string& id);
    bool deleteVariant(const string& id);
    bool restoreVariant(const string& id);
    bool addCustomer(const string& name, const string& phone, const string& address, string& id);
    bool updateCustomer(const string& id, const string& name, const string& phone, const string& address);
    bool setCustomerActive(const string& id, bool active);
    bool addEmployee(const string& name, const string& phone, const string& role,
                     const string& username, const string& password, string& id);
    bool updateEmployee(const string& id, const string& name, const string& phone, const string& role);
    bool setEmployeeActive(const string& id, bool active);
    bool setAttendance(const string& id, int days);
    bool addImportLine(const string& id, const string& variant, int count, double price, string& detail);
    bool editImportLine(const string& id, const string& detail, int count, double price);
    bool removeImportLine(const string& id, const string& detail);
    bool addInvoiceLine(const string& id, const string& variant, int count, string& detail);
    bool editInvoiceLine(const string& id, const string& detail, int count);
    bool removeInvoiceLine(const string& id, const string& detail);
    bool createImport(string& id);
    bool completeImport(const string& id);
    bool cancelImport(const string& id);
    bool setDraftCustomer(const string& invoice, const string& customer);
    bool createInvoice(const string& customer, string& id);
    bool completeInvoice(const string& id);
    bool cancelInvoice(const string& id);

    DoublyLinkedList<Category> categories(const string& text = {}) const;
    DoublyLinkedList<Product> products(const string& text = {}, const string& category = {}) const;
    DoublyLinkedList<Variant> variants(const string& product = {}, const string& color = {}, const string& size = {}, const string& id = {}) const;
    DoublyLinkedList<Customer> customers(const string& text = {}) const;
    DoublyLinkedList<Employees> employees(const string& text = {}) const;
    DoublyLinkedList<InvoiceReceipt> invoices(const string& id = {}, const string& customer = {}, const string& employee = {}, const string& from = {}, const string& to = {}) const;
    DoublyLinkedList<ImportReceipt> imports(const string& id = {}, const string& employee = {}, const string& from = {}, const string& to = {}) const;
    DoublyLinkedList<TransactionHistory> history(const string& document = {}, const string& employee = {}, const string& from = {}, const string& to = {}, std::optional<TransactionAction> action = {}, std::optional<TransactionType> type = {}) const;
    DoublyLinkedList<TransactionHistory> recentTransactions(size_t limit) const;
    ShopStatistics statistics(const string& from = {}, const string& to = {}, int lowThreshold = 5) const;
    long double customerSpending(const string& id) const;
private:
    FileHandler files;
    using Operation = FileHandler::Operation;
    mutable FileHandler::Data accounts;
    mutable std::unique_ptr<FileHandler::Data> data;
    mutable AuthManager auth;
    mutable string error;
    bool initialized = false;

    bool refreshAccounts() const;
    bool query(Operation operation, const string& document = {}) const;
    bool read(Operation operation, const string& document = {}) const;
    template<class Action>
    bool mutate(Operation operation, Action action, const string& document = {}) {
        if (!hasPermission(FileHandler::requiredPermission(operation)))
            return result(false, "Khong du quyen");
        FileHandler::Lock lock(files.getDirectory(), error);
        data.reset();
        if (!lock || !refreshAccounts() || !read(operation, document)) return false;
        if (!action() || !files.write(operation, auth, *data, error)) {
            data.reset();
            return false;
        }
        if (operation == Operation::WriteEmployees || operation == Operation::ChangePassword) {
            accounts.employees = std::move(data->employees);
            auth.rebuild();
            if (!auth.isLoggedIn()) logout();
        }
        data.reset();
        return true;
    }
    template<class Action>
    bool mutateWithID(Operation operation, string& id, Action action, const string& document = {}) {
        string stagedID;
        if (!mutate(operation, [&] { return action(stagedID); }, document)) return false;
        id.swap(stagedID);
        return true;
    }
    const Employees* current() const;
    bool allowedInvoice(const string& id) const;
    bool result(bool ok, const string& message);
    DoublyLinkedList<TransactionHistory> prepareLog(const string& id, TransactionType type,
                                                    TransactionAction action, const string& time) const;
    bool changeDocument(const string& id, TransactionType type, bool cancel);
};
