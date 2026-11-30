#include "test_support.h"
#include "../bll/ShopManager.h"
#include <chrono>
#include <iostream>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
namespace fs = std::filesystem;
fs::path fixtureDirectory;

TestDirectory::TestDirectory() {
    auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    do {
        path = fs::temp_directory_path() / ("pbl2-test-" + std::to_string(stamp++));
    } while (!fs::create_directory(path));
}
TestDirectory::~TestDirectory() {
    std::error_code error;
    fs::remove_all(path,error);
}

std::unique_ptr<FileHandler::Data> readFixture() {
    TestDirectory temp;
    fs::copy(fixtureDirectory, temp.path, fs::copy_options::recursive);
    ShopManager shop(temp.path);
    CHECK(shop.initialize() && shop.setupAdmin("Admin", "0901111111", "root", "sample", "sample"));
    CHECK(shop.login("root", "sample"));
    auto data = std::make_unique<FileHandler::Data>();
    shop.categories().forEach([&](const Category& row) { CHECK(data->categories.addExisting(row)); });
    shop.products().forEach([&](const Product& row) { CHECK(data->products.addExisting(row)); });
    shop.variants().forEach([&](const Variant& row) { CHECK(data->variants.addExisting(row)); });
    shop.imports().forEach([&](const ImportReceipt& row) { CHECK(data->imports.addExisting(row)); });
    data->invoices = shop.invoices();
    data->employees = shop.employees();
    data->customers = shop.customers();
    return data;
}

int main(int argc,char** argv) {
#ifdef _WIN32
    wchar_t exe[32768];
    DWORD length = GetModuleFileNameW(nullptr,exe,32768);
    if (!length || length == 32768) return 1;
    fixtureDirectory = fs::path(exe).parent_path() / "fixtures/data";
#else
    fixtureDirectory = fs::absolute(argv[0]).parent_path() / "fixtures/data";
#endif
    struct Group { const char* name; void (*run)(); };
    const Group groups[] = {
        {"linked_list",test_linked_list},
        {"hash_table",test_hash_table},
        {"models",test_models},
        {"id_generator",test_id_generator},
        {"password_hasher",test_password_hasher},
        {"category_manager",test_category_manager},
        {"product_manager",test_product_manager},
        {"variant_manager",test_variant_manager},
        {"customer_manager",test_customer_manager},
        {"employee_manager",test_employee_manager},
        {"import_manager",test_import_manager},
        {"invoice_manager",test_invoice_manager},
        {"auth",test_auth},
        {"permissions",test_permissions},
        {"filehandler",test_filehandler},
        {"audit_log",test_audit_log},
        {"shopmanager",test_shopmanager},
        {"integration",test_integration},
    };
    int passed=0, failed=0;
    for (const auto& group : groups) {
        try {
            group.run();
            ++passed;
            std::cout << "PASS " << group.name << '\n';
        } catch(const std::exception& error) {
            ++failed;
            std::cout << "FAIL " << group.name << " - " << error.what() << '\n';
        }
    }
    std::cout << passed << " PASS, " << failed << " FAIL\n";
    return failed ? 1 : 0;
}
