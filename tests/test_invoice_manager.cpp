#include "test_support.h"
#include "../bll/InvoiceManager.h"

void test_invoice_manager() {
    auto data=readFixture();
    InvoiceManager manager(*data);
    string line;
    CHECK(!manager.create("HD001","2026-11-27","KH001","NV001"));
    CHECK(!manager.create("HD004","2026-11-27","KH999","NV001"));
    CHECK(manager.create("HD004","2026-11-27","KH001","NV001"));
    CHECK(!manager.addLine("HD004","BT001",9,line));
    CHECK(manager.addLine("HD004","BT001",2,line) && manager.editLine("HD004",line,3));
    CHECK(manager.complete("HD004") && data->variants.findByID("BT001")->getStockQuantity()==5);
    CHECK(manager.cancel("HD004") && !manager.cancel("HD004") && data->variants.findByID("BT001")->getStockQuantity()==8);
}
