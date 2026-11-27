#include "test_support.h"
#include "../bll/ShopManager.h"

void test_audit_log() {
    TestDirectory temp;
    std::filesystem::copy(fixtureDirectory,temp.path,std::filesystem::copy_options::recursive);
    ShopManager shop(temp.path);
    string id;
    CHECK(shop.initialize() && shop.setupAdmin("Admin","0901111111","root","sample","sample") && shop.login("root","sample"));
    CHECK(shop.createImport(id) && !shop.completeImport(id) && shop.cancelImport(id));
    CHECK(shop.history(id).size()==2 && shop.history(id,shop.getCurrentEmployeeID(),"","",TransactionAction::Cancelled,TransactionType::Import).size()==1);
    CHECK(shop.saveAll() && shop.loadAll() && shop.login("root","sample") && shop.history(id).size()==2);
}
