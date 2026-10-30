#include "import_detail.h"
#include <cmath>
#include <stdexcept>

ImportDetail::ImportDetail()
    : importDetailID(""),
    variantID(""),
    quantity(0),
    importPrice(0) {}

ImportDetail::ImportDetail(
        const string& id,
        const string& variantID,
        int quantity,
        double importPrice) 
        : importDetailID(id),
        variantID(variantID),
        quantity(0),
        importPrice(0) {
            if (id.empty() || variantID.empty() || quantity <= 0 || !isfinite(importPrice) || importPrice < 0 || !isfinite(quantity * importPrice)) {
            throw invalid_argument("Invalid import detail");
        }
        this->quantity = quantity;
        this->importPrice = importPrice;
        }

//Getter
std::string ImportDetail::getID() const {
    return importDetailID;
}

std::string ImportDetail::getVariantID() const {
    return variantID;
}

int ImportDetail::getQuantity() const {
    return quantity;
}

double ImportDetail::getImportPrice() const {
    return importPrice;
}

//Setter
bool ImportDetail::setQuantity(int newQuantity) {
    if (newQuantity <= 0 || !isfinite(newQuantity * importPrice)) {
        return false;
    }
    quantity = newQuantity;
    return true;
}

bool ImportDetail::setImportPrice(double price) {
    if (!isfinite(price) || price < 0 || !isfinite(quantity * price)) {
        return false;
    }
    importPrice = price;
    return true;
}

//Calculate
double ImportDetail::calculateTotal() const {
    return quantity * importPrice;
}