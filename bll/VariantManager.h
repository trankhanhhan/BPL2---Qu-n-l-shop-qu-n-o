
#ifndef VARIANT_MANAGER_H
#define VARIANT_MANAGER_H

#include <string>
#include "../models/Variant.h"
#include "../structures/double_linked_list.h"
#include "ProductManager.h"

using namespace std;

class VariantManager {
    private:
        DoublyLinkedList<Variant> variants;
        const ProductManager& productManager;
        int nextNumber;
    public:
        VariantManager(const ProductManager& products);
        bool addVariant(
            const string& productID,
            const string& color,
            const string& size,
            int stockQuantity,
            string& newID
        );
        // [THEM] Nap du lieu cu
        bool addExisting(const Variant& variant);
        const Variant* findByID(const string& id) const;
        bool updateVariant(
            const string& id,
            const string& color,
            const string& size
        );
        // Quan ly ton kho
        bool increaseStock(const string& id, int quantity);
        bool decreaseStock(const string& id, int quantity);
        bool hasEnoughStock(const string& id, int quantity) const;
        // Xoa mem, khoi phuc
        bool deleteVariant(const string& id);
        bool restoreVariant(const string& id);
        // [THEM] Kiem tra san pham co bien the
        bool hasActiveVariantInProduct(
            const string& productID
        ) const;
        const DoublyLinkedList<Variant>& getAll() const;
};

#endif
