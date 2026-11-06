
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

        // Setter
        void setName(const string& name);
        void setPhone(const string& phone);
        void setPosition(const string& position);
        void setStatus(bool stat);
        void setAttendance(int attendance);
};

#endif
