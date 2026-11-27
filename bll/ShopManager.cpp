#include "ShopManager.h"
#include "PasswordHasher.h"
#include "PeopleManager.h"
#include "InvoiceManager.h"
#include "IDGenerator.h"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace {
string now() {
    auto time = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &time);
#else
    localtime_r(&time, &local);
#endif
    std::ostringstream out;
    out << std::put_time(&local, "%Y-%m-%d %H:%M:%S");
    return out.str();
}
}
ShopManager::ShopManager(std::filesystem::path directory) : files(std::move(directory)) {}
bool ShopManager::initialize() { return loadAll(); }
bool ShopManager::loadAll() {
    if (sessionUsed && !auth.isAdmin()) return result(false, "Chi Admin duoc nap lai du lieu dang su dung");
    saveAllowed = files.loadAll(data, error);
    if (saveAllowed) {
        auth.bind(data.get());
        sessionUsed = false;
    }
    return saveAllowed;
}
bool ShopManager::saveAll() {
    if (!isLoggedIn()) return result(false, "Can dang nhap truoc khi luu");
    if (!data || !saveAllowed) return result(false, "Can nap du lieu thanh cong truoc khi luu");
    return files.saveAll(*data, error);
}
bool ShopManager::shutdown() {
    if (sessionUsed && (!saveAllowed || !files.saveAll(*data, error))) return false;
    sessionUsed = false;
    data.reset();
    auth.bind(nullptr);
    saveAllowed = false;
    return true;
}
bool ShopManager::result(bool ok, const string& message) {
    error = ok ? "" : message;
    return ok;
}
const Employees* ShopManager::current() const {
    return auth.current();
}
bool ShopManager::admin() const {
    return auth.isAdmin();
}
bool ShopManager::authorize(bool adminRequired) {
    return result(current() && (!adminRequired || admin()), "Nhan vien khong hoat dong hoac khong du quyen");
}
bool ShopManager::setupAdmin(const string& name, const string& phone, const string& username,
                             const string& password, const string& confirmation) {
    if (!needsAdminSetup()) return result(false, "He thong chua nap thanh cong hoac da co Admin");
    if (password.empty() || password != confirmation) return result(false, "Mat khau rong hoac xac nhan sai");

    auto lock = files.getDirectory() / ".setup-admin";
    std::error_code ec;
    if (!std::filesystem::create_directory(lock, ec)) return result(false, "Khong the bat dau thiet lap Admin");
    bool saved = false;
    try {
        // Doc lai trong khi giu khoa: hai cua so cung mo lan dau chi tao duoc mot Admin.
        std::unique_ptr<FileHandler::Data> staged;
        if (!files.loadAll(staged, error)) {
            saveAllowed = false;
        } else if (staged->adminInitialized) {
            data = std::move(staged);
            auth.bind(data.get());
            error = "Admin da duoc thiet lap";
        } else {
            AuthManager accounts;
            accounts.bind(staged.get());
            EmployeeManager employees(*staged);
            string id;
            if (!accounts.usernameAvailable(username)) error = "Username khong hop le hoac da duoc dung";
            else if (!employees.add(name, phone, "ADMIN", id)) error = "Ten hoac so dien thoai khong hop le";
            else {
                auto employee = employees.findByID(id);
                employee->setUsername(username);
                employee->setPasswordHash(PasswordHasher::hashPassword(password));
                staged->adminInitialized = true;
                accounts.rebuild();
                if (files.saveAll(*staged, error)) {
                    data = std::move(staged);
                    auth = std::move(accounts);
                    saved = true;
                }
            }
        }
    } catch (const std::exception& ex) { error = ex.what(); }
    std::filesystem::remove(lock, ec);
    return saved;
}

bool ShopManager::login(const string& username, const string& password) {
    if (!saveAllowed || !hasAdmin()) return result(false, "Can nap du lieu va thiet lap Admin truoc");
    bool valid = auth.login(username, password);
    if (valid) sessionUsed = true;
    return result(valid, "Dang nhap that bai");
}
bool ShopManager::allowedInvoice(const string& id) const {
    return admin() || (current() && data->invoices.findIf([&](const InvoiceReceipt& r) {
        return r.getID() == id && r.getEmployeeID() == auth.getCurrentEmployeeID();
    }));
}

bool ShopManager::addCategory(const string& name, string& id) {
    if (!authorize(true)) return false;
    return result(data->categories.addCategory(name, id), "addCategory: du lieu, trang thai hoac tham chieu khong hop le");
}

bool ShopManager::updateCategory(const string& id, const string& name) {
    if (!authorize(true)) return false;
    return result(data->categories.updateCategory(id, name), "updateCategory: du lieu, trang thai hoac tham chieu khong hop le");
}

bool ShopManager::addProduct(const string& name, const string& category, const string& brand, const string& material, double cost, double price, string& id) {
    if (!authorize(true)) return false;
    return result(data->products.addProduct(name, category, brand, material, cost, price, id), "addProduct: du lieu, trang thai hoac tham chieu khong hop le");
}

bool ShopManager::updateProduct(const string& id, const string& name, const string& category, const string& brand, const string& material, double cost, double price) {
    if (!authorize(true)) return false;
    return result(data->products.updateProduct(id, name, category, brand, material, cost, price), "updateProduct: du lieu, trang thai hoac tham chieu khong hop le");
}

bool ShopManager::addVariant(const string& product, const string& color, const string& size, string& id) {
    if (!authorize(true)) return false;
    return result(data->variants.addVariant(product, color, size, 0, id), "addVariant: du lieu, trang thai hoac tham chieu khong hop le");
}

bool ShopManager::updateVariant(const string& id, const string& color, const string& size) {
    if (!authorize(true)) return false;
    return result(data->variants.updateVariant(id, color, size), "updateVariant: du lieu, trang thai hoac tham chieu khong hop le");
}

bool ShopManager::deleteCategory(const string& id) {
    if (!authorize(true)) return false;
    return result(data->categories.deleteCategory(id), "deleteCategory: du lieu, trang thai hoac tham chieu khong hop le");
}

bool ShopManager::restoreCategory(const string& id) {
    if (!authorize(true)) return false;
    return result(data->categories.restoreCategory(id), "restoreCategory: du lieu, trang thai hoac tham chieu khong hop le");
}

bool ShopManager::deleteProduct(const string& id) {
    if (!authorize(true)) return false;
    return result(data->products.deleteProduct(id), "deleteProduct: du lieu, trang thai hoac tham chieu khong hop le");
}

bool ShopManager::restoreProduct(const string& id) {
    if (!authorize(true)) return false;
    return result(data->products.restoreProduct(id), "restoreProduct: du lieu, trang thai hoac tham chieu khong hop le");
}

bool ShopManager::deleteVariant(const string& id) {
    if (!authorize(true)) return false;
    return result(data->variants.deleteVariant(id), "deleteVariant: du lieu, trang thai hoac tham chieu khong hop le");
}

bool ShopManager::restoreVariant(const string& id) {
    if (!authorize(true)) return false;
    return result(data->variants.restoreVariant(id), "restoreVariant: du lieu, trang thai hoac tham chieu khong hop le");
}

bool ShopManager::addCustomer(const string& name, const string& phone, const string& address, string& id) {
    if (!authorize(false)) return false;
    return result(CustomerManager(*data).add(name, phone, address, id), "addCustomer: du lieu, trang thai hoac tham chieu khong hop le");
}

bool ShopManager::updateCustomer(const string& id, const string& name, const string& phone, const string& address) {
    if (!authorize(false)) return false;
    return result(CustomerManager(*data).update(id, name, phone, address), "updateCustomer: du lieu, trang thai hoac tham chieu khong hop le");
}

bool ShopManager::setCustomerActive(const string& id, bool active) {
    if (!authorize(true)) return false;
    return result(CustomerManager(*data).setActive(id, active), "setCustomerActive: du lieu, trang thai hoac tham chieu khong hop le");
}

// Neu ghi TXT that bai, khoi phuc danh sach cu. Chi cap nhat chi muc sau khi luu.
bool ShopManager::persistAccounts(DoublyLinkedList<Employees>& previous) {
    if (!saveAllowed || !files.saveAll(*data, error)) {
        data->employees = std::move(previous);
        if (!saveAllowed) error = "Can nap lai du lieu truoc khi luu tai khoan";
        return false;
    }
    auth.rebuild();
    return true;
}
bool ShopManager::addEmployee(const string& name, const string& phone, const string& role,
                              const string& username, const string& password, string& id) {
    if (!authorize(true)) return false;
    if (!auth.usernameAvailable(username) || password.empty()) return result(false, "Username hoac mat khau sai");
    auto hash = PasswordHasher::hashPassword(password);
    auto previous = data->employees;
    EmployeeManager manager(*data);
    string next;
    if (!manager.add(name, phone, role, next)) return result(false, "Thong tin nhan vien sai");
    auto employee = manager.findByID(next);
    employee->setUsername(username);
    employee->setPasswordHash(hash);
    if (!persistAccounts(previous)) return false;
    id.swap(next);
    return true;
}
bool ShopManager::changePassword(const string& oldPassword, const string& newPassword) {
    if (!authorize(false)) return false;
    auto previous = data->employees;
    if (!auth.changePassword(oldPassword, newPassword)) return result(false, "Khong doi duoc mat khau");
    return persistAccounts(previous);
}
bool ShopManager::resetPassword(const string& id, const string& password) {
    if (!authorize(true)) return false;
    auto previous = data->employees;
    if (!auth.resetPassword(id, password)) return result(false, "Khong dat lai duoc mat khau");
    return persistAccounts(previous);
}
bool ShopManager::renameUsername(const string& id, const string& username) {
    if (!authorize(true)) return false;
    auto employee = EmployeeManager(*data).findByID(id);
    if (!employee || !auth.usernameAvailable(username, id)) return result(false, "Username khong hop le");
    auto previous = data->employees;
    employee->setUsername(username);
    return persistAccounts(previous);
}

bool ShopManager::updateEmployee(const string& id, const string& name, const string& phone, const string& role) {
    if (!authorize(true)) return false;
    auto previous = data->employees;
    if (!EmployeeManager(*data).update(id, name, phone, role)) return result(false, "updateEmployee: du lieu, trang thai hoac tham chieu khong hop le");
    return persistAccounts(previous);
}

bool ShopManager::setEmployeeActive(const string& id, bool active) {
    if (!authorize(true)) return false;
    auto previous = data->employees;
    if (!EmployeeManager(*data).setActive(id, active)) return result(false, "setEmployeeActive: du lieu, trang thai hoac tham chieu khong hop le");
    return persistAccounts(previous);
}

bool ShopManager::setAttendance(const string& id, int days) {
    if (!authorize(true)) return false;
    return result(EmployeeManager(*data).setAttendance(id, days), "setAttendance: du lieu, trang thai hoac tham chieu khong hop le");
}

bool ShopManager::addImportLine(const string& id, const string& variant, int count, double price, string& detail) {
    if (!authorize(true)) return false;
    return result(data->imports.addDetail(id, variant, count, price, detail), "addImportLine: du lieu, trang thai hoac tham chieu khong hop le");
}

bool ShopManager::editImportLine(const string& id, const string& detail, int count, double price) {
    if (!authorize(true)) return false;
    return result(data->imports.updateDetail(id, detail, count, price), "editImportLine: du lieu, trang thai hoac tham chieu khong hop le");
}

bool ShopManager::removeImportLine(const string& id, const string& detail) {
    if (!authorize(true)) return false;
    return result(data->imports.removeDetail(id, detail), "removeImportLine: du lieu, trang thai hoac tham chieu khong hop le");
}

bool ShopManager::addInvoiceLine(const string& id, const string& variant, int count, string& detail) {
    if (!authorize(false)) return false;
    if (!allowedInvoice(id)) return result(false, "Hoa don khong thuoc nhan vien");
    return result(InvoiceManager(*data).addLine(id, variant, count, detail), "addInvoiceLine: du lieu, trang thai hoac tham chieu khong hop le");
}

bool ShopManager::editInvoiceLine(const string& id, const string& detail, int count) {
    if (!authorize(false)) return false;
    if (!allowedInvoice(id)) return result(false, "Hoa don khong thuoc nhan vien");
    return result(InvoiceManager(*data).editLine(id, detail, count), "editInvoiceLine: du lieu, trang thai hoac tham chieu khong hop le");
}

bool ShopManager::removeInvoiceLine(const string& id, const string& detail) {
    if (!authorize(false)) return false;
    if (!allowedInvoice(id)) return result(false, "Hoa don khong thuoc nhan vien");
    return result(InvoiceManager(*data).removeLine(id, detail), "removeInvoiceLine: du lieu, trang thai hoac tham chieu khong hop le");
}

DoublyLinkedList<TransactionHistory> ShopManager::prepareLog(const string& id, TransactionType type,
        TransactionAction action, const string& time) const {
    DoublyLinkedList<TransactionHistory> log;
    auto next = data->nextHistoryID();
    if (!next.empty()) log.pushBack(TransactionHistory(next, id, auth.getCurrentEmployeeID(), type, action, time));
    return log;
}
bool ShopManager::createImport(string& id) {
    if (!authorize(true)) return false;
    string next = IDGenerator::generate("PN", data->imports.getNextNumber());
    string time = now();
    auto log = prepareLog(next, TransactionType::Import, TransactionAction::Created, time);
    if (log.empty() || !data->imports.createReceipt(time, id)) return result(false, "Khong the tao phieu nhap");
    data->history.append(std::move(log));
    return true;
}
bool ShopManager::setDraftCustomer(const string& invoice, const string& customer) {
    if (!authorize(false)) return false;
    if (!allowedInvoice(invoice)) return result(false, "Hoa don khong thuoc nhan vien");
    auto draft = data->invoices.findIf([&](const InvoiceReceipt& r) {
        return r.getID() == invoice && r.getStatus() == InvoiceStatus::Draft;
    });
    auto active = data->customers.findIf([&](const Customer& c) {
        return c.getID() == customer && c.getStatus();
    });
    if (!draft || !active) return result(false, "Can hoa don nhap va khach hang dang hoat dong");
    draft->setCustomerID(customer);
    return true;
}
bool ShopManager::createInvoice(const string& customer, string& id) {
    if (!authorize(false)) return false;
    string next = data->nextInvoiceID(), time = now();
    auto log = prepareLog(next, TransactionType::Export, TransactionAction::Created, time);
    if (log.empty() || !InvoiceManager(*data).create(next, time, customer, auth.getCurrentEmployeeID()))
        return result(false, "Khach hang khong hoat dong hoac het ma hoa don");
    id.swap(next);
    data->history.append(std::move(log));
    return true;
}
bool ShopManager::changeDocument(const string& id, TransactionType type, bool cancel) {
    bool importing = type == TransactionType::Import;
    if (!authorize(importing)) return false;
    if (!importing && !allowedInvoice(id)) return result(false, "Hoa don khong thuoc nhan vien");
    if (!importing && cancel && !admin() && !data->invoices.findIf([&](const InvoiceReceipt& r) {
        return r.getID() == id && r.getStatus() == InvoiceStatus::Draft;
    })) return result(false, "Chi Admin duoc huy hoa don da xac nhan");
    auto action = cancel ? TransactionAction::Cancelled : TransactionAction::Completed;
    auto log = prepareLog(id, type, action, now());
    if (log.empty()) return result(false, "Het ma lich su");
    bool ok;
    if (importing) ok = cancel ? data->imports.cancelReceipt(id) : data->imports.completeReceipt(id);
    else {
        InvoiceManager invoices(*data);
        ok = cancel ? invoices.cancel(id) : invoices.complete(id);
    }
    if (!ok) return result(false, "Chung tu, trang thai hoac ton kho khong hop le");
    data->history.append(std::move(log));
    return true;
}
bool ShopManager::completeImport(const string& id) { return changeDocument(id, TransactionType::Import, false); }
bool ShopManager::cancelImport(const string& id) { return changeDocument(id, TransactionType::Import, true); }
bool ShopManager::completeInvoice(const string& id) { return changeDocument(id, TransactionType::Export, false); }
bool ShopManager::cancelInvoice(const string& id) { return changeDocument(id, TransactionType::Export, true); }
