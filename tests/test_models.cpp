#include "test_support.h"

void test_models() {
    ImportDetail purchase("CTPN001","BT001",3,12000);
    CHECK(!purchase.setQuantity(0) && purchase.calculateTotal()==36000);
    InvoiceDetail sale("CTHD001","HD001","BT001",2,15000);
    CHECK(!sale.setUnitPrice(-1) && sale.setQuantity(3) && sale.getTotalPrice()==45000);
    InvoiceReceipt receipt("HD001","2026-11-27","KH001","NV001");
    CHECK(!receipt.complete() && receipt.addDetail(sale) && !receipt.addDetail(sale));
    CHECK(receipt.getTotalAmount()==45000 && receipt.complete() && !receipt.removeDetail("CTHD001"));
    CHECK(receipt.voidCompleted() && !receipt.voidCompleted());
    bool rejected=false;
    try { InvoiceDetail invalid("","","",0,-1); } catch(const std::invalid_argument&) { rejected=true; }
    CHECK(rejected);
}
