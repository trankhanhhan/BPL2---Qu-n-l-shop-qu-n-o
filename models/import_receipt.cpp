
#include "import_receipt.h"
#include <cmath>

ImportReceipt::ImportReceipt()
    : importID(""),
    importDate(""),
    status(ImportStatus::Draft) {}

ImportReceipt::ImportReceipt(
    const string& id,
    const string& date)
    : importID(id),
    importDate(date),
    status(ImportStatus::Draft) {}

//Getter
string ImportReceipt::getId() const {
    return importID;
}

string ImportReceipt::getDate() const {
    return importDate;
}

ImportStatus ImportReceipt::getStatus() const {
    return status;
}

const vector<ImportDetail>&
ImportReceipt::getDetails() const {
    return details;
}

//Add detail 
bool ImportReceipt::addDetail(const ImportDetail& detail) {
    if (status != ImportStatus::Draft || detail.getID().empty() || detail.getVariantID().empty() || detail.getQuantity() <= 0) {
        return false;
    }
    if (findDetail(detail.getID()) != nullptr) {
        return false;
    }
    double newTotal = calculateTotal() + detail.calculateTotal();
    if (!isfinite(newTotal)) {
        return false;
    }
    details.push_back(detail);
    return true;
}

//Delete detail 
bool ImportReceipt::removeDetail(const string& detailID) {
    if (status != ImportStatus::Draft) {
        return false;
    }
    for (auto it = details.begin();
        it != details.end(); ++it) {
        if (it->getID() == detailID) {
            details.erase(it);
            return true;
        }
    }
    return false;
}

//Find detail
const ImportDetail* ImportReceipt::findDetail(const string& detailID) const {
    for (const ImportDetail& detail : details) {
        if (detail.getID() == detailID) {
            return &detail;
        }
    }
    return nullptr;
}

//Calculate total
double ImportReceipt::calculateTotal() const {
    double total = 0;
    for (const ImportDetail& detail : details) {
        total += detail.calculateTotal();
    }
    return total;
}

//Finished receipt
bool ImportReceipt::complete() {
    if (status != ImportStatus::Draft || importID.empty() || importDate.empty() || details.empty() || !std::isfinite(calculateTotal())) {
        return false;
    }
    status = ImportStatus::Completed;
    return true;
}

//Deleted mark
bool ImportReceipt::cancel() {
    if (status != ImportStatus::Completed) {
        return false;
    }
    status = ImportStatus::Cancelled;
    return true;
}
