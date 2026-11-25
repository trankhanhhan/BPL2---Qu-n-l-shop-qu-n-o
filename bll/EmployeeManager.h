
#ifndef EMPLOYEE_MANAGER_H
#define EMPLOYEE_MANAGER_H

#include <string>
#include "../models/Employees.h"
#include "../structures/double_linked_list.h"

class EmployeeManager {
private:
    DoublyLinkedList<Employees> employees;
    int nextNumber = 1;

    // Tim nhan vien de chinh sua
    Employees* findMutable(const std::string& id);

public:
    // Them nhan vien moi
    bool createEmployee(
        const std::string& name,
        const std::string& phone,
        const std::string& position,
        std::string& newID
    );

    // Them nhan vien tu file TXT
    bool addExisting(const Employees& employee);

    // Tim nhan vien theo ID
    const Employees* findByID(
        const std::string& id
    ) const;

    // Cap nhat thong tin nhan vien
    bool updateEmployee(
        const std::string& id,
        const std::string& name,
        const std::string& phone,
        const std::string& position
    );

    // Cap nhat cham cong
    bool updateAttendance(
        const std::string& id,
        int attendance
    );

    // Xoa mem nhan vien
    bool deleteEmployee(const std::string& id);

    // Khoi phuc nhan vien
    bool restoreEmployee(const std::string& id);

    // Lay danh sach nhan vien
    const DoublyLinkedList<Employees>& getAll() const;
};

#endif
