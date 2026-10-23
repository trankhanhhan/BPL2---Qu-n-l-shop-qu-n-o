#include"Category.h"

//Constructor
Category::Category() 
    : categoryID(""), categoryName(""), status(true) {}

Category:: Category(const string& categoryID, const string& categoryName) 
    : categoryID(categoryID), categoryName(categoryName), status(true) {}

//Getter
string Category::getID() const {
    return categoryID;
}

string Category::getName() const {
    return categoryName;
}

bool Category::getStatus() const {
    return status;
}

//Setter
void Category::setName (const string& name) {
    categoryName = name;
}

//Soft Delete
void Category::softDelete() {
    status = false;
}

//Restore
void Category::restore() {
    status = true;
}
