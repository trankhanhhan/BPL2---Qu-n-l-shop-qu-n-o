#include "test_support.h"
#include "../filehandler/FileHandler.h"
#include <fstream>

namespace fs = std::filesystem;
void check(bool result, const std::string& message) {
    if (!result) throw std::runtime_error(message);
}

void test_filehandler() {
    TestDirectory directory;
    const auto& temp=directory.path;

    fs::copy(fixtureDirectory, temp, fs::copy_options::recursive);
    FileHandler handler(temp);
    std::unique_ptr<FileHandler::Data> data;
    std::string error;
    check(handler.loadAll(data, error), error);
    check(handler.loadAll(data, error), error);
    auto stock = [&]() { return data->variants.findByID("BT001")->getStockQuantity(); };
    check(stock() == 8 && data->invoices.size() == 3 && data->history.size() == 4, "Du lieu mau");
    check(data->nextCustomerID() == "KH003" && data->nextEmployeeID() == "NV003" &&
          data->nextInvoiceID() == "HD004" && data->nextInvoiceDetailID() == "CTHD004" &&
          data->nextHistoryID() == "LS005", "Ma sau khi nap");
    std::string id, detail;
    check(data->categories.addCategory("Quan", id) && id == "DM003" &&
          data->categories.updateCategory(id, "Quan dai") && data->categories.deleteCategory(id) &&
          data->categories.restoreCategory(id), "Sua, xoa mem va khoi phuc");
    check(data->imports.createReceipt("2026-11-27", id) && id == "PN004", "Ma phieu");
    check(data->imports.addDetail(id, "BT001", 5, 80000, detail) && detail == "CTPN004" &&
          data->imports.completeReceipt(id) && stock() == 13, "Nhap hang");
    check(data->imports.cancelReceipt("PN002") && stock() == 13, "Huy phieu nhap");
    // Mo phong ban hang bang cac API hien co cua model va kho.
    auto invoice = data->invoices.findIf([](const InvoiceReceipt& r) { return r.getID() == "HD002"; });
    check(invoice && invoice->getTotalAmount() == 120000 &&
          data->variants.decreaseStock("BT001", 1) && invoice->complete(), "Ban hang");
    InvoiceReceipt draft("HD004", "2026-11-27", "KH001", "NV001");
    check(draft.cancel(), "Huy hoa don");
    data->invoices.pushBack(draft);
    check(handler.saveAll(*data, error), error);
    check(handler.saveAll(*data, error), error);
    data.reset();
    check(handler.loadAll(data, error), error);
    check(stock() == 12 && data->imports.findByID("PN004")->calculateTotal() == 400000 &&
          data->imports.getNextDetailNumber() == 5 && data->invoices.size() == 4, "Khoi dong lai");
    auto original = data.get();
    auto customer = data->customers.findIf([](const Customer& c) { return c.getID() == "KH001"; });
    customer->setName("Sai|truong");
    check(!handler.saveAll(*data, error) && error.find("customers.txt:1") != std::string::npos,
          "Chan ghi du lieu loi");
    std::unique_ptr<FileHandler::Data> saved;
    check(handler.loadAll(saved, error) && saved->customers.findIf([](const Customer& c) {
        return c.getName() == "Nguyen An";
    }), "Bao ve file cu");
    auto invalid = [&](const char* file, const char* content) {
        auto path = temp / file;
        fs::copy_file(path, temp / "original");
        std::ofstream(path, std::ios::app) << content << '\n';
        check(!handler.loadAll(data, error) && data.get() == original &&
              error.find(file) != std::string::npos, "Phai bao loi va giu du lieu cu");
        fs::rename(temp / "original", path);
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
    fs::remove(temp / "transaction_history.txt");
    check(!handler.loadAll(data, error), "File thieu");
    std::ofstream(temp / "transaction_history.txt") << "# Ghi chu\n\n";
    check(handler.loadAll(data, error) && data->history.empty(), "Danh sach rong");


}
