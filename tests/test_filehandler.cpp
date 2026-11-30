#include "test_support.h"
#include "../bll/ShopManager.h"
#include <fstream>

namespace fs = std::filesystem;

void test_filehandler() {
    TestDirectory temp;
    fs::copy(fixtureDirectory, temp.path, fs::copy_options::recursive);
    ShopManager shop(temp.path);
    CHECK(shop.initialize() && shop.setupAdmin("Admin", "0901111111", "root", "sample", "sample"));
    CHECK(shop.login("root", "sample"));
    CHECK(shop.invoices().size() == 3 && shop.history().size() == 4);

    string category, receipt, detail, invoice;
    CHECK(shop.addCategory("Quan", category) && category == "DM003");
    CHECK(shop.updateCategory(category, "Quan dai"));
    CHECK(shop.deleteCategory(category) && shop.restoreCategory(category));
    CHECK(shop.createImport(receipt) && receipt == "PN004");
    CHECK(shop.addImportLine(receipt, "BT001", 5, 80000, detail) && detail == "CTPN004");
    CHECK(shop.completeImport(receipt) && shop.cancelImport("PN002"));
    CHECK(shop.completeInvoice("HD002"));
    CHECK(shop.createInvoice("KH001", invoice) && invoice == "HD004" && shop.cancelInvoice(invoice));
    CHECK(shop.initialize() && shop.login("root", "sample"));
    CHECK(shop.statistics().invoices == 2 && shop.invoices().size() == 4);
    CHECK(shop.variants("", "", "", "BT001").findIf([](const Variant& v) { return v.getStockQuantity() == 12; }));
    CHECK(shop.imports(receipt).findIf([](const ImportReceipt& r) { return r.calculateTotal() == 400000; }));

    CHECK(!shop.updateCustomer("KH001", "Sai|truong", "0901111111", "Hue"));
    CHECK(shop.customers("KH001").findIf([](const Customer& c) { return c.getName() == "Nguyen An"; }));
    auto invalid = [&](const char* file, const char* content) {
        auto path = temp.path / file;
        auto backup = temp.path / "original";
        fs::copy_file(path, backup);
        std::ofstream(path, std::ios::app) << content << '\n';
        shop.statistics();
        CHECK(shop.lastError().find(file) != string::npos);
        fs::rename(backup, path);
        if (!shop.isLoggedIn()) CHECK(shop.login("root", "sample"));
    };
    invalid("customers.txt", "KH001|Trung|0|Hue|0|1");
    invalid("employees.txt", "NV005|Lan|0|OTHER|0|1");
    invalid("invoice_details.txt", "HD099|CTHD009|BT001|1|12");
    invalid("import_details.txt", "PN003|CTPN009|BT001|2|1e308");
    invalid("products.txt", "SP099|A|DM001|B|C|-1|1|1");
    invalid("categories.txt", "XX001|A|1");
    invalid("categories.txt", "DM099|A|B|1");
    invalid("customers.txt", "KH099|A|0|Hue|999999999999|1");
    invalid("invoice_receipts.txt", "HD099|2026-11-27|KH001|NV001|UNKNOWN");
    fs::remove(temp.path / "transaction_history.txt");
    CHECK(shop.history().empty() && shop.lastError().find("transaction_history.txt") != string::npos);
    std::ofstream(temp.path / "transaction_history.txt") << "# ADMIN_INITIALIZED\n# Ghi chu\n\n";
    CHECK(shop.history().empty() && shop.lastError().empty());
}
