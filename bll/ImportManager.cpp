
#include "ImportManager.h"
#include "IDGenerator.h"
#include "ManagerUtils.h"

#include <climits>
#include <cmath>

// Constructor
ImportManager::ImportManager(VariantManager& variants)
    : variantManager(variants),
      nextNumber(1),
      nextDetailNumber(1) {}

// =========================================
// 1. TIM KIEM
// =========================================

// [THEM] Tim phieu de chinh sua noi bo
ImportReceipt* ImportManager::findMutable(
    const std::string& id) {

    return receipts.findIf(
        [&id](const ImportReceipt& receipt) {
            return receipt.getId() == id;
        }
    );
}

// Tim phieu chi doc
const ImportReceipt* ImportManager::findByID(
    const std::string& id) const {

    return receipts.findIf(
        [&id](const ImportReceipt& receipt) {
            return receipt.getId() == id;
        }
    );
}

// [THEM] Kiem tra ma chi tiet trong tat ca phieu
bool ImportManager::detailIDExists(
    const std::string& detailID) const {

    bool exists = false;

    receipts.forEach(
        [&](const ImportReceipt& receipt) {
            if (receipt.findDetail(detailID) != nullptr) {
                exists = true;
            }
        }
    );

    return exists;
}

// =========================================
// 2. TAO PHIEU NHAP
// =========================================

bool ImportManager::createReceipt(
    const std::string& date,
    std::string& newID) {

    if (ManagerUtils::isBlank(date) ||
        nextNumber == INT_MAX) {
        return false;
    }

    // [THEM] Su dung IDGenerator co san
    std::string id =
        IDGenerator::generate("PN", nextNumber);

    if (id.empty() || findByID(id) != nullptr) {
        return false;
    }

    ImportReceipt receipt(id, date);

    receipts.pushBack(receipt);

    ++nextNumber;
    newID.swap(id);

    return true;
}

// =========================================
// 3. THEM CHI TIET
// =========================================

bool ImportManager::addDetail(
    const std::string& receiptID,
    const std::string& variantID,
    int quantity,
    double importPrice,
    std::string& newDetailID) {

    ImportReceipt* receipt = findMutable(receiptID);

    // [THEM] Chi duoc sua phieu Draft
    if (receipt == nullptr ||
        receipt->getStatus() != ImportStatus::Draft) {
        return false;
    }

    // [SUA] Dung isVariantAvailable de kiem tra ca san pham/danh muc cha.
    // [THEM] Kiem tra du lieu chi tiet
    if (!variantManager.isVariantAvailable(variantID) ||
        quantity <= 0 ||
        !std::isfinite(importPrice) ||
        importPrice < 0 ||
        !std::isfinite(quantity * importPrice) ||
        nextDetailNumber == INT_MAX) {
        return false;
    }

    // [THEM] Moi bien the chi xuat hien
    // mot lan trong cung phieu nhap
    const ImportDetail* duplicate =
        receipt->getDetails().findIf(
            [&](const ImportDetail& detail) {
                return detail.getVariantID() == variantID;
            }
        );

    if (duplicate != nullptr) {
        return false;
    }

    // Tao ID chi tiet
    std::string detailID =
        IDGenerator::generate(
            "CTPN", nextDetailNumber
        );

    if (detailID.empty() ||
        detailIDExists(detailID)) {
        return false;
    }

    ImportDetail detail(
        detailID,
        variantID,
        quantity,
        importPrice
    );

    // [THEM] Them vao DoublyLinkedList
    // Chua thay doi ton kho
    if (!receipt->addDetail(detail)) {
        return false;
    }

    ++nextDetailNumber;
    newDetailID.swap(detailID);

    return true;
}

// =========================================
// 4. XOA CHI TIET
// =========================================

bool ImportManager::removeDetail(
    const std::string& receiptID,
    const std::string& detailID) {

    ImportReceipt* receipt = findMutable(receiptID);

    if (receipt == nullptr ||
        receipt->getStatus() != ImportStatus::Draft) {
        return false;
    }

    // [LUU Y] ImportReceipt da co removeDetail
    // va su dung DoublyLinkedList::removeIf()
    return receipt->removeDetail(detailID);
}

// =========================================
// [THEM] SUA CHI TIET DRAFT
// =========================================
bool ImportManager::updateDetail(const std::string& receiptID,
                                const std::string& detailID,
                                int quantity, double importPrice) {
    ImportReceipt* receipt = findMutable(receiptID);
    if (receipt == nullptr || receipt->getStatus() != ImportStatus::Draft)
        return false;
    return receipt->updateDetail(detailID, quantity, importPrice);
}

// =========================================
// [SUA] 5. KIEM TRA KHO CHI KHI XAC NHAN
// =========================================
bool ImportManager::completeReceipt(const std::string& id) {
    auto receipt = findMutable(id);
    if (!receipt || receipt->getStatus() != ImportStatus::Draft ||
        !std::isfinite(receipt->calculateTotal())) return false;
    if (!variantManager.applyDocument(receipt->getDetails(), StockOperation::Receive)) return false;
    return receipt->confirm();
}

bool ImportManager::cancelReceipt(const std::string& id) {
    auto receipt = findMutable(id);
    if (!receipt) return false;
    if (receipt->getStatus() == ImportStatus::Draft) return receipt->cancel();
    if (receipt->getStatus() != ImportStatus::Confirmed ||
        !variantManager.applyDocument(receipt->getDetails(), StockOperation::CancelImport)) return false;
    return receipt->cancelConfirmed();
}

// Lay danh sach can khoa truoc khi tru kho, tranh cap phat sau khi da tru.
DoublyLinkedList<ImportReceipt*> ImportManager::matchingConfirmed(const DoublyLinkedList<InvoiceDetail>& lines) {
    DoublyLinkedList<ImportReceipt*> matches;
    receipts.forEach([&](ImportReceipt& r) {
        if (r.getStatus() != ImportStatus::Confirmed) return;
        if (lines.findIf([&](const InvoiceDetail& sale) {
            return r.getDetails().findIf([&](const ImportDetail& entry) {
                return entry.getVariantID() == sale.getVariantID();
            }) != nullptr;
        })) matches.pushBack(&r);
    });
    return matches;
}

// =========================================
// 9. NAP DU LIEU CU TU TXT
// =========================================

bool ImportManager::addExisting(
    const ImportReceipt& receipt) {

    int number = ManagerUtils::sequenceOf(
        receipt.getId(), "PN"
    );

    if (number <= 0 ||
        number == INT_MAX ||
        findByID(receipt.getId()) != nullptr ||
        ManagerUtils::isBlank(receipt.getDate())) {
        return false;
    }

    // [SUA] Draft/Cancelled co the rong; Completed phai co chi tiet.
    if (receipt.getStatus() != ImportStatus::Draft &&
        receipt.getStatus() != ImportStatus::Confirmed &&
        receipt.getStatus() != ImportStatus::Completed &&
        receipt.getStatus() != ImportStatus::Cancelled) return false;
    if ((receipt.getStatus() == ImportStatus::Completed || receipt.getStatus() == ImportStatus::Confirmed) &&
        receipt.getDetails().empty()) return false;

    bool valid = true;
    int maxDetailNumber = nextDetailNumber - 1;

    receipt.getDetails().forEach(
        [&](const ImportDetail& detail) {
            if (!valid) {
                return;
            }

            int seq = ManagerUtils::sequenceOf(
                detail.getID(), "CTPN"
            );

            if (seq <= 0 ||
                seq == INT_MAX ||
                detailIDExists(detail.getID()) ||
                detail.getQuantity() <= 0 ||
                !std::isfinite(
                    detail.calculateTotal()
                ) ||
                variantManager.findByID(
                    detail.getVariantID()
                ) == nullptr) {

                valid = false;
                return;
            }

            // [THEM] Chong trung ID va variant
            // ngay trong phieu dang nap
            int sameID = 0;
            int sameVariant = 0;

            receipt.getDetails().forEach(
                [&](const ImportDetail& other) {
                    if (other.getID() == detail.getID()) {
                        ++sameID;
                    }

                    if (other.getVariantID() ==
                        detail.getVariantID()) {
                        ++sameVariant;
                    }
                }
            );

            if (sameID != 1 || sameVariant != 1) {
                valid = false;
                return;
            }

            if (seq > maxDetailNumber) {
                maxDetailNumber = seq;
            }
        }
    );

    if (!valid ||
        !std::isfinite(receipt.calculateTotal())) {
        return false;
    }

    // [LUU Y] Tuyet doi khong cong kho
    // khi nap lai phieu da Completed
    receipts.pushBack(receipt);

    if (number >= nextNumber) {
        nextNumber = number + 1;
    }

    if (maxDetailNumber >= nextDetailNumber) {
        nextDetailNumber = maxDetailNumber + 1;
    }

    return true;
}

// =========================================
// 10. LAY DANH SACH
// =========================================

const DoublyLinkedList<ImportReceipt>&
ImportManager::getAll() const {

    return receipts;
}

// [THEM] Bo dem de DAL luu rieng, tranh cap lai ID da xoa khoi Draft.
int ImportManager::getNextNumber() const { return nextNumber; }
int ImportManager::getNextDetailNumber() const { return nextDetailNumber; }
bool ImportManager::restoreIDCounters(int savedNextNumber,
                                    int savedNextDetailNumber) {
    if (savedNextNumber < nextNumber ||
        savedNextDetailNumber < nextDetailNumber ||
        savedNextNumber <= 0 || savedNextDetailNumber <= 0) return false;
    nextNumber = savedNextNumber;
    nextDetailNumber = savedNextDetailNumber;
    return true;
}
