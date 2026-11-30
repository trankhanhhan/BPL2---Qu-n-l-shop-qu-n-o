#include "../bll/ShopManager.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace fs = std::filesystem;
#ifndef SECURITY_FIXTURE
#define SECURITY_FIXTURE (fs::path(__FILE__).parent_path() / "fixtures/data")
#endif

#define CHECK(condition) do { \
    if (!(condition)) throw std::runtime_error(std::string(#condition) + " (line " + std::to_string(__LINE__) + ")"); \
} while (false)

namespace {
struct Fixture {
    fs::path path;
    Fixture() {
        auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        do {
            path = fs::temp_directory_path() / ("pbl2-security-" + std::to_string(stamp++));
        } while (!fs::create_directory(path));
        fs::copy(SECURITY_FIXTURE, path, fs::copy_options::recursive);
    }
    ~Fixture() {
        std::error_code error;
        fs::remove_all(path, error);
    }
};

const string secret = "test-password";

void bootstrap(ShopManager& shop) {
    CHECK(shop.initialize() && shop.needsAdminSetup());
    CHECK(shop.setupAdmin("Admin test", "0911111111", "root", secret, secret));
    CHECK(shop.login("root", secret));
}

string contents(const fs::path& path) {
    std::ifstream file(path, std::ios::binary);
    CHECK(file.is_open());
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

int stock(ShopManager& shop) {
    auto rows = shop.variants("", "", "", "BT001");
    auto row = rows.findIf([](const Variant&) { return true; });
    CHECK(row);
    return row->getStockQuantity();
}

void beforeLogin() {
    Fixture fixture;
    ShopManager first(fixture.path);
    bootstrap(first);
    first.logout();
    for (const auto& entry : fs::directory_iterator(fixture.path)) {
        if (entry.path().filename() != "employees.txt") fs::remove(entry.path());
    }

    ShopManager shop(fixture.path);
    CHECK(shop.initialize() && shop.hasAdmin() && !shop.isLoggedIn());
    string id;
    CHECK(!shop.hasPermission(Permission::ReadCatalog));
    CHECK(shop.products().empty() && shop.invoices().empty() && !shop.createInvoice("KH001", id));
    CHECK(!shop.login("root", "wrong") && !shop.isLoggedIn());
    CHECK(shop.history().empty() && shop.lastError() == "Khong du quyen");
    CHECK(shop.login("root", secret) && shop.hasPermission(Permission::ReadReports));
    CHECK(shop.products().empty() && shop.lastError().find("categories.txt") != string::npos);
}

void permissionsAndScope() {
    Fixture fixture;
    ShopManager shop(fixture.path);
    bootstrap(shop);
    string cashier, other, adminInvoice, ownInvoice, otherInvoice, id;
    CHECK(shop.hasPermission(Permission::ManageImports) && shop.hasPermission(Permission::ViewAllInvoices));
    CHECK(shop.addEmployee("Cashier", "0911111112", "EMPLOYEE", "cashier", secret, cashier));
    CHECK(shop.addEmployee("Other", "0911111113", "EMPLOYEE", "other", secret, other));
    CHECK(shop.createInvoice("KH001", adminInvoice));
    CHECK(shop.employees().size() == 5);
    shop.employees().forEach([](const Employees& row) { CHECK(row.getPasswordHash().empty()); });
    CHECK(shop.products("SP001").findIf([](const Product& row) { return row.getImportPrice() > 0; }));
    CHECK(shop.login("cashier", secret));
    CHECK(shop.hasPermission(Permission::ReadInvoices) && shop.hasPermission(Permission::EditCustomers));
    CHECK(!shop.hasPermission(Permission::ViewAllInvoices) && !shop.hasPermission(Permission::ReadHistory));
    CHECK(!shop.hasPermission(Permission::ViewImportPrice) && !shop.hasPermission(Permission::ManageEmployees));
    CHECK(shop.products("SP001").findIf([](const Product& row) { return row.getImportPrice() == 0; }));
    CHECK(!shop.addCategory("Forbidden", id) && !shop.addEmployee("X", "0911111111", "ADMIN", "x", secret, id));
    CHECK(!shop.resetPassword(other, "new") && !shop.setCustomerActive("KH001", false));

    // Pha file cam doc. Loi tu choi phai xuat hien truoc loi doc/phan tich TXT.
    const auto imports = fixture.path / "import_receipts.txt";
    fs::rename(imports, fixture.path / "hidden-imports");
    CHECK(shop.imports().empty() && shop.lastError() == "Khong du quyen");
    CHECK(!shop.createImport(id) && shop.lastError() == "Khong du quyen");
    fs::rename(fixture.path / "hidden-imports", imports);
    CHECK(shop.employees().empty() && shop.history().empty());
    CHECK(shop.statistics().invoices == 0 && shop.invoices("", "", "NV002").empty());

    CHECK(shop.createInvoice("KH001", ownInvoice) && shop.invoices().size() == 1);
    CHECK(!shop.addInvoiceLine(adminInvoice, "BT001", 1, id));
    CHECK(!shop.editInvoiceLine(adminInvoice, "CTHD001", 1));
    CHECK(!shop.removeInvoiceLine(adminInvoice, "CTHD001"));
    CHECK(!shop.setDraftCustomer(adminInvoice, "KH001"));
    CHECK(!shop.completeInvoice(adminInvoice) && !shop.cancelInvoice(adminInvoice));
    CHECK(shop.invoices(adminInvoice).empty() && shop.customerSpending("KH001") == 0);
    CHECK(shop.addInvoiceLine(ownInvoice, "BT001", 1, id) && id != "CTHD001");
    shop.logout();
    CHECK(!shop.isLoggedIn() && shop.getCurrentEmployeeID().empty() && shop.currentEmployeeName().empty());
    CHECK(shop.invoices().empty() && shop.products().empty());
    CHECK(shop.login("other", secret) && shop.invoices().empty());
    CHECK(shop.createInvoice("KH001", otherInvoice) && otherInvoice != ownInvoice);
    CHECK(shop.invoices().size() == 1 && shop.invoices(ownInvoice).empty());
    CHECK(!shop.login("root", "wrong") && shop.invoices().empty());
    CHECK(shop.login("root", secret) && shop.invoices().size() == 6);
}

void persistenceAndStock() {
    Fixture fixture;
    ShopManager shop(fixture.path);
    bootstrap(shop);
    string cashier, receipt, item, invoice;
    CHECK(shop.addEmployee("Cashier", "0911111112", "EMPLOYEE", "cashier", secret, cashier));
    const auto importsBefore = contents(fixture.path / "import_details.txt");
    const auto productsBefore = contents(fixture.path / "products.txt");
    CHECK(shop.createImport(receipt) && shop.addImportLine(receipt, "BT001", 4, 80000, item));
    CHECK(shop.completeImport(receipt));
    const auto imported = contents(fixture.path / "import_details.txt");
    CHECK(importsBefore != imported && stock(shop) == 12);

    CHECK(shop.login("cashier", secret));
    const auto customerFile = fixture.path / "customers.txt";
    fs::rename(fixture.path / "categories.txt", fixture.path / "hidden-categories");
    CHECK(shop.updateCustomer("KH001", "Customer Test", "0911111111", "Hue"));
    CHECK(contents(customerFile).find("Customer Test") != string::npos);
    CHECK(contents(fixture.path / "products.txt") == productsBefore);
    CHECK(contents(fixture.path / "import_details.txt") == imported);
    fs::rename(fixture.path / "hidden-categories", fixture.path / "categories.txt");

    const auto foreign = contents(fixture.path / "invoice_receipts.txt");
    CHECK(shop.createInvoice("KH001", invoice) && shop.addInvoiceLine(invoice, "BT001", 2, item));
    const auto receipts = contents(fixture.path / "invoice_receipts.txt");
    const auto inventory = contents(fixture.path / "variants.txt");
    const auto audit = contents(fixture.path / "transaction_history.txt");
    const auto incoming = contents(fixture.path / "import_receipts.txt");
    CHECK(fs::create_directory(fixture.path / ".filehandler-tmp"));
    CHECK(!shop.completeInvoice(invoice));
    CHECK(contents(fixture.path / "invoice_receipts.txt") == receipts);
    CHECK(contents(fixture.path / "variants.txt") == inventory);
    CHECK(contents(fixture.path / "transaction_history.txt") == audit);
    CHECK(fs::remove(fixture.path / ".filehandler-tmp"));
#ifdef _WIN32
    // Cho phep doc/backup lich su, nhung chan buoc thay file cuoi cua giao dich.
    const auto auditPath = fixture.path / "transaction_history.txt";
    HANDLE openAudit = CreateFileW(auditPath.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                   nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    CHECK(openAudit != INVALID_HANDLE_VALUE);
    bool completed = shop.completeInvoice(invoice);
    CloseHandle(openAudit);
    CHECK(!completed);
    CHECK(contents(fixture.path / "invoice_receipts.txt") == receipts);
    CHECK(contents(fixture.path / "variants.txt") == inventory);
    CHECK(contents(fixture.path / "import_receipts.txt") == incoming);
    CHECK(contents(auditPath) == audit);
#endif

    CHECK(shop.completeInvoice(invoice) && !shop.cancelInvoice(invoice));
    CHECK(stock(shop) == 10 && shop.customerSpending("KH001") == 240000);
    CHECK(contents(fixture.path / "invoice_receipts.txt").find(foreign) != string::npos);
    CHECK(contents(fixture.path / "import_details.txt") == imported);
    CHECK(shop.shutdown());
    CHECK(shop.initialize() && shop.login("root", secret));
    CHECK(shop.history(invoice).size() == 2 && stock(shop) == 10);
    CHECK(!shop.cancelImport(receipt)); // Phieu nhap da duoc khoa sau khi ban.
    CHECK(shop.cancelInvoice(invoice) && stock(shop) == 12 && shop.history(invoice).size() == 3);
    CHECK(shop.invoices("HD001").findIf([](const InvoiceReceipt& row) { return row.getDetails().size() == 1; }));
}

void sessionsObserveUpdates() {
    Fixture fixture;
    ShopManager admin(fixture.path);
    bootstrap(admin);
    string cashier, invoice;
    CHECK(admin.addEmployee("Cashier", "0911111112", "EMPLOYEE", "cashier", secret, cashier));
    ShopManager staff(fixture.path);
    CHECK(staff.initialize() && staff.login("cashier", secret));
    CHECK(staff.createInvoice("KH001", invoice));
    CHECK(admin.invoices(invoice).size() == 1);
    CHECK(admin.setEmployeeActive(cashier, false));
    CHECK(staff.invoices().empty() && !staff.isLoggedIn());
    CHECK(!staff.createInvoice("KH001", invoice));
}
}

int main() {
    const struct { const char* name; void (*run)(); } tests[] = {
        {"authentication and lazy loading", beforeLogin},
        {"permissions, denied queries, invoice scope and logout", permissionsAndScope},
        {"selective persistence, stock and audit history", persistenceAndStock},
        {"account revocation between sessions", sessionsObserveUpdates},
    };
    unsigned failed = 0;
    for (const auto& test : tests) {
        try {
            test.run();
            std::cout << "PASS " << test.name << '\n';
        } catch (const std::exception& error) {
            ++failed;
            std::cout << "FAIL " << test.name << " - " << error.what() << '\n';
        }
    }
    std::cout << (sizeof(tests) / sizeof(tests[0]) - failed) << " PASS, " << failed << " FAIL\n";
    return failed ? 1 : 0;
}
