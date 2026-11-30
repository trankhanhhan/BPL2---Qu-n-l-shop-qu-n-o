#include "test_support.h"
#include "../bll/ShopManager.h"
#include <filesystem>
#include <fstream>
namespace fs = std::filesystem;

void test_shopmanager() {
    TestDirectory directory;
    const auto& temp=directory.path;

    fs::copy(fixtureDirectory, temp, fs::copy_options::recursive);
    ShopManager shop(temp);
    CHECK(shop.initialize() && shop.needsAdminSetup());
    CHECK(shop.setupAdmin("Admin","0911000003","root","admin-test","admin-test"));
    CHECK(!shop.login("NV999","invalid") && shop.login("root","admin-test"));
    CHECK(shop.statistics("2026-11-02","2026-11-02").revenue==240000);
    CHECK(shop.statistics("2026-11","2026-11").importCost==800000);
    CHECK(shop.statistics("2026","2026").sold==2);
    CHECK(shop.resetPassword("NV002","second-test"));
    string cat, product, v1, v2, customer, staff, invoice, receipt, line, line2;
    CHECK(!shop.addCategory("Sai|ten",line));
    CHECK(!shop.setEmployeeActive("NV003",false));
    CHECK(!shop.updateEmployee("NV003","Admin","0911000001","EMPLOYEE"));
    CHECK(shop.addCategory("Quan",cat) && !shop.addCategory("Quan",line));
    CHECK(shop.updateCategory(cat,"Quan dai") && shop.categories("dai").size()==1);
    CHECK(!shop.addProduct("Quan","DM999","","",1,10,product));
    CHECK(shop.addProduct("Quan",cat,"Local","Vai",1,10,product));
    CHECK(shop.addVariant(product,"Do","L",v1) && !shop.addVariant(product,"Do","L",line));
    CHECK(shop.addVariant(product,"Den","M",v2));
    CHECK(shop.updateVariant(v2,"Xanh","M") && shop.variants(product,"Xanh","M").size()==1);
    CHECK(shop.deleteCategory(cat) && !shop.addVariant(product,"Do","S",line) && shop.restoreCategory(cat));
    CHECK(shop.deleteProduct(product) && shop.restoreProduct(product));
    CHECK(shop.deleteVariant(v2) && shop.restoreVariant(v2));
    CHECK(shop.products("Quan",cat).size()==1);
    CHECK(!shop.addCustomer("Lan","abc","Hue",customer));
    CHECK(shop.addCustomer("Lan","0901234567","Hue",customer));
    CHECK(shop.updateCustomer(customer,"Le Lan","0901234567","Da Nang") && shop.customers("1234567").size()==1);
    CHECK(shop.setCustomerActive(customer,false) && !shop.createInvoice(customer,invoice) && shop.setCustomerActive(customer,true));
    CHECK(!shop.addEmployee("A","0901234567","SALES","cashier","staff-test",staff));
    CHECK(shop.addEmployee("A","0901234567","EMPLOYEE","cashier","staff-test",staff));
    CHECK(shop.updateEmployee(staff,"Anh","0901234567","EMPLOYEE") && shop.setAttendance(staff,10));
    CHECK(shop.employees(staff).findIf([](const Employees& e){return e.getAttendance()==10;}));
    CHECK(shop.setEmployeeActive(staff,false) && !shop.login("cashier","staff-test") && shop.login("root","admin-test"));
    CHECK(shop.setEmployeeActive(staff,true));

    auto stock = [&](const string& id) {
        auto rows = shop.variants("","","",id);
        return rows.findIf([](const Variant&){return true;})->getStockQuantity();
    };
    auto intake = [&](const string& v, int qty) {
        string id, detail;
        CHECK(shop.createImport(id) && shop.addImportLine(id,v,qty,1,detail) && shop.completeImport(id));
        return id;
    };
    CHECK(shop.createImport(receipt) && !shop.completeImport(receipt));
    CHECK(shop.addImportLine(receipt,v1,8,1,line) && shop.editImportLine(receipt,line,6,2));
    CHECK(shop.removeImportLine(receipt,line) && shop.addImportLine(receipt,v1,5,2,line));
    CHECK(stock(v1)==0 && shop.completeImport(receipt) && stock(v1)==5 && !shop.completeImport(receipt));
    CHECK(shop.initialize() && shop.login("root","admin-test"));
    CHECK(shop.cancelImport(receipt) && stock(v1)==0 && !shop.cancelImport(receipt));
    CHECK(shop.createImport(receipt) && shop.cancelImport(receipt) && !shop.cancelImport(receipt));
    string a=intake(v1,5), b=intake(v1,3), c=intake(v2,2);
    CHECK(shop.imports(a,"NV003").size()==1 && stock(v1)==8);

    CHECK(shop.login("cashier","staff-test") && !shop.createImport(line) && !shop.setAttendance(staff,2));
    CHECK(shop.createInvoice(customer,invoice) && !shop.completeInvoice(invoice));
    CHECK(shop.addInvoiceLine(invoice,v1,3,line) && shop.editInvoiceLine(invoice,line,4));
    CHECK(!shop.addInvoiceLine(invoice,v1,5,line2) && shop.addInvoiceLine(invoice,v1,4,line2));
    CHECK(shop.removeInvoiceLine(invoice,line2) && shop.addInvoiceLine(invoice,v1,4,line2));
    CHECK(shop.addInvoiceLine(invoice,v2,2,line2) && stock(v1)==8);
    string competing;
    CHECK(shop.createInvoice(customer,competing) && shop.addInvoiceLine(competing,v2,1,line));
    CHECK(shop.completeInvoice(competing) && !shop.completeInvoice(invoice));
    CHECK(stock(v1)==8 && stock(v2)==1);
    CHECK(!shop.cancelInvoice(competing) && shop.login("root","admin-test"));
    CHECK(shop.cancelInvoice(competing) && !shop.cancelInvoice(competing) && stock(v2)==2);
    CHECK(shop.login("root","admin-test") && !shop.cancelImport(c));
    CHECK(shop.updateProduct(product,"Quan",cat,"Local","Vai",1,20));
    CHECK(shop.login("cashier","staff-test") && shop.completeInvoice(invoice) && !shop.completeInvoice(invoice));
    CHECK(stock(v1)==0 && stock(v2)==0 && shop.customerSpending(customer)==100);
    CHECK(shop.login("NV002","second-test") && !shop.cancelInvoice(invoice));
    CHECK(shop.login("root","admin-test") && !shop.cancelImport(a) && !shop.cancelImport(b));
    CHECK(shop.history(invoice,staff,"","",TransactionAction::Completed,TransactionType::Export).size()==1);
    auto stats=shop.statistics();
    CHECK(stats.revenue==240100 && stats.sold==12 && stats.outOfStock.size()==2 && stats.bestSellers.size()==2);
    CHECK(stats.stock==8 && stats.importCost==800010 && stats.invoices==2 && stats.imports==4);
    CHECK(shop.recentTransactions(3).size()==3);
    CHECK(shop.deleteVariant(v1) && shop.cancelInvoice(invoice) && !shop.cancelInvoice(invoice));
    CHECK(stock(v1)==8 && stock(v2)==2 && shop.customerSpending(customer)==0 && !shop.cancelImport(a));
    CHECK(shop.restoreVariant(v1) && shop.statistics().lowStock.size()==1);
    CHECK(shop.createInvoice(customer,invoice) && shop.cancelInvoice(invoice) && !shop.cancelInvoice(invoice));

    for (int i=0; i<100; ++i) {
        CHECK(shop.createInvoice(customer,invoice));
        if (!shop.addInvoiceLine(invoice,v1,1,line)) throw std::runtime_error("add line " + invoice + ": " + shop.lastError());
        if (!shop.completeInvoice(invoice)) throw std::runtime_error("complete " + invoice + ": " + shop.lastError());
        if (!shop.cancelInvoice(invoice)) throw std::runtime_error("cancel " + invoice + ": " + shop.lastError());
    }
    auto snapshots=shop.invoices("",customer);
    DoublyLinkedList<InvoiceReceipt> copied;
    copied=snapshots;
    snapshots.clear();
    CHECK(copied.size()==103 && copied.findIf([&](const InvoiceReceipt& r){return r.getID()==invoice;})->getDetails().size()==1);
    auto historyCount=shop.history().size();
    CHECK(shop.shutdown() && shop.initialize() && shop.login("root","admin-test"));
    CHECK(stock(v1)==8 && stock(v2)==2 && shop.history().size()==historyCount);
    string next;
    CHECK(shop.createInvoice(customer,next) && next!=invoice && shop.invoices(next).size()==1);
    // Kho da day o dong thu hai: huy hoa don phai giu nguyen ca dong dau.
    CHECK(shop.addInvoiceLine(next,v1,1,line) && shop.addInvoiceLine(next,v2,1,line2));
    CHECK(shop.completeInvoice(next));
    string large = intake(v2, INT_MAX - stock(v2));
    int before = stock(v1);
    CHECK(!shop.cancelInvoice(next) && stock(v1)==before && stock(v2)==INT_MAX);
    CHECK(shop.cancelImport(large) && shop.cancelInvoice(next) && stock(v1)==8 && stock(v2)==2);
    std::ofstream(temp/"variants.txt",std::ios::app)<<"BT999|missing|x|s|-1|1\n";
    CHECK(shop.variants("", "", "", v1).empty() && shop.lastError().find("variants.txt") != string::npos);
    // Khoi tao bo du lieu hoan toan rong.
    for (const auto& entry : fs::directory_iterator(temp)) std::ofstream empty(entry.path(), std::ios::trunc);
    CHECK(shop.initialize() && shop.needsAdminSetup());
    CHECK(shop.setupAdmin("Admin","0911000001","cashier","staff-test","staff-test"));
    CHECK(shop.login("cashier","staff-test") && shop.statistics().employees==1);


}
