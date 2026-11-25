
#include "import_receipt.h"
#include <climits>

// Constructor mac dinh
ImportReceipt::ImportReceipt()
    : importID(""),
    importDate(""),
    status(ImportStatus::Draft) {}

// Constructor co tham so
ImportReceipt::ImportReceipt(
    const string& id,
    const string& date)
    : importID(id),
    importDate(date),
    status(ImportStatus::Draft) {}

// Getter
string ImportReceipt::getId() const {
    return importID;
}

string ImportReceipt::getDate() const {
    return importDate;
}

ImportStatus ImportReceipt::getStatus() const {
    return status;
}

const DoublyLinkedList<ImportDetail>&
ImportReceipt::getDetails() const {
    return details;
}

// Add detail
bool ImportReceipt::addDetail(const ImportDetail& detail) {
    if (status != ImportStatus::Draft ||
        detail.getID().empty() ||
        detail.getVariantID().empty() ||
        detail.getQuantity() <= 0) {
        return false;
    }
    if (findDetail(detail.getID()) != nullptr) {
        return false;
    }

    long long detailTotal = detail.calculateTotal();
    if (detailTotal > LLONG_MAX - calculateTotal()) {
        return false;
    }
    // [THEM] Kiem tra trung variantID
    if (details.findIf(
        [&](const ImportDetail& existing) {
            return existing.getVariantID()
                == detail.getVariantID();
        }
    ) != nullptr) {
        return false;
    }
    details.pushBack(detail);
    return true;
}

// Delete detail
bool ImportReceipt::removeDetail(const string& detailID) {
    if (status != ImportStatus::Draft) {
        return false;
    }
    return details.removeIf(
        [&detailID](const ImportDetail& detail) {
            return detail.getID() == detailID;
        }
    );
}

// Find detail
const ImportDetail*
ImportReceipt::findDetail(const string& detailID) const {
    return details.findIf(
        [&detailID](const ImportDetail& detail) {
            return detail.getID() == detailID;
        }
    );
}

// Calculate total
long long ImportReceipt::calculateTotal() const {
    long long total = 0;
    details.forEach(
        [&total](const ImportDetail& detail) {
            total += detail.calculateTotal();
        }
    );
    return total;
}

// Finished receipt
bool ImportReceipt::complete() {
    if (status != ImportStatus::Draft ||
        importID.empty() ||
        importDate.empty() ||
        details.empty()) {
        return false;
    }
    status = ImportStatus::Completed;
    return true;
}

// Cancel receipt
bool ImportReceipt::cancel() {
    if (status != ImportStatus::Completed) {
        return false;
    }
    status = ImportStatus::Cancelled;
    return true;
}
