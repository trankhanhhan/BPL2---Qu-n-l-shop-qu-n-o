#ifndef CUSTOMER_H
#define CUSTOMER_H

#include <string>
using namespace std;

class Customer 
{
    private:
        string customerID;
        string customerName;
        string customerPhone;
        string customerAddress;
        int loyaltyPoints;
        bool status;

    public:
        // Constructor
        Customer();

        Customer (const string& id, const string& name, const string& phone, const string& address);

        // getter: lấy thông tin khách hàng
        string getID() const;
        string getName() const;
        string getPhone() const;
        string getAddress() const;
        int getLoyaltyPoints() const;
        bool getStatus() const;

        // setter: cập nhật thông tin khách hàng
        void setName(const string& name);
        void setPhone(const string& phone);
        void setAddress(const string& address);
        void setLoyaltyPoints(int points);
        void setStatus(bool stat);
};

#endif