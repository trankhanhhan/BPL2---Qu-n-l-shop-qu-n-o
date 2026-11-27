#ifndef VARIANT_H
#define VARIANT_H

#include<string>
using namespace std;

class Variant {
    friend class VariantManager;
    private:
        string variantID;
        string productID;
        string color;
        string size;
        int stockQuantity;
        bool status;
    public:
        Variant();
        Variant(const string& id,
                const string& productID,
                const string& color,
                const string& size,
                int stockQuantity);
        //Getter
        string getID() const;
        string getProductID() const;
        string getColor() const;
        string getSize() const;
        int getStockQuantity() const;
        bool getStatus() const;
        //Setter
        void setColor(const string& newColor);
        void setSize(const string& newSize);
        //Storage
        bool increaseStock(int Quantity);
        bool decreaseStock(int Quantity);
        bool hasEnoughStock(int Quantity) const;
        //Soft Delete & Restore
        void softDelete();
        void restore();
};

#endif
