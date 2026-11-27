#pragma once
#include "../filehandler/FileHandler.h"

class CustomerManager {
public:
    explicit CustomerManager(FileHandler::Data& source) : data(source) {}
    bool add(const string& name, const string& phone, const string& address, string& id);
    bool update(const string& id, const string& name, const string& phone, const string& address);
    bool setActive(const string& id, bool active);
private:
    FileHandler::Data& data;
};

class EmployeeManager {
public:
    explicit EmployeeManager(FileHandler::Data& source) : data(source) {}
    Employees* findByID(const string& id);
    bool add(const string& name, const string& phone, const string& role, string& id);
    bool update(const string& id, const string& name, const string& phone, const string& role);
    bool setActive(const string& id, bool active);
    bool setAttendance(const string& id, int days);
private:
    FileHandler::Data& data;
};
