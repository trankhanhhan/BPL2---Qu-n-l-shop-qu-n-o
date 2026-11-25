
#ifndef INVOICE_MANAGER_H
#define INVOICE_MANAGER_H

#include <string>
#include "../models/invoice_receipt.h"
#include "../structures/double_linked_list.h"
#include "VariantManager.h"

class InvoiceManager {
private:
    // Danh sach hoa don
    DoublyLinkedList<InvoiceReceipt> invoices;

    // Dung chung VariantManager cua Shop
    VariantManager& variantManager;

    // So thu tu tao ma HD va CTHD
    int nextNumber;
    int nextDetailNumber;

    // Tim hoa don co the chinh sua
    InvoiceReceipt* findMutable(
        const std::string& id
    );

    // Kiem tra trung ID chi tiet
    bool detailIDExists(
        const std::string& detailID
    ) const;

    // Kiem tra ton kho
    // true: cong kho, false: tru kho
    bool validateStock(
        const InvoiceReceipt& invoice,
        bool increase
    ) const;

    // Cap nhat va hoan tac ton kho
    bool applyStock(
        const InvoiceReceipt& invoice,
        bool increase
    );

public:
    explicit InvoiceManager(
        VariantManager& variants
    );

    // Tao hoa don Draft
    bool createInvoice(
        const std::string& date,
        const std::string& customerID,
        const std::string& employeeID,
        std::string& newID
    );

    // Them chi tiet
    bool addDetail(
        const std::string& invoiceID,
        const std::string& variantID,
        int quantity,
        long long unitPrice,
        std::string& newDetailID
    );

    // Xoa chi tiet
    bool removeDetail(
        const std::string& invoiceID,
        const std::string& detailID
    );

    // Tim kiem
    const InvoiceReceipt* findByID(
        const std::string& id
    ) const;

    // Xac nhan va tru ton kho
    bool completeInvoice(
        const std::string& id
    );

    // Huy va hoan tra ton kho
    bool cancelInvoice(
        const std::string& id
    );

    // Nap du lieu tu TXT
    // Khong cap nhat ton kho
    bool addExisting(
        const InvoiceReceipt& invoice
    );

    // Lay danh sach chi doc
    const DoublyLinkedList<InvoiceReceipt>&
    getAll() const;
};

#endif
