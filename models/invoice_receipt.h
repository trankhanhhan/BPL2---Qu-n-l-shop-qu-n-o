
#ifndef INVOICE_RECEIPT_H
#define INVOICE_RECEIPT_H

#include <string>
#include "invoice_detail.h"
#include "../structures/double_linked_list.h"
enum class InvoiceStatus { Draft, Completed, Cancelled };
using namespace std;

class InvoiceReceipt
{
    private:
        string invoiceID;
        string invoiceDate;
        string customerID;
        string employeeID;
        double totalAmount;
        InvoiceStatus status = InvoiceStatus::Draft;
        DoublyLinkedList<InvoiceDetail> details;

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
        InvoiceStatus getStatus() const { return status; }
        const DoublyLinkedList<InvoiceDetail>& getDetails() const { return details; }
        bool addDetail(const InvoiceDetail& detail);
        bool editDetail(const string& id, int count);
        bool removeDetail(const string& id);
        bool voidCompleted();
        bool complete();
        bool cancel();

        // Setter
        void setInvoiceDate(const string& invoiceDate);
        void setCustomerID(const string& customerID);
        void setEmployeeID(const string& employeeID);
        bool setTotalAmount(double totalAmount);
};

#endif
