#include"Product.h"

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
                long long importPrice,
                long long salePrice)
    : productID(id),
    productName(name),
    categoryID(categoryID),
    brand(brand),
    material(material),
    importPrice(0),
    salePrice(0),
    status(true) {
        setImportPrice(importPrice);
        setSalePrice(salePrice);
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

long long Product::getImportPrice() const {
    return importPrice;
}

long long Product::getSalePrice() const {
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

bool Product::setImportPrice(long long price) {
    if (price < 0) {
        return false;
    }
    importPrice = price;
    return true;
}

bool Product::setSalePrice(long long price) {
    if(price < 0) {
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
