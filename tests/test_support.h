#pragma once
#include "../filehandler/FileHandler.h"
#include <stdexcept>
#include <string>

#define CHECK(expr) do { if (!(expr)) throw std::runtime_error(std::string(__FILE__) + ":" + std::to_string(__LINE__) + " " #expr); } while(false)

extern std::filesystem::path fixtureDirectory;
inline std::unique_ptr<FileHandler::Data> readFixture() {
    std::unique_ptr<FileHandler::Data> data;
    std::string error;
    if (!FileHandler(fixtureDirectory).loadAll(data,error)) throw std::runtime_error(error);
    return data;
}
struct TestDirectory {
    std::filesystem::path path;
    TestDirectory();
    ~TestDirectory();
};

void test_linked_list();
void test_hash_table();
void test_models();
void test_id_generator();
void test_password_hasher();
void test_category_manager();
void test_product_manager();
void test_variant_manager();
void test_customer_manager();
void test_employee_manager();
void test_import_manager();
void test_invoice_manager();
void test_auth();
void test_permissions();
void test_filehandler();
void test_audit_log();
void test_shopmanager();
void test_integration();
