#include "Customers.h"

Customer :: Customer() {

    customerID = "";
    customerName = "";
    customerPhone = "";
    customerAddress = "";
    loyaltyPoints = 0;
    status = true;  
}

// Constructor có tham số
Customer :: Customer(const string& id, const string& name, const string& phone, const string& address) {
    customerID = id;
    customerName = name;
    customerPhone = phone;
    customerAddress = address;
    loyaltyPoints = 0;
    status = true;  
}

// Getter
string Customer :: getID() const {
    return customerID;
}

string Customer  :: getName() const {
    return customerName;
}

string Customer :: getPhone() const {
    return customerPhone;
}

string Customer :: getAddress() const {
    return customerAddress;
}

int Customer :: getLoyaltyPoints() const {
    return loyaltyPoints;
}

bool Customer :: getStatus() const {
    return status;
}

// Setter
void Customer :: setName(const string& name) {
    customerName = name;
}           

void Customer ::setPhone(const string& phone) {
    customerPhone = phone;
}

void Customer :: setAddress(const string& address) {
    customerAddress = address;
}

void Customer :: setLoyaltyPoints(int points) {
    if (points >= 0) {
        loyaltyPoints = points;
    }
}

void Customer :: setStatus(bool stat) {
    status = stat;
}

