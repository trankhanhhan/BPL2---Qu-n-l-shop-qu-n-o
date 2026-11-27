
#ifndef IMPORT_MANAGER_H
#define IMPORT_MANAGER_H

#include <string>
#include "../models/invoice_detail.h"

#include "../models/import_receipt.h"
#include "../structures/double_linked_list.h"
#include "VariantManager.h"

class ImportManager {
    private:
        // [THEM] Danh sach phieu nhap tu xay dung
        DoublyLinkedList<ImportReceipt> receipts;
        // [THEM] Dung chung VariantManager cua Shop
        VariantManager& variantManager;
        // [THEM] So thu tu tao ma PN va CTPN
        int nextNumber;
        int nextDetailNumber;
        // [THEM] Tim phieu co the chinh sua
        ImportReceipt* findMutable(
            const std::string& id
        );
        // [THEM] Kiem tra trung ID chi tiet
        // tren tat ca phieu nhap
        bool detailIDExists(
            const std::string& detailID
        ) const;
        friend class InvoiceManager;
        DoublyLinkedList<ImportReceipt*> matchingConfirmed(const DoublyLinkedList<InvoiceDetail>& lines);

    public:
        explicit ImportManager(
            VariantManager& variants
        );
        // Tao phieu nhap Draft
        bool createReceipt(
            const std::string& date,
            std::string& newID
        );
        // Them chi tiet
        bool addDetail(
            const std::string& receiptID,
            const std::string& variantID,
            int quantity,
            double importPrice,
            std::string& newDetailID
        );
        // Xoa chi tiet trong phieu Draft
        bool removeDetail(
            const std::string& receiptID,
            const std::string& detailID
        );
        // [THEM] Sua chi tiet khi Draft
        bool updateDetail(const std::string& receiptID,
                        const std::string& detailID,
                        int quantity, double importPrice);
        // Tim kiem
        const ImportReceipt* findByID(
            const std::string& id
        ) const;
        // Xac nhan va cong ton kho
        bool completeReceipt(
            const std::string& id
        );
        // Draft: khong doi kho. Confirmed: tru lai so luong da nhap.
        bool cancelReceipt(
            const std::string& id
        );
        // [THEM] Nap phieu nhap tu TXT
        // Khong tu cong/tru ton kho
        bool addExisting(
            const ImportReceipt& receipt
        );
        // [THEM] Luu/khoi phuc bo dem ID bang DAL sau nay.
        int getNextNumber() const;
        int getNextDetailNumber() const;
        bool restoreIDCounters(int savedNextNumber, int savedNextDetailNumber);
        // Lay danh sach chi doc
        const DoublyLinkedList<ImportReceipt>&
        getAll() const;
};

#endif
