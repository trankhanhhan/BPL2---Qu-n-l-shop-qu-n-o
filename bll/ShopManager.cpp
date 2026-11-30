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
ShopManager::ShopManager(std::filesystem::path directory) : files(std::move(directory)) {
    auth.bind(&accounts);
}

bool ShopManager::initialize() {
    logout();
    FileHandler::Lock lock(files.getDirectory(), error);
    initialized = lock && refreshAccounts();
    accounts.employees.clear();
    auth.rebuild();
    return initialized;
}

void ShopManager::logout() {
    auth.logout();
    data.reset();
    accounts.employees.clear();
    auth.rebuild();
    error.clear();
}

bool ShopManager::shutdown() {
    logout();
    initialized = false;
    return true;
}

bool ShopManager::result(bool ok, const string& message) {
    error = ok ? "" : message;
    return ok;
}

const Employees* ShopManager::current() const { return auth.current(); }

bool ShopManager::refreshAccounts() const {
    bool hadSession = !auth.getCurrentEmployeeID().empty();
    bool loaded = files.readAccounts(accounts, error);
    if (!loaded || (hadSession && !auth.isLoggedIn())) {
        auth.logout();
        accounts.employees.clear();
        data.reset();
    }
    auth.rebuild();
    return loaded;
}

bool ShopManager::read(Operation operation, const string& document) const {
    if (!hasPermission(FileHandler::requiredPermission(operation))) {
        error = "Khong du quyen";
        return false;
    }
    auto next = std::make_unique<FileHandler::Data>();
    if (!files.read(operation, auth, *next, error, document)) return false;
    if (operation == Operation::InvoiceCreate) next->employees.pushBack(*current());
    data = std::move(next);
    return true;
}

bool ShopManager::query(Operation operation, const string& document) const {
    if (!hasPermission(FileHandler::requiredPermission(operation))) {
        error = "Khong du quyen";
        return false;
    }
    FileHandler::Lock lock(files.getDirectory(), error);
    data.reset();
    return lock && refreshAccounts() && read(operation, document);
}

bool ShopManager::setupAdmin(const string& name, const string& phone, const string& username,
                             const string& password, const string& confirmation) {
    if (!needsAdminSetup()) return result(false, "He thong chua khoi tao hoac da co Admin");
    if (password.empty() || password != confirmation) return result(false, "Mat khau rong hoac xac nhan sai");
    FileHandler::Lock lock(files.getDirectory(), error);
    if (!lock) return false;
    FileHandler::Data staged;
    if (!files.readAccounts(staged, error, true)) return false;
    accounts.adminInitialized = staged.adminInitialized;
    if (hasAdmin()) return result(false, "Admin da duoc thiet lap");

    AuthManager index;
    index.bind(&staged);
    EmployeeManager employees(staged);
    string id;
    if (!index.usernameAvailable(username)) return result(false, "Username khong hop le hoac da duoc dung");
    if (!employees.add(name, phone, "ADMIN", id)) return result(false, "Ten hoac so dien thoai khong hop le");
    auto employee = employees.findByID(id);
    employee->setUsername(username);
    employee->setPasswordHash(PasswordHasher::hashPassword(password));
    if (!files.bootstrapAdmin(staged, error)) return false;
    accounts.adminInitialized = true;
    return true;
}

bool ShopManager::login(const string& username, const string& password) {
    logout();
    if (!initialized) return result(false, "Can khoi tao he thong truoc");
    FileHandler::Lock lock(files.getDirectory(), error);
    if (!lock || !refreshAccounts()) return false;
    if (hasAdmin() && auth.login(username, password)) return true;
    logout();
    return result(false, "Dang nhap that bai");
}

bool ShopManager::allowedInvoice(const string& id) const {
    return hasPermission(Permission::ViewAllInvoices) || (current() && data->invoices.findIf([&](const InvoiceReceipt& r) {
        return r.getID() == id && r.getEmployeeID() == auth.getCurrentEmployeeID();
    }));
}

bool ShopManager::addCategory(const string& name, string& id) {
    return mutateWithID(Operation::WriteCategories, id, [&](string& savedID) {
        return result(data->categories.addCategory(name, savedID), "addCategory: du lieu, trang thai hoac tham chieu khong hop le");
    });
}

bool ShopManager::updateCategory(const string& id, const string& name) {
    return mutate(Operation::WriteCategories, [&] {
        return result(data->categories.updateCategory(id, name), "updateCategory: du lieu, trang thai hoac tham chieu khong hop le");
    });
}

bool ShopManager::addProduct(const string& name, const string& category, const string& brand, const string& material, double cost, double price, string& id) {
    return mutateWithID(Operation::WriteProducts, id, [&](string& savedID) {
        return result(data->products.addProduct(name, category, brand, material, cost, price, savedID), "addProduct: du lieu, trang thai hoac tham chieu khong hop le");
    });
}

bool ShopManager::updateProduct(const string& id, const string& name, const string& category, const string& brand, const string& material, double cost, double price) {
    return mutate(Operation::WriteProducts, [&] {
        return result(data->products.updateProduct(id, name, category, brand, material, cost, price), "updateProduct: du lieu, trang thai hoac tham chieu khong hop le");
    });
}

bool ShopManager::addVariant(const string& product, const string& color, const string& size, string& id) {
    return mutateWithID(Operation::WriteStock, id, [&](string& savedID) {
        return result(data->variants.addVariant(product, color, size, 0, savedID), "addVariant: du lieu, trang thai hoac tham chieu khong hop le");
    });
}

bool ShopManager::updateVariant(const string& id, const string& color, const string& size) {
    return mutate(Operation::WriteStock, [&] {
        return result(data->variants.updateVariant(id, color, size), "updateVariant: du lieu, trang thai hoac tham chieu khong hop le");
    });
}

bool ShopManager::deleteCategory(const string& id) {
    return mutate(Operation::WriteCategories, [&] {
        return result(data->categories.deleteCategory(id), "deleteCategory: du lieu, trang thai hoac tham chieu khong hop le");
    });
}

bool ShopManager::restoreCategory(const string& id) {
    return mutate(Operation::WriteCategories, [&] {
        return result(data->categories.restoreCategory(id), "restoreCategory: du lieu, trang thai hoac tham chieu khong hop le");
    });
}

bool ShopManager::deleteProduct(const string& id) {
    return mutate(Operation::WriteProducts, [&] {
        return result(data->products.deleteProduct(id), "deleteProduct: du lieu, trang thai hoac tham chieu khong hop le");
    });
}

bool ShopManager::restoreProduct(const string& id) {
    return mutate(Operation::WriteProducts, [&] {
        return result(data->products.restoreProduct(id), "restoreProduct: du lieu, trang thai hoac tham chieu khong hop le");
    });
}

bool ShopManager::deleteVariant(const string& id) {
    return mutate(Operation::WriteStock, [&] {
        return result(data->variants.deleteVariant(id), "deleteVariant: du lieu, trang thai hoac tham chieu khong hop le");
    });
}

bool ShopManager::restoreVariant(const string& id) {
    return mutate(Operation::WriteStock, [&] {
        return result(data->variants.restoreVariant(id), "restoreVariant: du lieu, trang thai hoac tham chieu khong hop le");
    });
}

bool ShopManager::addCustomer(const string& name, const string& phone, const string& address, string& id) {
    return mutateWithID(Operation::WriteCustomers, id, [&](string& savedID) {
        return result(CustomerManager(*data).add(name, phone, address, savedID), "addCustomer: du lieu, trang thai hoac tham chieu khong hop le");
    });
}

bool ShopManager::updateCustomer(const string& id, const string& name, const string& phone, const string& address) {
    return mutate(Operation::WriteCustomers, [&] {
        return result(CustomerManager(*data).update(id, name, phone, address), "updateCustomer: du lieu, trang thai hoac tham chieu khong hop le");
    });
}

bool ShopManager::setCustomerActive(const string& id, bool active) {
    return mutate(Operation::CustomerStatus, [&] {
        return result(CustomerManager(*data).setActive(id, active), "setCustomerActive: du lieu, trang thai hoac tham chieu khong hop le");
    });
}

bool ShopManager::addEmployee(const string& name, const string& phone, const string& role,
                              const string& username, const string& password, string& id) {
    return mutateWithID(Operation::WriteEmployees, id, [&](string& savedID) {
        if (!auth.usernameAvailable(username) || password.empty()) return result(false, "Username hoac mat khau sai");
        auto hash = PasswordHasher::hashPassword(password);
        EmployeeManager manager(*data);
        string next;
        if (!manager.add(name, phone, role, next)) return result(false, "Thong tin nhan vien sai");
        auto employee = manager.findByID(next);
        employee->setUsername(username);
        employee->setPasswordHash(hash);
        savedID.swap(next);
        return true;
    });
}
bool ShopManager::changePassword(const string& oldPassword, const string& newPassword) {
    return mutate(Operation::ChangePassword, [&] {
        auto employee = EmployeeManager(*data).findByID(auth.getCurrentEmployeeID());
        if (newPassword.empty() || !PasswordHasher::verifyPassword(oldPassword, employee->getPasswordHash()))
            return result(false, "Khong doi duoc mat khau");
        employee->setPasswordHash(PasswordHasher::hashPassword(newPassword));
        return true;
    });
}
bool ShopManager::resetPassword(const string& id, const string& password) {
    return mutate(Operation::WriteEmployees, [&] {
        auto employee = EmployeeManager(*data).findByID(id);
        if (!employee || password.empty()) return result(false, "Khong dat lai duoc mat khau");
        employee->setPasswordHash(PasswordHasher::hashPassword(password));
        return true;
    });
}
bool ShopManager::renameUsername(const string& id, const string& username) {
    return mutate(Operation::WriteEmployees, [&] {
        auto employee = EmployeeManager(*data).findByID(id);
        if (!employee || !auth.usernameAvailable(username, id)) return result(false, "Username khong hop le");
        employee->setUsername(username);
        return true;
    });
}

bool ShopManager::updateEmployee(const string& id, const string& name, const string& phone, const string& role) {
    return mutate(Operation::WriteEmployees, [&] {
        if (!EmployeeManager(*data).update(id, name, phone, role)) return result(false, "updateEmployee: du lieu, trang thai hoac tham chieu khong hop le");
        return true;
    });
}

bool ShopManager::setEmployeeActive(const string& id, bool active) {
    return mutate(Operation::WriteEmployees, [&] {
        if (!EmployeeManager(*data).setActive(id, active)) return result(false, "setEmployeeActive: du lieu, trang thai hoac tham chieu khong hop le");
        return true;
    });
}

bool ShopManager::setAttendance(const string& id, int days) {
    return mutate(Operation::WriteEmployees, [&] {
        return result(EmployeeManager(*data).setAttendance(id, days), "setAttendance: du lieu, trang thai hoac tham chieu khong hop le");
    });
}

bool ShopManager::addImportLine(const string& id, const string& variant, int count, double price, string& detail) {
    return mutateWithID(Operation::WriteImports, detail, [&](string& savedID) {
        return result(data->imports.addDetail(id, variant, count, price, savedID), "addImportLine: du lieu, trang thai hoac tham chieu khong hop le");
    });
}

bool ShopManager::editImportLine(const string& id, const string& detail, int count, double price) {
    return mutate(Operation::WriteImports, [&] {
        return result(data->imports.updateDetail(id, detail, count, price), "editImportLine: du lieu, trang thai hoac tham chieu khong hop le");
    });
}

bool ShopManager::removeImportLine(const string& id, const string& detail) {
    return mutate(Operation::WriteImports, [&] {
        return result(data->imports.removeDetail(id, detail), "removeImportLine: du lieu, trang thai hoac tham chieu khong hop le");
    });
}

bool ShopManager::addInvoiceLine(const string& id, const string& variant, int count, string& detail) {
    return mutateWithID(Operation::WriteInvoices, detail, [&](string& savedID) {
        if (!allowedInvoice(id)) return result(false, "Hoa don khong thuoc nhan vien");
        return result(InvoiceManager(*data).addLine(id, variant, count, savedID), "addInvoiceLine: du lieu, trang thai hoac tham chieu khong hop le");
    }, id);
}

bool ShopManager::editInvoiceLine(const string& id, const string& detail, int count) {
    return mutate(Operation::WriteInvoices, [&] {
        if (!allowedInvoice(id)) return result(false, "Hoa don khong thuoc nhan vien");
        return result(InvoiceManager(*data).editLine(id, detail, count), "editInvoiceLine: du lieu, trang thai hoac tham chieu khong hop le");
    }, id);
}

bool ShopManager::removeInvoiceLine(const string& id, const string& detail) {
    return mutate(Operation::InvoiceRemoveLine, [&] {
        if (!allowedInvoice(id)) return result(false, "Hoa don khong thuoc nhan vien");
        return result(InvoiceManager(*data).removeLine(id, detail), "removeInvoiceLine: du lieu, trang thai hoac tham chieu khong hop le");
    }, id);
}

DoublyLinkedList<TransactionHistory> ShopManager::prepareLog(const string& id, TransactionType type,
        TransactionAction action, const string& time) const {
    DoublyLinkedList<TransactionHistory> log;
    auto next = data->nextHistoryID();
    if (!next.empty()) log.pushBack(TransactionHistory(next, id, auth.getCurrentEmployeeID(), type, action, time));
    return log;
}
bool ShopManager::createImport(string& id) {
    return mutateWithID(Operation::ImportCreate, id, [&](string& savedID) {
        string next = IDGenerator::generate("PN", data->imports.getNextNumber());
        string time = now();
        auto log = prepareLog(next, TransactionType::Import, TransactionAction::Created, time);
        if (log.empty() || !data->imports.createReceipt(time, savedID)) return result(false, "Khong the tao phieu nhap");
        data->history.append(std::move(log));
        return true;
    });
}
bool ShopManager::setDraftCustomer(const string& invoice, const string& customer) {
    return mutate(Operation::InvoiceCustomer, [&] {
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
    }, invoice);
}
bool ShopManager::createInvoice(const string& customer, string& id) {
    return mutateWithID(Operation::InvoiceCreate, id, [&](string& savedID) {
        string next = data->nextInvoiceID(), time = now();
        auto log = prepareLog(next, TransactionType::Export, TransactionAction::Created, time);
        if (log.empty() || !InvoiceManager(*data).create(next, time, customer, auth.getCurrentEmployeeID()))
            return result(false, "Khach hang khong hoat dong hoac het ma hoa don");
        savedID.swap(next);
        data->history.append(std::move(log));
        return true;
    });
}
bool ShopManager::changeDocument(const string& id, TransactionType type, bool cancel) {
    bool importing = type == TransactionType::Import;
    Operation operation = importing ? Operation::ImportTransition :
                          cancel ? Operation::InvoiceCancel : Operation::InvoiceComplete;
    return mutate(operation, [&] {
        if (!importing && !allowedInvoice(id)) return result(false, "Hoa don khong thuoc nhan vien");
        if (!importing && cancel && !hasPermission(Permission::CancelCompletedInvoice) && !data->invoices.findIf([&](const InvoiceReceipt& r) {
            return r.getID() == id && r.getStatus() == InvoiceStatus::Draft;
        })) return result(false, "Chi Admin duoc huy hoa don da xac nhan");
        auto action = cancel ? TransactionAction::Cancelled : TransactionAction::Completed;
        auto log = prepareLog(id, type, action, now());
        if (log.empty()) return result(false, "Het ma lich su");
        bool ok;
        if (importing) ok = cancel ? data->imports.cancelReceipt(id) : data->imports.completeReceipt(id);
        else {
            InvoiceManager invoices(*data);
            ok = cancel ? invoices.cancel(id) : invoices.complete(id, false);
        }
        if (!ok) return result(false, "Chung tu, trang thai hoac ton kho khong hop le");
        data->history.append(std::move(log));
        return true;
    }, id);
}
bool ShopManager::completeImport(const string& id) { return changeDocument(id, TransactionType::Import, false); }
bool ShopManager::cancelImport(const string& id) { return changeDocument(id, TransactionType::Import, true); }
bool ShopManager::completeInvoice(const string& id) { return changeDocument(id, TransactionType::Export, false); }
bool ShopManager::cancelInvoice(const string& id) { return changeDocument(id, TransactionType::Export, true); }
