
#include "CategoryManager.h"
#include "IDGenerator.h"
#include "ManagerUtils.h"
#include <climits>

// Constructor
CategoryManager::CategoryManager() {
    nextNumber = 1;
}

// Them danh muc
bool CategoryManager::addCategory(
    const string& name, string& newID) {
    if (!ManagerUtils::canStore(name) || ManagerUtils::isBlank(name) || categories.findIf([&](const Category& c) { return c.getName() == name; }) ||
        nextNumber == INT_MAX) {
        return false;
    }

    //Su dung IDGenerator co san
    string id = IDGenerator::generate("DM", nextNumber);
    if (id.empty() || findByID(id) != nullptr) {
        return false;
    }
    Category category(id, name);
    categories.pushBack(category);
    nextNumber++;
    newID = id;
    return true;
}

//Nap du lieu cu tu TXT
bool CategoryManager::addExisting(
    const Category& category) {
    int number = ManagerUtils::sequenceOf(
        category.getID(), "DM"
    );
    if (number <= 0 || number == INT_MAX ||
        ManagerUtils::isBlank(category.getName()) ||
        categories.findIf([&](const Category& c) { return c.getName() == category.getName(); }) ||
        findByID(category.getID()) != nullptr) {
        return false;
    }
    categories.pushBack(category);
    //Khong tai su dung ID da xoa mem
    if (number >= nextNumber) {
        nextNumber = number + 1;
    }
    return true;
}

// Tim theo ID
const Category* CategoryManager::findByID(
    const string& id) const {
    return categories.findIf(
        [&id](const Category& category) {
            return category.getID() == id;
        }
    );
}

// Sua ten danh muc
bool CategoryManager::updateCategory(
    const string& id, const string& newName) {
    if (!ManagerUtils::canStore(newName) || ManagerUtils::isBlank(newName) || categories.findIf([&](const Category& c) {
        return c.getID() != id && c.getName() == newName;
    })) {
        return false;
    }
    //Su dung findIf ban tra ve T*
    Category* category = categories.findIf(
        [&id](const Category& item) {
            return item.getID() == id;
        }
    );
    if (category == nullptr ||
        !category->getStatus()) {
        return false;
    }
    category->setName(newName);
    return true;
}

// Xoa mem
bool CategoryManager::deleteCategory(
    const string& id) {
    Category* category = categories.findIf(
        [&id](const Category& item) {
            return item.getID() == id;
        }
    );
    if (category == nullptr ||
        !category->getStatus()) {
        return false;
    }
    //Khong xoa Node
    category->softDelete();
    return true;
}

// Khoi phuc
bool CategoryManager::restoreCategory(
    const string& id) {
    Category* category = categories.findIf(
        [&id](const Category& item) {
            return item.getID() == id;
        }
    );
    if (category == nullptr ||
        category->getStatus()) {
        return false;
    }
    category->restore();
    return true;
}

// Lay danh sach
const DoublyLinkedList<Category>&
CategoryManager::getAll() const {
    return categories;
}
