
#ifndef INVOICE_DETAIL_H
#define INVOICE_DETAIL_H

#include <string>

using namespace std;

class InvoiceDetail {
private:
    string invoice_detailID;
    string invoiceID;
    string variantID;
    int quantity;
    long long unitPrice;

public:
    // Constructor
    InvoiceDetail();

    InvoiceDetail(
        const string& invoice_detailID,
        const string& invoiceID,
        const string& variantID,
        int quantity,
        long long unitPrice
    );

    // Getter
    string getID() const;
    string getInvoice_detailID() const;
    string getInvoiceID() const;
    string getVariantID() const;
    int getQuantity() const;
    long long getUnitPrice() const;
    long long getTotalPrice() const;

    // Setter
    bool setQuantity(int newQuantity);
    bool setUnitPrice(long long newUnitPrice);

    // Calculate
    long long calculateTotal() const;
};

#endif
