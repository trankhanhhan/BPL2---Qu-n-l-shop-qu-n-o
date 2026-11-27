
#include "VariantManager.h"
#include "IDGenerator.h"
#include "ManagerUtils.h"
#include <climits>

// Constructor
VariantManager::VariantManager(
    const ProductManager& products)
    : productManager(products), nextNumber(1) {}

// Them bien the
bool VariantManager::addVariant(
    const string& productID,
    const string& color,
    const string& size,
    int stockQuantity,
    string& newID) {

    // [THEM] Kiem tra san pham hoat dong
    if (!productManager.isProductAvailable(productID) ||
        !ManagerUtils::canStore(color) || !ManagerUtils::canStore(size) || ManagerUtils::isBlank(color) ||
        ManagerUtils::isBlank(size) ||
        stockQuantity < 0 ||
        nextNumber == INT_MAX) {
        return false;
    }

    // [THEM] Kiem tra trung mau va size
    const Variant* duplicate = variants.findIf(
        [&](const Variant& v) {
            return v.getProductID() == productID &&
                v.getColor() == color &&
                v.getSize() == size;
        }
    );
    if (duplicate != nullptr) {
        return false;
    }
    string id = IDGenerator::generate("BT", nextNumber);
    if (id.empty() || findByID(id) != nullptr) {
        return false;
    }
    Variant variant(
        id, productID, color, size, stockQuantity
    );
    variants.pushBack(variant);
    nextNumber++;
    newID = id;
    return true;
}

// [THEM] Nap bien the tu file TXT
bool VariantManager::addExisting(
    const Variant& variant) {
    int number = ManagerUtils::sequenceOf(
        variant.getID(), "BT"
    );
    const Product* product =
        productManager.findByID(variant.getProductID());
    if (number <= 0 || number == INT_MAX ||
        product == nullptr ||
        findByID(variant.getID()) != nullptr ||
        ManagerUtils::isBlank(variant.getColor()) ||
        ManagerUtils::isBlank(variant.getSize()) ||
        variant.getStockQuantity() < 0) {
        return false;
    }
    // [THEM] Kiem tra trung mau/size khi nap file
    if (variants.findIf(
        [&](const Variant& v) {
            return v.getProductID() == variant.getProductID() &&
                v.getColor() == variant.getColor() &&
                v.getSize() == variant.getSize();
        }
    ) != nullptr) {
        return false;
    }
    variants.pushBack(variant);
    if (number >= nextNumber) {
        nextNumber = number + 1;
    }
    return true;
}

// Tim theo ID
const Variant* VariantManager::findByID(
    const string& id) const {
    return variants.findIf(
        [&id](const Variant& variant) {
            return variant.getID() == id;
        }
    );
}

// Sua mau va size
bool VariantManager::updateVariant(
    const string& id,
    const string& color,
    const string& size) {
    Variant* variant = variants.findIf(
        [&id](const Variant& item) {
            return item.getID() == id;
        }
    );
    if (variant == nullptr ||
        !variant->getStatus() ||
        !ManagerUtils::canStore(color) || !ManagerUtils::canStore(size) || ManagerUtils::isBlank(color) ||
        ManagerUtils::isBlank(size)) {
        return false;
    }
    if (!productManager.isProductAvailable(
        variant->getProductID())) {
        return false;
    }

    // [THEM] Khong cho trung mau/size
    const Variant* duplicate = variants.findIf(
        [&](const Variant& other) {
            return other.getID() != id &&
                other.getProductID() ==
                    variant->getProductID() &&
                other.getColor() == color &&
                other.getSize() == size;
        }
    );
    if (duplicate != nullptr) {
        return false;
    }
    variant->setColor(color);
    variant->setSize(size);
    return true;
}

// Tang ton kho
bool VariantManager::increaseStock(
    const string& id, int quantity) {
    Variant* variant = variants.findIf(
        [&id](const Variant& item) {
            return item.getID() == id;
        }
    );
    if (variant == nullptr ||
        !variant->getStatus() ||
        !productManager.isProductAvailable(
            variant->getProductID())) {
        return false;
    }
    // [LUU Y] Model Variant tu kiem tra so luong
    return variant->increaseStock(quantity);
}

// Giam ton kho
bool VariantManager::decreaseStock(
    const string& id, int quantity) {
    Variant* variant = variants.findIf(
        [&id](const Variant& item) {
            return item.getID() == id;
        }
    );
    if (variant == nullptr ||
        !variant->getStatus() ||
        !productManager.isProductAvailable(
            variant->getProductID())) {
        return false;
    }
    return variant->decreaseStock(quantity);
}

// Kiem tra du ton kho
bool VariantManager::hasEnoughStock(
    const string& id, int quantity) const {
    const Variant* variant = findByID(id);
    if (variant == nullptr ||
        !variant->getStatus() ||
        quantity <= 0 ||
        !productManager.isProductAvailable(
            variant->getProductID())) {
        return false;
    }
    return variant->hasEnoughStock(quantity);
}

// Xoa mem bien the
bool VariantManager::deleteVariant(
    const string& id) {
    Variant* variant = variants.findIf(
        [&id](const Variant& item) {
            return item.getID() == id;
        }
    );
    if (variant == nullptr ||
        !variant->getStatus()) {
        return false;
    }
    variant->softDelete();
    return true;
}

// Khoi phuc bien the
bool VariantManager::restoreVariant(
    const string& id) {
    Variant* variant = variants.findIf(
        [&id](const Variant& item) {
            return item.getID() == id;
        }
    );
    if (variant == nullptr ||
        variant->getStatus()) {
        return false;
    }

    // [THEM] San pham phai con hoat dong
    if (!productManager.isProductAvailable(
        variant->getProductID())) {
        return false;
    }
    variant->restore();
    return true;
}

// [THEM] Kiem tra san pham co bien the
bool VariantManager::hasActiveVariantInProduct(
    const string& productID) const {
    return variants.findIf(
        [&](const Variant& variant) {
            return variant.getProductID() == productID &&
                variant.getStatus();
        }
    ) != nullptr;
}
// Lay danh sach
const DoublyLinkedList<Variant>&
VariantManager::getAll() const {
    return variants;
}

// [THEM 2] Kiem tra ca bien the va san pham cha
bool VariantManager::isVariantAvailable(
    const string& id
) const {
    const Variant* variant = findByID(id);

    return variant != nullptr &&
        variant->getStatus() &&
        productManager.isProductAvailable(
            variant->getProductID()
        );
}
