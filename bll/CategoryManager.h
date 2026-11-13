
#ifndef CATEGORY_MANAGER_H
#define CATEGORY_MANAGER_H

#include <string>
#include "../models/Category.h"
#include "../structures/double_linked_list.h"

using namespace std;

class CategoryManager {
    private:
        DoublyLinkedList<Category> categories;
        int nextNumber;
    public:
        CategoryManager();
        // Them danh muc va tu tao ID
        bool addCategory(const string& name,
                        string& newID);
        // [THEM] Nap danh muc tu file TXT sau nay
        bool addExisting(const Category& category);
        // Tim kiem
        const Category* findByID(const string& id) const;
        // Cap nhat
        bool updateCategory(const string& id,
                            const string& newName);
        // Xoa mem
        bool deleteCategory(const string& id);
        // Khoi phuc
        bool restoreCategory(const string& id);
        // Lay danh sach
        const DoublyLinkedList<Category>& getAll() const;
    };

#endif
