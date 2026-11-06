
#ifndef INVOICE_RECEIPT_H
#define INVOICE_RECEIPT_H

#include <string>
using namespace std;

class InvoiceReceipt
{
    private:
        string invoiceID;
        string invoiceDate;
        string customerID;
        string employeeID;
        double totalAmount;

    public:
        // Constructor
        InvoiceReceipt();

        InvoiceReceipt(const string& invoiceID,
                       const string& invoiceDate,
                       const string& customerID,
                       const string& employeeID);

        // Getter
        string getID() const;
        string getInvoiceDate() const;
        string getCustomerID() const;
        string getEmployeeID() const;
        double getTotalAmount() const;

        // Setter
        void setInvoiceDate(const string& invoiceDate);
        void setCustomerID(const string& customerID);
        void setEmployeeID(const string& employeeID);
        void setTotalAmount(double totalAmount);
};

#endif
