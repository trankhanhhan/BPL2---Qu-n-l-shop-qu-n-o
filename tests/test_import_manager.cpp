#include "test_support.h"

void test_import_manager() {
    auto data=readFixture();
    auto& manager=data->imports;
    string id,line;
    CHECK(manager.createReceipt("2026-11-27",id) && !manager.completeReceipt(id));
    CHECK(!manager.addDetail(id,"BT999",5,10,line));
    CHECK(manager.addDetail(id,"BT001",5,10,line) && !manager.addDetail(id,"BT001",1,10,line));
    CHECK(manager.completeReceipt(id) && data->variants.findByID("BT001")->getStockQuantity()==13);
    CHECK(manager.cancelReceipt(id) && data->variants.findByID("BT001")->getStockQuantity()==8);
    CHECK(!manager.cancelReceipt(id));
}
