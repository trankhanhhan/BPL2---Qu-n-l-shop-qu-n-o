
#include "InvoiceManager.h"
#include "IDGenerator.h"
#include "ManagerUtils.h"

#include <climits>
#include <limits>

// ================= CONSTRUCTOR =================

InvoiceManager::InvoiceManager(
    VariantManager& variants
)
    : variantManager(variants),
      nextNumber(1),
      nextDetailNumber(1) {
}

// ================= TIM KIEM =================

InvoiceReceipt* InvoiceManager::findMutable(
    const std::string& id
) {
    return invoices.findIf(
        [&](const InvoiceReceipt& invoice) {
            return invoice.getID() == id;
        }
    );
}

const InvoiceReceipt* InvoiceManager::findByID(
    const std::string& id
) const {
    return invoices.findIf(
        [&](const InvoiceReceipt& invoice) {
            return invoice.getID() == id;
        }
    );
}

bool InvoiceManager::detailIDExists(
    const std::string& detailID
) const {
    bool exists = false;

    invoices.forEach(
        [&](const InvoiceReceipt& invoice) {
            if (invoice.findDetail(detailID)) {
                exists = true;
            }
        }
    );

    return exists;
}

// ================= TAO HOA DON =================

bool InvoiceManager::createInvoice(
    const std::string& date,
    const std::string& customerID,
    const std::string& employeeID,
    std::string& newID
) {
    if (ManagerUtils::isBlank(date) ||
        ManagerUtils::isBlank(employeeID) ||
        nextNumber == INT_MAX) {
        return false;
    }

    std::string id =
        IDGenerator::generate("HD", nextNumber);

    if (id.empty() || findByID(id)) {
        return false;
    }

    InvoiceReceipt invoice(
        id,
        date,
        customerID,
        employeeID
    );

    invoices.pushBack(invoice);

    ++nextNumber;
    newID = id;

    return true;
}

// ================= THEM CHI TIET =================

bool InvoiceManager::addDetail(
    const std::string& invoiceID,
    const std::string& variantID,
    int quantity,
    long long unitPrice,
    std::string& newDetailID
) {
    InvoiceReceipt* invoice =
        findMutable(invoiceID);

    if (!invoice ||
        invoice->getStatus() != InvoiceStatus::Draft ||
        quantity <= 0 ||
        unitPrice < 0 ||
        nextDetailNumber == INT_MAX) {
        return false;
    }

    const Variant* variant =
        variantManager.findByID(variantID);

    if (!variant || !variant->getStatus()) {
        return false;
    }

    // Kiem tra trung bien the
    if (invoice->getDetails().findIf(
        [&](const InvoiceDetail& detail) {
            return detail.getVariantID() == variantID;
        }
    ) != nullptr) {
        return false;
    }

    // Kiem tra tran so
    if (unitPrice > 0 &&
        quantity > LLONG_MAX / unitPrice) {
        return false;
    }

    std::string detailID =
        IDGenerator::generate(
            "CTHD", nextDetailNumber
        );

    if (detailID.empty() ||
        detailIDExists(detailID)) {
        return false;
    }

    InvoiceDetail detail(
        detailID,
        invoiceID,
        variantID,
        quantity,
        unitPrice
    );

    if (!invoice->addDetail(detail)) {
        return false;
    }

    ++nextDetailNumber;
    newDetailID = detailID;

    return true;
}

// ================= XOA CHI TIET =================

bool InvoiceManager::removeDetail(
    const std::string& invoiceID,
    const std::string& detailID
) {
    InvoiceReceipt* invoice =
        findMutable(invoiceID);

    if (!invoice) {
        return false;
    }

    return invoice->removeDetail(detailID);
}

// ================= KIEM TRA TON KHO =================

bool InvoiceManager::validateStock(
    const InvoiceReceipt& invoice,
    bool increase
) const {
    if (invoice.getDetails().empty()) {
        return false;
    }

    bool valid = true;

    invoice.getDetails().forEach(
        [&](const InvoiceDetail& detail) {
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
                quantity <= 0) {
                valid = false;
                return;
            }

            int current =
                variant->getStockQuantity();

            if (increase) {
                // Kiem tra tran so khi cong kho
                if (quantity > INT_MAX - current) {
                    valid = false;
                }
            } else {
                // Kiem tra du hang de ban
                if (!variantManager.hasEnoughStock(
                    detail.getVariantID(),
                    quantity
                )) {
                    valid = false;
                }
            }
        }
    );

    return valid;
}

// ================= CAP NHAT TON KHO =================

bool InvoiceManager::applyStock(
    const InvoiceReceipt& invoice,
    bool increase
) {
    if (!validateStock(invoice, increase)) {
        return false;
    }

    std::size_t applied = 0;
    bool success = true;

    // Cap nhat tung chi tiet
    invoice.getDetails().forEach(
        [&](const InvoiceDetail& detail) {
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

    // Hoan tac cac dong da cap nhat
    invoice.getDetails().forEach(
        [&](const InvoiceDetail& detail) {
            if (applied == 0) {
                return;
            }

            if (increase) {
                variantManager.decreaseStock(
                    detail.getVariantID(),
                    detail.getQuantity()
                );
            } else {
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

// ================= HOAN TAT HOA DON =================

bool InvoiceManager::completeInvoice(
    const std::string& id
) {
    InvoiceReceipt* invoice =
        findMutable(id);

    if (!invoice ||
        invoice->getStatus() != InvoiceStatus::Draft ||
        invoice->getDetails().empty() ||
        invoice->calculateTotal() < 0) {
        return false;
    }

    // Tru ton kho
    if (!applyStock(*invoice, false)) {
        return false;
    }

    // Cap nhat trang thai
    if (!invoice->complete()) {
        applyStock(*invoice, true);
        return false;
    }

    return true;
}

// ================= HUY HOA DON =================

bool InvoiceManager::cancelInvoice(
    const std::string& id
) {
    InvoiceReceipt* invoice =
        findMutable(id);

    if (!invoice ||
        invoice->getStatus() != InvoiceStatus::Completed) {
        return false;
    }

    // Hoan tra ton kho
    if (!applyStock(*invoice, true)) {
        return false;
    }

    // Cap nhat trang thai
    if (!invoice->cancel()) {
        applyStock(*invoice, false);
        return false;
    }

    return true;
}

// ================= NAP DU LIEU =================

bool InvoiceManager::addExisting(
    const InvoiceReceipt& invoice
) {
    int number = ManagerUtils::sequenceOf(
        invoice.getID(), "HD"
    );

    if (number <= 0 ||
        number == INT_MAX ||
        findByID(invoice.getID()) != nullptr ||
        ManagerUtils::isBlank(invoice.getEmployeeID()) ||
        ManagerUtils::isBlank(invoice.getInvoiceDate())) {
        return false;
    }

    // Hoa don da hoan tat hoac huy
    // phai co it nhat mot chi tiet
    if (invoice.getStatus() != InvoiceStatus::Draft &&
        invoice.getDetails().empty()) {
        return false;
    }

    bool valid = true;
    int maxDetailNumber = nextDetailNumber - 1;

    invoice.getDetails().forEach(
        [&](const InvoiceDetail& detail) {
            if (!valid) {
                return;
            }

            int seq = ManagerUtils::sequenceOf(
                detail.getID(), "CTHD"
            );

            if (seq <= 0 ||
                seq == INT_MAX ||
                detailIDExists(detail.getID()) ||
                detail.getQuantity() <= 0 ||
                detail.getInvoiceID() != invoice.getID() ||
                variantManager.findByID(
                    detail.getVariantID()
                ) == nullptr) {
                valid = false;
                return;
            }

            // Kiem tra trung trong hoa don
            int sameID = 0;
            int sameVariant = 0;

            invoice.getDetails().forEach(
                [&](const InvoiceDetail& other) {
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

    if (!valid) {
        return false;
    }

    // Khong thay doi ton kho khi nap du lieu
    invoices.pushBack(invoice);

    // Dong bo bo dem ID hoa don
    if (number >= nextNumber) {
        nextNumber = number + 1;
    }

    // Dong bo bo dem ID chi tiet
    if (maxDetailNumber >= nextDetailNumber) {
        nextDetailNumber = maxDetailNumber + 1;
    }

    return true;
}

// ================= DANH SACH =================

const DoublyLinkedList<InvoiceReceipt>&
InvoiceManager::getAll() const {
    return invoices;
}

