
#ifndef PRODUCT_MANAGER_H
#define PRODUCT_MANAGER_H

#include <string>
#include "../models/Product.h"
#include "../structures/double_linked_list.h"
#include "CategoryManager.h"

using namespace std;

class ProductManager {
    private:
        DoublyLinkedList<Product> products;
        const CategoryManager& categoryManager;
        int nextNumber;
    public:
        ProductManager(const CategoryManager& categories);
        bool addProduct(
            const string& name,
            const string& categoryID,
            const string& brand,
            const string& material,
            long long importPrice,
            long long salePrice,
            string& newID
        );
        //Nap du lieu cu
        bool addExisting(const Product& product);
        const Product* findByID(const string& id) const;
        bool updateProduct(
            const string& id,
            const string& name,
            const string& categoryID,
            const string& brand,
            const string& material,
            long long importPrice,
            long long salePrice
        );
        bool deleteProduct(const string& id);
        bool restoreProduct(const string& id);
        //Kiem tra san pham duoc su dung
        bool isProductAvailable(const string& id) const;
        //Kiem tra danh muc co san pham
        bool hasActiveProductInCategory(
            const string& categoryID
        ) const;
        //Loc san phaam theo danh muc
        template <typename Func>
        void forEachByCategory(
            const string& categoryID,
            Func visit
        ) const {
            products.forEach(
                [&](const Product& p) {
                    if (p.getStatus() &&
                        p.getCategoryID() == categoryID &&
                        isProductAvailable(p.getID())) {
                        visit(p);
                    }
                }
            );
        }
        const DoublyLinkedList<Product>& getAll() const;
};

#endif
