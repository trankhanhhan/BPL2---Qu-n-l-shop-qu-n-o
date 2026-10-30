#include "Variant.h"
#include<limits>

Variant::Variant()
    : variantID(""),
    productID(""),
    color(""),
    size(""),
    stockQuantity(0),
    status(true) {}

Variant::Variant(const string& id,
                const string& productID,
                const string& color,
                const string&  size,
                int stockQuantit) 
    : variantID(id),
    productID(productID),
    color(color),
    size(size),
    stockQuantity(stockQuantity >= 0 ? stockQuantity : 0),
    status(true) {}

//Getter
string Variant::getID() const {
    return variantID;
}

string Variant::getProductID() const {
    return productID;
}

string Variant::getColor() const {
    return color;
}

string Variant::getSize() const {
    return size;
}

int Variant::getStockQuantity() const {
    return stockQuantity;
}

bool Variant::getStatus() const {
    return status;
}

//Setter
void Variant::setColor(const string& newColor) {
    color = newColor;
}

void Variant::setSize(const string& newSize) {
    size = newSize;
}

//Increase Quantity
bool Variant::increaseStock(int quantity) {
    if(quantity <=0) {
        return false;
    }
    if(quantity > numeric_limits<int>::max() - stockQuantity) {
        return false;
    }
    stockQuantity += quantity;
    return true;
}

//Storage Detect
bool Variant::hasEnoughStock(int quantity) const {
    return status && quantity >0 && stockQuantity >= quantity;
}

//Decrease Quantity
bool Variant::decreaseStock(int quantity) {
    if(!hasEnoughStock(quantity)){
        return false;
    }
    stockQuantity -= quantity;
    return true;
}

//Soft Delete
void Variant::softDelete() {
    status = false;
}

void Variant::restore() {
    status = true;
}
