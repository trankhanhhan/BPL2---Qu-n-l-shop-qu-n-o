
#ifndef EMPLOYEES_H
#define EMPLOYEES_H

#include <string>
using namespace std;

class Employees
{
    private:
        string employeeID;
        string employeeName;
        string employeePhone;
        string position;
        bool status;
        int attendance;
        string username;
        string passwordHash;

    public:
        // Constructor
        Employees();

        Employees(const string& id,
                  const string& name,
                  const string& phone,
                  const string& position);

        // Getter
        string getID() const;
        string getName() const;
        string getPhone() const;
        string getPosition() const;
        bool getStatus() const;
        int getAttendance() const;

        const string& getUsername() const { return username; }
        const string& getPasswordHash() const { return passwordHash; }
        void setUsername(const string& value) { username = value; }
        void setPasswordHash(const string& value) { passwordHash = value; }

        // Setter
        void setName(const string& name);
        void setPhone(const string& phone);
        void setPosition(const string& position);
        void setStatus(bool stat);
        void setAttendance(int attendance);
};

#endif
