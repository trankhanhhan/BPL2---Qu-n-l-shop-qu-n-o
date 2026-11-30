#pragma once
#include "../bll/ImportManager.h"
#include "../models/Customers.h"
#include "../models/Employees.h"
#include "../models/invoice_receipt.h"
#include "../models/transaction_history.h"
#include <filesystem>
#include <memory>
#include "../bll/Permission.h"

class AuthManager;
class ShopManager;

class FileHandler {
    friend class ShopManager;

public:
    // Cac manager tham chieu nhau nen du lieu duoc giu tai dia chi co dinh.
    struct Data {
        bool adminInitialized = false;
        int lastInvoiceNumber = 0;
        int lastInvoiceDetailNumber = 0;
        int lastHistoryNumber = 0;
        CategoryManager categories;
        ProductManager products{categories};
        VariantManager variants{products};
        ImportManager imports{variants};
        DoublyLinkedList<Customer> customers;
        DoublyLinkedList<Employees> employees;
        DoublyLinkedList<InvoiceReceipt> invoices;
        DoublyLinkedList<TransactionHistory> history;
        // Tinh ma tiep theo cho cac nhom chua co Manager.
        std::string nextCustomerID() const;
        std::string nextEmployeeID() const;
        std::string nextInvoiceID() const;
        std::string nextInvoiceDetailID() const;
        std::string nextHistoryID() const;
        Data() = default;
        Data(const Data&) = delete;
        Data& operator=(const Data&) = delete;
    };

private:
    explicit FileHandler(std::filesystem::path directory);
    const std::filesystem::path& getDirectory() const { return directory; }
    enum class Operation {
        Categories, Products, Stock, Customers, Employees, Invoices, Imports, ImportsByEmployee, History, Reports,
        WriteCategories, WriteProducts, WriteStock, WriteCustomers, CustomerStatus,
        WriteEmployees, ChangePassword, WriteImports, ImportTransition, ImportCreate,
        WriteInvoices, InvoiceCustomer, InvoiceRemoveLine, InvoiceCreate, InvoiceComplete, InvoiceCancel
    };

    class Lock {
    public:
        Lock(const std::filesystem::path& directory, std::string& error);
        ~Lock();
        Lock(const Lock&) = delete;
        explicit operator bool() const { return held; }
    private:
        std::filesystem::path path;
        bool held = false;
    };

    static Permission requiredPermission(Operation operation);
    bool readAccounts(Data& data, std::string& error, bool withProfiles = false) const;
    bool bootstrapAdmin(const Data& data, std::string& error) const;
    bool read(Operation operation, const AuthManager& auth, Data& data, std::string& error, const std::string& document = {}) const;
    bool write(Operation operation, const AuthManager& auth, const Data& data, std::string& error) const;
    std::filesystem::path directory;
};
