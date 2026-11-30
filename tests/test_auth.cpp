#include "test_support.h"
#include "../bll/ShopManager.h"
#include <filesystem>
#include <fstream>
namespace fs = std::filesystem;
void test_auth() {
    TestDirectory directory;
    const auto& temp=directory.path;


    fs::copy(fixtureDirectory,temp,fs::copy_options::recursive);
    // Dung dinh dang 6 truong de kiem tra nang cap ca du lieu cu.
    std::ofstream(temp/"employees.txt") << "NV001|Tran Anh|0911000001|ADMIN|10|1\n"
                                       << "NV002|Le Lan|0911000002|EMPLOYEE|5|1\n";
    ShopManager shop(temp);
    std::string error, id, invoice;
    CHECK(shop.initialize() && !shop.login("NV001","") && !shop.addCategory("Unauthorized",id));
    CHECK(shop.needsAdminSetup() && !shop.hasAdmin());
    ShopManager other(temp);
    CHECK(other.initialize() && other.needsAdminSetup());
    CHECK(!shop.setupAdmin("Admin","0911000003","Aa","first-secret","wrong"));
    CHECK(!shop.setupAdmin("Admin","0911000003","NV002","first-secret","first-secret"));
    CHECK(!shop.setupAdmin("Admin","bad","Aa","first-secret","first-secret"));
    CHECK(fs::create_directory(temp/".filehandler-tmp"));
    CHECK(!shop.setupAdmin("Admin","0911000003","Aa","first-secret","first-secret"));
    CHECK(shop.needsAdminSetup() && !shop.isLoggedIn());
    CHECK(fs::remove(temp/".filehandler-tmp"));
    CHECK(shop.setupAdmin("Admin","0911000003","Aa","first-secret","first-secret"));
    CHECK(shop.hasAdmin() && !shop.needsAdminSetup() && !shop.isLoggedIn());
    CHECK(!other.setupAdmin("Second","0900000000","again","new-secret","new-secret") && other.hasAdmin());
    CHECK(!shop.setupAdmin("Second","0900000000","again","new-secret","new-secret"));
    CHECK(shop.initialize() && !shop.login("Aa","wrong") && shop.login("Aa","first-secret"));
    CHECK(shop.isAdmin() && shop.getCurrentEmployeeID()=="NV003");
    CHECK(!shop.setEmployeeActive("NV003",false));
    CHECK(!shop.updateEmployee("NV003","Admin","0911000003","EMPLOYEE"));
    CHECK(shop.addEmployee("Nhan vien","0911000004","EMPLOYEE","cashier","staff-secret",id) && id=="NV004");
    CHECK(shop.login("cashier","staff-secret") && !shop.isAdmin());
    CHECK(!shop.addEmployee("Khac","0911000005","ADMIN","bad","bad",id));
    CHECK(shop.login("Aa","first-secret"));
    CHECK(shop.resetPassword("NV002","second-secret") && shop.renameUsername("NV002","BB"));
    CHECK(!shop.renameUsername("NV002","Aa"));
    CHECK(!shop.addEmployee("Duplicate","0911000003","EMPLOYEE","Aa","password",id));
    CHECK(shop.login("BB","second-secret") && !shop.isAdmin());
    CHECK(!shop.resetPassword("NV001","x") && !shop.renameUsername("NV001","new"));
    CHECK(!shop.addCategory("Forbidden",id) && !shop.setCustomerActive("KH001",false));
    CHECK(shop.createInvoice("KH001",invoice) && shop.cancelInvoice(invoice));
    CHECK(!shop.changePassword("wrong","next-secret") && shop.changePassword("second-secret","next-secret"));
    shop.logout();
    CHECK(!shop.isLoggedIn() && shop.getCurrentEmployeeID().empty() && !shop.createInvoice("KH001",invoice));
    CHECK(!shop.login("BB","second-secret") && shop.login("BB","next-secret"));
    CHECK(!shop.login("BB","wrong") && !shop.isLoggedIn());
    CHECK(shop.login("Aa","first-secret") && shop.setEmployeeActive("NV002",false));
    CHECK(!shop.login("BB","next-secret") && shop.login("Aa","first-secret"));
    CHECK(shop.setEmployeeActive("NV002",true));
    CHECK(fs::create_directory(temp/".filehandler-tmp"));
    CHECK(!shop.resetPassword("NV002","unsaved-secret"));
    CHECK(!shop.renameUsername("NV002","unsaved-name"));
    CHECK(fs::remove(temp/".filehandler-tmp"));
    CHECK(shop.login("BB","next-secret") && shop.shutdown() && shop.initialize());
    CHECK(!shop.isLoggedIn() && !shop.login("unsaved-name","next-secret") && shop.login("BB","next-secret"));
    std::ifstream in(temp/"employees.txt");
    std::string row;
    CHECK(std::getline(in,row) && row.find("NV001|Tran Anh|0911000001|ADMIN|10|1|NV001|")==0);
    CHECK(row.find("first-secret")==std::string::npos);
    CHECK(std::getline(in,row) && row.find("NV002|Le Lan|0911000002|EMPLOYEE|5|1|BB|")==0);
    CHECK(row.find("next-secret")==std::string::npos);
    CHECK(std::getline(in,row) && row.find("NV003|Admin|0911000003|ADMIN|0|1|Aa|")==0);
    CHECK(row.find("first-secret")==std::string::npos);
    in.close();
    // Giu nguyen ma nhan vien cho cac tham chieu, xoa thong tin tai khoan da thiet lap.
    std::ofstream(temp/"employees.txt") << "NV001|Tran Anh|0911000001|ADMIN|10|1\n"
                                       << "NV002|Le Lan|0911000002|EMPLOYEE|5|1\n";
    ShopManager damaged(temp);
    CHECK(!damaged.initialize() && !damaged.needsAdminSetup());
    CHECK(!damaged.setupAdmin("Bypass","0911000006","bypass","x","x"));
    fs::remove(temp/"variants.txt");
    CHECK(!damaged.initialize() && !damaged.needsAdminSetup());


}
