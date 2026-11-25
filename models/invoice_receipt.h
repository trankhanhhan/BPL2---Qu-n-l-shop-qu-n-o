
#ifndef INVOICE_RECEIPT_H
#define INVOICE_RECEIPT_H

#include <string>
#include "invoice_detail.h"
#include "../structures/double_linked_list.h"

using namespace std;

enum class InvoiceStatus {
    Draft,
    Completed,
    Cancelled
};

class InvoiceReceipt {
private:
    string invoiceID;
    string invoiceDate;
    string customerID;
    string employeeID;

    DoublyLinkedList<InvoiceDetail> details;
    InvoiceStatus status;

public:
    // Constructor
    InvoiceReceipt();

    InvoiceReceipt(
        const string& invoiceID,
        const string& invoiceDate,
        const string& customerID,
        const string& employeeID
    );

    // Getter
    string getID() const;
    string getInvoiceDate() const;
    string getCustomerID() const;
    string getEmployeeID() const;

    long long getTotalAmount() const;
    InvoiceStatus getStatus() const;

    const DoublyLinkedList<InvoiceDetail>&
    getDetails() const;

    // Setter
    void setInvoiceDate(const string& invoiceDate);
    void setCustomerID(const string& customerID);
    void setEmployeeID(const string& employeeID);

    // Xu ly chi tiet
    bool addDetail(const InvoiceDetail& detail);
    bool removeDetail(const string& detailID);

    const InvoiceDetail* findDetail(
        const string& detailID
    ) const;

    // Calculate
    long long calculateTotal() const;

    // Status
    bool complete();
    bool cancel();
};

#endif
