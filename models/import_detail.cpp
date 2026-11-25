#include "import_detail.h"
#include <climits>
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
        long long importPrice)
        : importDetailID(id),
        variantID(variantID),
        quantity(0),
        importPrice(0) {
            if (id.empty() || variantID.empty() || quantity <= 0 ||
                importPrice < 0 || importPrice > LLONG_MAX / quantity) {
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

long long ImportDetail::getImportPrice() const {
    return importPrice;
}

//Setter
bool ImportDetail::setQuantity(int newQuantity) {
    if (newQuantity <= 0 ||
        (importPrice > 0 && newQuantity > LLONG_MAX / importPrice)) {
        return false;
    }
    quantity = newQuantity;
    return true;
}

bool ImportDetail::setImportPrice(long long price) {
    if (price < 0 ||
        (quantity > 0 && price > LLONG_MAX / quantity)) {
        return false;
    }
    importPrice = price;
    return true;
}

//Calculate
long long ImportDetail::calculateTotal() const {
    return quantity * importPrice;
}