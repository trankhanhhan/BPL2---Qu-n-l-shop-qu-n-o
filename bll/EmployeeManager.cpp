
#include "EmployeeManager.h"
#include "IDGenerator.h"
#include "ManagerUtils.h"
#include <climits>

using namespace std;

// Tim nhan vien de chinh sua
Employees* EmployeeManager::findMutable(
    const string& id) {

    return employees.findIf(
        [&](const Employees& employee) {
            return employee.getID() == id;
        }
    );
}

// Tim nhan vien theo ID
const Employees* EmployeeManager::findByID(
    const string& id) const {

    return employees.findIf(
        [&](const Employees& employee) {
            return employee.getID() == id;
        }
    );
}

// Them nhan vien da co ID
// Su dung khi doc du lieu tu file TXT
bool EmployeeManager::addExisting(
    const Employees& employee) {

    // Kiem tra thong tin
    if (ManagerUtils::isBlank(employee.getID()) ||
        ManagerUtils::isBlank(employee.getName()) ||
        ManagerUtils::isBlank(employee.getPhone()) ||
        ManagerUtils::isBlank(employee.getPosition()) ||
        employee.getAttendance() < 0) {
        return false;
    }

    // Kiem tra trung ID
    if (findByID(employee.getID()) != nullptr) {
        return false;
    }

    // Kiem tra trung so dien thoai
    bool duplicatePhone = false;

    employees.forEach(
        [&](const Employees& existing) {
            if (existing.getPhone() ==
                employee.getPhone()) {
                duplicatePhone = true;
            }
        }
    );

    if (duplicatePhone) {
        return false;
    }

    // Lay so thu tu tu ID
    int number = ManagerUtils::sequenceOf(
        employee.getID(), "NV"
    );

    if (number <= 0 || number == INT_MAX) {
        return false;
    }

    // Them vao danh sach
    employees.pushBack(employee);

    // Cap nhat bo dem ID
    if (number >= nextNumber) {
        nextNumber = number + 1;
    }

    return true;
}

// Tao nhan vien moi
bool EmployeeManager::createEmployee(
    const string& name,
    const string& phone,
    const string& position,
    string& newID) {

    // Kiem tra du lieu
    if (ManagerUtils::isBlank(name) ||
        ManagerUtils::isBlank(phone) ||
        ManagerUtils::isBlank(position) ||
        nextNumber == INT_MAX) {
        return false;
    }

    // Tao ID
    string id = IDGenerator::generate(
        "NV", nextNumber
    );

    if (id.empty() || findByID(id) != nullptr) {
        return false;
    }

    // Tao doi tuong nhan vien
    Employees employee(
        id,
        name,
        phone,
        position
    );

    // Them vao danh sach
    if (!addExisting(employee)) {
        return false;
    }

    newID = id;
    return true;
}

// Cap nhat thong tin nhan vien
bool EmployeeManager::updateEmployee(
    const string& id,
    const string& name,
    const string& phone,
    const string& position) {

    Employees* employee = findMutable(id);

    // Kiem tra nhan vien ton tai
    if (employee == nullptr ||
        !employee->getStatus()) {
        return false;
    }

    // Kiem tra thong tin moi
    if (ManagerUtils::isBlank(name) ||
        ManagerUtils::isBlank(phone) ||
        ManagerUtils::isBlank(position)) {
        return false;
    }

    // Kiem tra trung so dien thoai
    bool duplicatePhone = false;

    employees.forEach(
        [&](const Employees& existing) {
            if (existing.getID() != id &&
                existing.getPhone() == phone) {
                duplicatePhone = true;
            }
        }
    );

    if (duplicatePhone) {
        return false;
    }

    // Cap nhat thong tin
    employee->setName(name);
    employee->setPhone(phone);
    employee->setPosition(position);

    return true;
}

// Cap nhat cham cong
bool EmployeeManager::updateAttendance(
    const string& id,
    int attendance) {

    Employees* employee = findMutable(id);

    if (employee == nullptr ||
        !employee->getStatus() ||
        attendance < 0) {
        return false;
    }

    employee->setAttendance(attendance);
    return true;
}


// Xoa mem nhan vien
bool EmployeeManager::deleteEmployee(
    const string& id) {

    Employees* employee = findMutable(id);

    if (employee == nullptr ||
        !employee->getStatus()) {
        return false;
    }

    employee->setStatus(false);
    return true;
}

// Khoi phuc nhan vien
bool EmployeeManager::restoreEmployee(
    const string& id) {

    Employees* employee = findMutable(id);

    if (employee == nullptr ||
        employee->getStatus()) {
        return false;
    }

    employee->setStatus(true);
    return true;
}


// Lay danh sach tat ca nhan vien
const DoublyLinkedList<Employees>&
EmployeeManager::getAll() const {

    return employees;
}
