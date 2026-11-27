#include "test_support.h"
#include "../bll/ShopManager.h"

void test_integration() {
    TestDirectory temp;
    std::filesystem::copy(fixtureDirectory,temp.path,std::filesystem::copy_options::recursive);
    ShopManager shop(temp.path);
    CHECK(shop.initialize() && shop.setupAdmin("Admin","0901111111","root","sample","sample") && shop.login("root","sample"));
    string receipt,detail,invoice,last;
    CHECK(shop.createImport(receipt) && shop.addImportLine(receipt,"BT001",128,70000,detail) && shop.completeImport(receipt));
    for (int i=0;i<128;++i) {
        CHECK(shop.createInvoice("KH001",invoice) && invoice!=last);
        CHECK(shop.addInvoiceLine(invoice,"BT001",1,detail) && shop.completeInvoice(invoice));
        last=invoice;
    }
    CHECK(!shop.cancelImport(receipt) && shop.shutdown() && shop.initialize() && shop.login("root","sample"));
    CHECK(shop.invoices().size()==131 && shop.invoices(last).size()==1);
    CHECK(shop.variants("","","","BT001").findIf([](const Variant& v){return v.getStockQuantity()==8;}));
    CHECK(shop.createInvoice("KH001",invoice) && invoice!=last);
}
