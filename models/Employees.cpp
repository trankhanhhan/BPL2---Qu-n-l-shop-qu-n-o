
#include "Employees.h"

// Constructor mac dinh
Employees::Employees() {
    employeeID = "";
    employeeName = "";
    employeePhone = "";
    position = "";
    status = true;
    attendance = 0;
}

// Constructor co tham so
Employees::Employees(const string& id,
                     const string& name,
                     const string& phone,
                     const string& position) {
    employeeID = id;
    username = id;
    employeeName = name;
    employeePhone = phone;
    this->position = position;
    status = true;
    attendance = 0;
}

// Getter
string Employees::getID() const {
    return employeeID;
}

string Employees::getName() const {
    return employeeName;
}

string Employees::getPhone() const {
    return employeePhone;
}

string Employees::getPosition() const {
    return position;
}

bool Employees::getStatus() const {
    return status;
}

int Employees::getAttendance() const {
    return attendance;
}

// Setter
void Employees::setName(const string& name) {
    employeeName = name;
}

void Employees::setPhone(const string& phone) {
    employeePhone = phone;
}

void Employees::setPosition(const string& position) {
    this->position = position;
}

void Employees::setStatus(bool stat) {
    status = stat;
}

void Employees::setAttendance(int attendance) {
    if (attendance >= 0) {
        this->attendance = attendance;
    }
}
