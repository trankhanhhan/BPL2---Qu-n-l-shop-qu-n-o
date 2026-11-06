#include "invoice_detail.h"
#include <cmath>

// Constructor mac dinh
InvoiceDetail::InvoiceDetail() {
    invoice_detailID = "";
    invoiceID = "";
    variantID = "";
    quantity = 0;
    unitPrice = 0.0;
    totalPrice = 0.0;
}

// Constructor co tham so
InvoiceDetail::InvoiceDetail(const string& invoice_detailID, const string& invoiceID, const string& variantID, int quantity, double unitPrice) 
{
    this->invoice_detailID = invoice_detailID;
    this->invoiceID = invoiceID;
    this->variantID = variantID;
    this->quantity = (quantity > 0) ? quantity : 0;;
    this->unitPrice =  (std::isfinite(unitPrice) && unitPrice >= 0) ? unitPrice : 0.0;
    this->totalPrice = round(this->quantity * this->unitPrice * 100.0) / 100.0; // Tính tổng giá trị và làm tròn đến 2 chữ số thập phân
}


