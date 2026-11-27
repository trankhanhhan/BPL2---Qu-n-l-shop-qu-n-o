
#include "import_receipt.h"
#include <cmath>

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

// [THEM 1] Khoi phuc trang thai tu du lieu da luu
ImportReceipt::ImportReceipt(
    const string& id,
    const string& date,
    ImportStatus savedStatus
)
    : importID(id),
    importDate(date),
    status(savedStatus) {}

// [THEM] Khoi phuc cac chi tiet truoc, sau do gan trang thai.
// FileHandler phai doc/kiem tra du lieu hop le truoc khi goi constructor.
ImportReceipt::ImportReceipt(const string& id, const string& date,
                             ImportStatus savedStatus,
                             const DoublyLinkedList<ImportDetail>& savedDetails)
    : importID(id), importDate(date), details(savedDetails),
      status(savedStatus) {}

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

    double detailTotal = detail.calculateTotal();
    double newTotal = calculateTotal() + detailTotal;
    if (!std::isfinite(detailTotal) ||
        !std::isfinite(newTotal)) {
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

// [THEM] Sua tren ban sao de tranh sua duoc mot nua neu du lieu sai.
bool ImportReceipt::updateDetail(const string& detailID,
                                 int quantity, double importPrice) {
    if (status != ImportStatus::Draft) return false;
    ImportDetail* detail = details.findIf(
        [&detailID](const ImportDetail& d) { return d.getID() == detailID; });
    if (detail == nullptr) return false;
    if (quantity <= 0 || !std::isfinite(importPrice) || importPrice < 0 ||
        !std::isfinite(quantity * importPrice)) return false;
    ImportDetail changed(detailID, detail->getVariantID(), quantity, importPrice);
    double newTotal = 0;
    details.forEach([&](const ImportDetail& current) {
        newTotal += (&current == detail ? changed : current).calculateTotal();
    });
    if (!std::isfinite(newTotal)) return false;
    *detail = changed;
    return true;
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
double ImportReceipt::calculateTotal() const {
    double total = 0.0;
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
        details.empty() ||
        !std::isfinite(calculateTotal())) {
        return false;
    }
    status = ImportStatus::Completed;
    return true;
}

// [SUA] Chi huy phieu Draft; Completed luon duoc giu lam lich su.
bool ImportReceipt::cancel() {
    if (status != ImportStatus::Draft) {
        return false;
    }
    status = ImportStatus::Cancelled;
    return true;
}

bool ImportReceipt::confirm() {
    if (!complete()) return false;
    status = ImportStatus::Confirmed;
    return true;
}
bool ImportReceipt::lockConfirmed() {
    if (status != ImportStatus::Confirmed) return false;
    status = ImportStatus::Completed;
    return true;
}
bool ImportReceipt::cancelConfirmed() {
    if (status != ImportStatus::Confirmed) return false;
    status = ImportStatus::Cancelled;
    return true;
}
