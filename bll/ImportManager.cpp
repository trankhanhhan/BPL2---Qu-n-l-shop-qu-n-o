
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
    newID = id;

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

    const Variant* variant =
        variantManager.findByID(variantID);

    // [THEM] Kiem tra du lieu chi tiet
    if (variant == nullptr ||
        !variant->getStatus() ||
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
    newDetailID = detailID;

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
// 5. KIEM TRA TON KHO
// =========================================

// [THEM] Kiem tra truoc khi thay doi kho
bool ImportManager::validateStock(
    const ImportReceipt& receipt,
    bool increase) const {

    if (receipt.getDetails().empty() ||
        !std::isfinite(receipt.calculateTotal())) {
        return false;
    }

    bool valid = true;

    receipt.getDetails().forEach(
        [&](const ImportDetail& detail) {
            if (!valid) {
                return;
            }

            const Variant* variant =
                variantManager.findByID(
                    detail.getVariantID()
                );

            int quantity = detail.getQuantity();

            if (variant == nullptr ||
                !variant->getStatus() ||
                quantity <= 0 ||
                !std::isfinite(
                    detail.calculateTotal()
                )) {
                valid = false;
                return;
            }

            int current = variant->getStockQuantity();

            if (increase) {
                // [THEM] Chong tran so int
                if (quantity > INT_MAX - current) {
                    valid = false;
                }
            } else {
                // [THEM] Phai du hang de huy nhap
                if (!variantManager.hasEnoughStock(
                        detail.getVariantID(),
                        quantity)) {
                    valid = false;
                }
            }
        }
    );

    return valid;
}

// =========================================
// 6. CAP NHAT VA HOAN TAC TON KHO
// =========================================

// [SUA QUAN TRONG] Thay rollback cu
// bang co che dem so dong da xu ly
bool ImportManager::applyStock(
    const ImportReceipt& receipt,
    bool increase) {

    if (!validateStock(receipt, increase)) {
        return false;
    }

    std::size_t applied = 0;
    bool success = true;

    // Buoc 1: Cap nhat tung chi tiet
    receipt.getDetails().forEach(
        [&](const ImportDetail& detail) {
            if (!success) {
                return;
            }

            bool ok = false;

            if (increase) {
                ok = variantManager.increaseStock(
                    detail.getVariantID(),
                    detail.getQuantity()
                );
            } else {
                ok = variantManager.decreaseStock(
                    detail.getVariantID(),
                    detail.getQuantity()
                );
            }

            if (ok) {
                ++applied;
            } else {
                success = false;
            }
        }
    );

    if (success) {
        return true;
    }

    // Buoc 2: Hoan tac dung nhung dong
    // da duoc cap nhat thanh cong
    receipt.getDetails().forEach(
        [&](const ImportDetail& detail) {
            if (applied == 0) {
                return;
            }

            if (increase) {
                // Da cong -> tru lai
                variantManager.decreaseStock(
                    detail.getVariantID(),
                    detail.getQuantity()
                );
            } else {
                // Da tru -> cong lai
                variantManager.increaseStock(
                    detail.getVariantID(),
                    detail.getQuantity()
                );
            }

            --applied;
        }
    );

    return false;
}

// =========================================
// 7. XAC NHAN PHIEU NHAP
// =========================================

bool ImportManager::completeReceipt(
    const std::string& id) {

    ImportReceipt* receipt = findMutable(id);

    if (receipt == nullptr ||
        receipt->getStatus() != ImportStatus::Draft ||
        ManagerUtils::isBlank(receipt->getId()) ||
        ManagerUtils::isBlank(receipt->getDate()) ||
        receipt->getDetails().empty()) {
        return false;
    }

    // [THEM] Chi cap nhat trang thai
    // sau khi cong kho thanh cong
    if (!applyStock(*receipt, true)) {
        return false;
    }

    if (!receipt->complete()) {
        // [LUU Y] Hoan tac neu Model
        // tu choi chuyen trang thai
        applyStock(*receipt, false);
        return false;
    }

    return true;
}

// =========================================
// 8. HUY PHIEU NHAP
// =========================================

bool ImportManager::cancelReceipt(
    const std::string& id) {

    ImportReceipt* receipt = findMutable(id);

    if (receipt == nullptr ||
        receipt->getStatus() != ImportStatus::Completed) {
        return false;
    }

    // [THEM] Tru lai ton kho da nhap
    if (!applyStock(*receipt, false)) {
        return false;
    }

    if (!receipt->cancel()) {
        // [LUU Y] Hoan tac neu Model
        // tu choi huy
        applyStock(*receipt, true);
        return false;
    }

    return true;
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

    // [THEM] Phieu Completed/Cancelled
    // phai co it nhat mot chi tiet
    if (receipt.getStatus() != ImportStatus::Draft &&
        receipt.getDetails().empty()) {
        return false;
    }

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
