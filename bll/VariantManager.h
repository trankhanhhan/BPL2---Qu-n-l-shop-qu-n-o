
#ifndef VARIANT_MANAGER_H
#define VARIANT_MANAGER_H

#include <string>
#include <climits>
#include "../models/Variant.h"
#include "../structures/double_linked_list.h"
#include "ProductManager.h"

using namespace std;

enum class StockOperation { Receive, Sell, CancelImport, CancelSale };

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
        // Tinh so du cho moi bien the truoc khi ghi bat ky thay doi nao.
        template<class Detail>
        bool applyDocument(const DoublyLinkedList<Detail>& details, StockOperation operation) {
            struct Balance { Variant* variant; int quantity; };
            DoublyLinkedList<Balance> balances;
            bool increase = operation == StockOperation::Receive || operation == StockOperation::CancelSale;
            bool reversal = operation == StockOperation::CancelImport || operation == StockOperation::CancelSale;
            bool valid = !details.empty();

            // Buoc 1: tinh ton du kien. Nhieu dong cung mau va size dung chung mot so du.
            details.forEach([&](const Detail& line) {
                if (!valid) return;
                auto id = line.getVariantID();
                auto variant = variants.findIf([&](const Variant& v) { return v.getID() == id; });
                int count = line.getQuantity();
                if (!variant || count <= 0 || (!reversal && !isVariantAvailable(id))) {
                    valid = false;
                    return;
                }
                auto balance = balances.findIf([&](const Balance& b) { return b.variant == variant; });
                int current = balance ? balance->quantity : variant->stockQuantity;
                int updated;
                if (increase) {
                    if (count > INT_MAX - current) {
                        valid = false;
                        return;
                    }
                    updated = current + count;
                } else {
                    if (count > current) {
                        valid = false;
                        return;
                    }
                    updated = current - count;
                }
                if (balance) balance->quantity = updated;
                else balances.pushBack({variant, updated});
            });
            if (!valid) return false;

            // Buoc 2: tat ca cac dong deu hop le, luc nay moi ghi vao kho.
            balances.forEach([](const Balance& b) {
                b.variant->stockQuantity = b.quantity;
            });
            return true;
        }
        // Xoa mem, khoi phuc
        bool deleteVariant(const string& id);
        bool restoreVariant(const string& id);
        // [THEM] Kiem tra san pham co bien the
        bool hasActiveVariantInProduct(
            const string& productID
        ) const;
        const DoublyLinkedList<Variant>& getAll() const;
        // [THEM 2] Kiem tra bien the co kha dung
        bool isVariantAvailable(const string& id) const;
};

#endif
