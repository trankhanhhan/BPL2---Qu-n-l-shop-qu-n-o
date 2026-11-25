
#ifndef IMPORT_MANAGER_H
#define IMPORT_MANAGER_H

#include <string>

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
        // [THEM] Kiem tra toan bo ton kho
        // increase = true: nhap kho
        // increase = false: huy nhap
        bool validateStock(
            const ImportReceipt& receipt,
            bool increase
        ) const;
        // [THEM] Cap nhat kho va hoan tac
        // cac dong da xu ly neu co loi
        bool applyStock(
            const ImportReceipt& receipt,
            bool increase
        );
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
            long long importPrice,
            std::string& newDetailID
        );
        // Xoa chi tiet trong phieu Draft
        bool removeDetail(
            const std::string& receiptID,
            const std::string& detailID
        );
        // Tim kiem
        const ImportReceipt* findByID(
            const std::string& id
        ) const;
        // Xac nhan va cong ton kho
        bool completeReceipt(
            const std::string& id
        );
        // Huy va hoan tac ton kho
        bool cancelReceipt(
            const std::string& id
        );
        // [THEM] Nap phieu nhap tu TXT
        // Khong tu cong/tru ton kho
        bool addExisting(
            const ImportReceipt& receipt
        );
        // Lay danh sach chi doc
        const DoublyLinkedList<ImportReceipt>&
        getAll() const;
};

#endif
