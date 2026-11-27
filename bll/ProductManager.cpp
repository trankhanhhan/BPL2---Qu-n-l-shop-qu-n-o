
#include "ProductManager.h"
#include "IDGenerator.h"
#include "ManagerUtils.h"
#include <climits>
#include <cmath>

// Constructor
ProductManager::ProductManager(
    const CategoryManager& categories)
    : categoryManager(categories), nextNumber(1) {}

// Them san pham
bool ProductManager::addProduct(
    const string& name,
    const string& categoryID,
    const string& brand,
    const string& material,
    double importPrice,
    double salePrice,
    string& newID) {

    // [THEM] Kiem tra danh muc
    const Category* category =
        categoryManager.findByID(categoryID);
    if (!ManagerUtils::canStore(name) || !ManagerUtils::canStore(brand) || !ManagerUtils::canStore(material) || ManagerUtils::isBlank(name) ||
        category == nullptr ||
        !category->getStatus() ||
        !std::isfinite(importPrice) ||
        !std::isfinite(salePrice) ||
        importPrice < 0 || salePrice < 0 ||
        nextNumber == INT_MAX) {
        return false;
    }
    string id = IDGenerator::generate("SP", nextNumber);
    if (id.empty() || findByID(id) != nullptr) {
        return false;
    }
    Product product(
        id, name, categoryID,
        brand, material, importPrice, salePrice
    );
    products.pushBack(product);
    nextNumber++;
    newID = id;
    return true;
}

// [THEM] Nap san pham da luu
bool ProductManager::addExisting(
    const Product& product) {
    int number = ManagerUtils::sequenceOf(
        product.getID(), "SP"
    );
    const Category* category =
        categoryManager.findByID(product.getCategoryID());
    if (number <= 0 || number == INT_MAX ||
        category == nullptr ||
        ManagerUtils::isBlank(product.getName()) ||
        !std::isfinite(product.getImportPrice()) ||
        !std::isfinite(product.getSalePrice()) ||
        product.getImportPrice() < 0 ||
        product.getSalePrice() < 0 ||
        findByID(product.getID()) != nullptr) {
        return false;
    }
    // [LUU Y] Cho phep nap san pham da xoa mem
    products.pushBack(product);
    if (number >= nextNumber) {
        nextNumber = number + 1;
    }
    return true;
}

// Tim theo ID
const Product* ProductManager::findByID(
    const string& id) const {
    return products.findIf(
        [&id](const Product& product) {
            return product.getID() == id;
        }
    );
}

// Cap nhat san pham
bool ProductManager::updateProduct(
    const string& id,
    const string& name,
    const string& categoryID,
    const string& brand,
    const string& material,
    double importPrice,
    double salePrice) {
    const Category* category =
        categoryManager.findByID(categoryID);
    if (!ManagerUtils::canStore(name) || !ManagerUtils::canStore(brand) || !ManagerUtils::canStore(material) || ManagerUtils::isBlank(name) ||
        category == nullptr ||
        !category->getStatus() ||
        !std::isfinite(importPrice) ||
        !std::isfinite(salePrice) ||
        importPrice < 0 || salePrice < 0) {
        return false;
    }
    Product* product = products.findIf(
        [&id](const Product& item) {
            return item.getID() == id;
        }
    );
    if (product == nullptr ||
        !product->getStatus()) {
        return false;
    }
    // [LUU Y] Kiem tra truoc, sau do moi sua
    product->setName(name);
    product->setCategoryID(categoryID);
    product->setBrand(brand);
    product->setMaterial(material);
    product->setImportPrice(importPrice);
    product->setSalePrice(salePrice);
    return true;
}

// Xoa mem
bool ProductManager::deleteProduct(
    const string& id) {
    Product* product = products.findIf(
        [&id](const Product& item) {
            return item.getID() == id;
        }
    );
    if (product == nullptr ||
        !product->getStatus()) {
        return false;
    }
    product->softDelete();
    return true;
}

// Khoi phuc
bool ProductManager::restoreProduct(
    const string& id) {
    Product* product = products.findIf(
        [&id](const Product& item) {
            return item.getID() == id;
        }
    );
    if (product == nullptr ||
        product->getStatus()) {
        return false;
    }
    // [THEM] Danh muc phai dang hoat dong
    const Category* category =
        categoryManager.findByID(product->getCategoryID());
    if (category == nullptr ||
        !category->getStatus()) {
        return false;
    }
    product->restore();
    return true;
}

// [THEM] Kiem tra hieu luc san pham
bool ProductManager::isProductAvailable(
    const string& id) const {
    const Product* product = findByID(id);
    if (product == nullptr ||
        !product->getStatus()) {
        return false;
    }
    const Category* category =
        categoryManager.findByID(product->getCategoryID());
    return category != nullptr && category->getStatus();
}

// [THEM] Kiem tra san pham theo danh muc
bool ProductManager::hasActiveProductInCategory(
    const string& categoryID) const {
    return products.findIf(
        [&](const Product& product) {
            return product.getCategoryID() == categoryID &&
                   product.getStatus();
        }
    ) != nullptr;
}

// Lay danh sach
const DoublyLinkedList<Product>&
ProductManager::getAll() const {
    return products;
}
