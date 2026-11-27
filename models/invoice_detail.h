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
        double unitPrice;
        double totalPrice;
    public:
        InvoiceDetail();
        InvoiceDetail(const string& invoice_detailID, const string& invoiceID, const string& variantID, int quantity, double unitPrice);
        // Getter
        string getInvoice_detailID() const;
        string getInvoiceID() const;
        string getVariantID() const;
        int getQuantity() const;
        double getUnitPrice() const;
        double getTotalPrice() const;
        // Setter
        bool setQuantity(int newQuantity);
        bool setUnitPrice(double newUnitPrice);
};

#endif
