#include"Product.h"
#include<cmath>
#include <stdexcept>

Product::Product() 
    : productID(""), 
    productName(""), 
    categoryID(""), brand(""), 
    material(""), 
    importPrice(0), 
    salePrice(0), 
    status(true) {}

Product::Product(const string& id,
                const string& name,
                const string& categoryID,
                const string& brand,
                const string& material,
                double importPrice,
                double salePrice)
    : productID(id),
    productName(name),
    categoryID(categoryID),
    brand(brand),
    material(material),
    importPrice(0),
    salePrice(0),
    status(true) {
        if (!setImportPrice(importPrice) || !setSalePrice(salePrice)) {
            throw std::invalid_argument("Invalid product price");
        }
    }

//Getter
string Product::getID() const {
    return productID;
}

string Product::getName() const {
    return productName;
}

string Product::getCategoryID() const {
    return categoryID;
}

string Product::getBrand() const {
    return brand;
}

string Product::getMaterial() const {
    return material;
}

double Product::getImportPrice() const {
    return importPrice;
}

double Product::getSalePrice() const {
    return salePrice;
}

bool Product::getStatus() const {
    return status;
}

//Setter
void Product::setName(const string& name){
    productName = name;
}

void Product::setCategoryID(const string& id) {
    categoryID = id;
}

void Product::setBrand(const string& newBrand) {
    brand = newBrand;
}

void Product::setMaterial(const string&  newMaterial) {
    material = newMaterial;
}

bool Product::setImportPrice(double price) {
    if (!isfinite(price) || price < 0) {
        return false;
    }
    importPrice = price;
    return true;
}

bool Product::setSalePrice(double price) {
    if(!isfinite(price) || price < 0) {
        return false;
    }
    salePrice = price;
    return true;
}

//Soft Delete
void Product::softDelete() {
    status = false;
}

//Restore
void Product::restore() {
    status = true;
}  

