
#ifndef IMPORTRECEIPT_H
#define IMPORTRECEIPT_H

#include <string>
#include "import_detail.h"
#include "../structures/double_linked_list.h"

using namespace std;

enum class ImportStatus {
    Draft,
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
        // Getter
        string getId() const;
        string getDate() const;
        ImportStatus getStatus() const;
        const DoublyLinkedList<ImportDetail>&
        getDetails() const;
        // Xu ly chi tiet
        bool addDetail(const ImportDetail& detail);
        bool removeDetail(const string& detailID);
        const ImportDetail* findDetail(
            const string& detailID) const;
        // Calculate
        long long calculateTotal() const;
        // Status
        bool complete();
        bool cancel();
};

#endif
