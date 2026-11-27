#include "test_support.h"
#include "../bll/ShopManager.h"

void test_permissions() {
    TestDirectory temp;
    std::filesystem::copy(fixtureDirectory,temp.path,std::filesystem::copy_options::recursive);
    ShopManager shop(temp.path);
    string staff, id;
    CHECK(shop.initialize() && shop.setupAdmin("Admin","0901111111","root","sample","sample"));
    CHECK(shop.login("root","sample") && shop.addEmployee("An","0901111112","EMPLOYEE","staff","worker",staff));
    CHECK(shop.createInvoice("KH001",id) && shop.login("staff","worker"));
    CHECK(!shop.cancelInvoice(id) && !shop.setDraftCustomer(id,"KH001"));
    CHECK(!shop.createImport(id) && !shop.addCategory("Test",id) && shop.history().empty());
    CHECK(shop.createInvoice("KH001",id) && shop.cancelInvoice(id));
}
