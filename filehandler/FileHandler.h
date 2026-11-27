#pragma once
#include "../bll/ImportManager.h"
#include "../models/Customers.h"
#include "../models/Employees.h"
#include "../models/invoice_receipt.h"
#include "../models/transaction_history.h"
#include <filesystem>
#include <memory>

class FileHandler {
public:
    // Cac manager tham chieu nhau nen du lieu duoc giu tai dia chi co dinh.
    struct Data {
        bool adminInitialized = false;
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

    explicit FileHandler(std::filesystem::path directory);
    const std::filesystem::path& getDirectory() const { return directory; }
    bool loadAll(std::unique_ptr<Data>& data, std::string& error) const;
    bool saveAll(const Data& data, std::string& error) const;
private:
    std::filesystem::path directory;
};
