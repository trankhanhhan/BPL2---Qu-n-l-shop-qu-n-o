
#ifndef IMPORTRECEIPT_H
#define IMPORTRECEIPT_H

#include <string>
#include "import_detail.h"
#include "../structures/double_linked_list.h"

using namespace std;

enum class ImportStatus {
    Draft,
    Confirmed,
    Completed,
    Cancelled
};

class ImportReceipt {
    private:
        string importID;
        string importDate;
        DoublyLinkedList<ImportDetail> details;
        ImportStatus status;

    public:
        // Constructor
        ImportReceipt();
        ImportReceipt(const string& id,
                    const string& date);
        // [THEM 1] Constructor phuc vu khoi phuc du lieu
        ImportReceipt(
            const string& id,
            const string& date,
            ImportStatus savedStatus
        );
        // [THEM] Khoi phuc ca chi tiet va trang thai tu TXT (khong cap nhat kho).
        ImportReceipt(const string& id, const string& date,
                      ImportStatus savedStatus,
                      const DoublyLinkedList<ImportDetail>& savedDetails);
        // Getter
        string getId() const;
        string getDate() const;
        ImportStatus getStatus() const;
        const DoublyLinkedList<ImportDetail>&
        getDetails() const;
        // Xu ly chi tiet
        bool addDetail(const ImportDetail& detail);
        bool removeDetail(const string& detailID);
        // [THEM] Cap nhat so luong/gia khi Draft; khong cap nhat kho.
        bool updateDetail(const string& detailID, int quantity, double importPrice);
        const ImportDetail* findDetail(
            const string& detailID) const;
        // Calculate
        double calculateTotal() const;
        // Status
        bool confirm();
        bool lockConfirmed();
        bool cancelConfirmed();
        bool complete();
        bool cancel();
};

#endif
