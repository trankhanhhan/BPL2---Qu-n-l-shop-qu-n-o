#include "FileHandler.h"
#include "../bll/AuthManager.h"
#include "../bll/PasswordHasher.h"
#include "../bll/ManagerUtils.h"
#include "../bll/IDGenerator.h"
#include <array>
#include <algorithm>
#include <initializer_list>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>

namespace fs = std::filesystem;
namespace {
using Data = FileHandler::Data;
using Fields = std::array<std::string, 8>;

void require(bool ok, const std::string& message) {
    if (!ok) throw std::runtime_error(message);
}

int number(const std::string& value) {
    std::istringstream input(value);
    input.imbue(std::locale::classic());
    int result;
    require(!value.empty() && value.front() != '+' &&
            (input >> std::noskipws >> result) && input.eof() && result >= 0,
            "So nguyen khong hop le");
    return result;
}

double price(const std::string& value) {
    std::istringstream input(value);
    input.imbue(std::locale::classic());
    double result;
    require((input >> std::noskipws >> result) && input.eof() && std::isfinite(result) && result >= 0, "Gia khong hop le");
    return result;
}

bool active(const std::string& value) {
    require(value == "0" || value == "1", "Trang thai phai la 0 hoac 1");
    return value == "1";
}

template<class T>
const T* findID(const DoublyLinkedList<T>& items, const std::string& id) {
    return items.findIf([&](const T& item) { return item.getID() == id; });
}

void checkID(const std::string& id, const std::string& prefix) {
    int seq = ManagerUtils::sequenceOf(id, prefix);
    require(seq > 0 && seq < INT_MAX, "Ma khong hop le: " + id);
}

template<class T>
void uniqueID(const DoublyLinkedList<T>& items, const std::string& id, const std::string& prefix) {
    checkID(id, prefix);
    require(!findID(items, id), "Trung ma: " + id);
}

// File rong bieu dien danh sach rong. Dong chu thich khong phai ban ghi.
template<class F>
void readRows(const fs::path& path, unsigned count, F accept, bool legacyEmployee = false, bool* adminInitialized = nullptr) {
    std::ifstream input(path, std::ios::binary);
    require(input.is_open(), "Khong mo duoc " + path.string());
    std::string line;
    unsigned lineNo = 0;
    try {
        while (std::getline(input, line)) {
            ++lineNo;
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (adminInitialized && line == "# ADMIN_INITIALIZED") *adminInitialized = true;
            if (ManagerUtils::isBlank(line) || line.front() == '#') continue;
            require(line.find('\r') == std::string::npos, "Ky tu xuong dong trong truong");
            Fields fields;
            // Dong cu co 6 truong: giu nhan vien, dung ma lam username cho kich hoat.
            unsigned columns = count;
            if (legacyEmployee && std::count(line.begin(), line.end(), '|') == 5) columns = 6;
            size_t start = 0;
            for (unsigned i = 0; i < columns; ++i) {
                size_t end = line.find('|', start);
                require((end == std::string::npos) == (i + 1 == columns), "Sai so truong");
                fields[i] = line.substr(start, end - start);
                start = end + 1;
            }
            if (legacyEmployee && columns == 6) fields[6] = fields[0];
            accept(fields, lineNo);
        }
        require(!input.bad() && input.eof(), "Loi doc");
    } catch (const std::exception& e) {
        throw std::runtime_error(path.string() + ":" + std::to_string(lineNo) + ": " + e.what());
    }
}

std::string priceText(double value) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::setprecision(std::numeric_limits<double>::max_digits10) << value;
    return out.str();
}

// Moi lan goi ghi mot ban ghi TXT, truong dau tien la ma.
void row(std::ostream& out, unsigned& lineNo, std::initializer_list<std::string> fields) {
    ++lineNo;
    bool first = true;
    for (const std::string& value : fields) {
        require(ManagerUtils::canStore(value), "Truong chua ky tu cam");
        if (first) {
            require(!value.empty() && value.front() != '#', "Ma ban ghi khong hop le");
            first = false;
        } else {
            out << '|';
        }
        out << value;
    }
    out << '\n';
}

template<class F>
void writeRows(const fs::path& path, F write) {
    std::ofstream out;
    unsigned lineNo = 0;
    try {
        out.exceptions(std::ios::failbit | std::ios::badbit);
        out.open(path, std::ios::binary);
        out.imbue(std::locale::classic());
        write(out, lineNo);
        out.close();
    } catch (const std::exception& e) {
        throw std::runtime_error(path.string() + ":" + std::to_string(lineNo) + ": " + e.what());
    }
}

void loadCategories(const fs::path& dir, Data& d) {
    readRows(dir / "categories.txt", 3, [&](const Fields& f, unsigned) {
        Category item(f[0], f[1]);
        if (!active(f[2])) item.softDelete();
        require(d.categories.addExisting(item), "Danh muc sai hoac trung ma");
    });
}

void saveCategories(const fs::path& dir, const Data& d) {
    writeRows(dir / "categories.txt", [&](std::ostream& out, unsigned& lineNo) {
        d.categories.getAll().forEach([&](const auto& item) {
            row(out, lineNo, {item.getID(), item.getName(), std::to_string(item.getStatus())});
        });
    });
}

void loadProducts(const fs::path& dir, Data& d, bool includeCost = true) {
    readRows(dir / "products.txt", 8, [&](const Fields& f, unsigned) {
        Product item(f[0], f[1], f[2], f[3], f[4], includeCost ? price(f[5]) : 0, price(f[6]));
        if (!active(f[7])) item.softDelete();
        require(d.products.addExisting(item), "San pham sai, trung ma hoac thieu danh muc");
    });
}

void saveProducts(const fs::path& dir, const Data& d) {
    writeRows(dir / "products.txt", [&](std::ostream& out, unsigned& lineNo) {
        d.products.getAll().forEach([&](const auto& item) {
            row(out, lineNo, {item.getID(), item.getName(), item.getCategoryID(), 
                               item.getBrand(), item.getMaterial(), priceText(item.getImportPrice()), 
                               priceText(item.getSalePrice()), std::to_string(item.getStatus())});
        });
    });
}

void loadVariants(const fs::path& dir, Data& d) {
    readRows(dir / "variants.txt", 6, [&](const Fields& f, unsigned) {
        Variant item(f[0], f[1], f[2], f[3], number(f[4]));
        if (!active(f[5])) item.softDelete();
        require(d.variants.addExisting(item), "Bien the sai, trung hoac thieu san pham");
    });
}

void saveVariants(const fs::path& dir, const Data& d) {
    writeRows(dir / "variants.txt", [&](std::ostream& out, unsigned& lineNo) {
        d.variants.getAll().forEach([&](const auto& item) {
            row(out, lineNo, {item.getID(), item.getProductID(), item.getColor(), 
                               item.getSize(), std::to_string(item.getStockQuantity()), std::to_string(item.getStatus())});
        });
    });
}

void loadCustomers(const fs::path& dir, Data& d) {
    readRows(dir / "customers.txt", 6, [&](const Fields& f, unsigned) {
        uniqueID(d.customers, f[0], "KH");
        Customer item(f[0], f[1], f[2], f[3]);
        item.setLoyaltyPoints(number(f[4]));
        item.setStatus(active(f[5]));
        d.customers.pushBack(item);
    });
}

void saveCustomers(const fs::path& dir, const Data& d) {
    writeRows(dir / "customers.txt", [&](std::ostream& out, unsigned& lineNo) {
        d.customers.forEach([&](const auto& item) {
            row(out, lineNo, {item.getID(), item.getName(), item.getPhone(), 
                               item.getAddress(), std::to_string(item.getLoyaltyPoints()), std::to_string(item.getStatus())});
        });
    });
}

void loadEmployees(const fs::path& dir, Data& d, bool withProfiles = true) {
    readRows(dir / "employees.txt", 8, [&](const Fields& f, unsigned) {
        uniqueID(d.employees, f[0], "NV");
        require(f[3] == "ADMIN" || f[3] == "EMPLOYEE", "Sai chuc vu");
        Employees item(f[0], f[1], withProfiles ? f[2] : "", f[3]);
        if (withProfiles) item.setAttendance(number(f[4]));
        item.setStatus(active(f[5]));
        require(!ManagerUtils::isBlank(f[6]) && !d.employees.findIf([&](const Employees& e) {
            return e.getUsername() == f[6];
        }), "Username rong hoac trung");
        require(f[7].empty() || PasswordHasher::validFormat(f[7]), "Sai dinh dang passwordHash");
        item.setUsername(f[6]);
        item.setPasswordHash(f[7]);
        d.employees.pushBack(item);
    }, true);
}

void saveEmployees(const fs::path& dir, const Data& d) {
    writeRows(dir / "employees.txt", [&](std::ostream& out, unsigned& lineNo) {
        d.employees.forEach([&](const auto& item) {
            row(out, lineNo, {item.getID(), item.getName(), item.getPhone(), 
                               item.getPosition(), std::to_string(item.getAttendance()), std::to_string(item.getStatus()),
                               item.getUsername(), item.getPasswordHash()});
        });
    });
}

void loadHistory(const fs::path& dir, Data& d, bool validateReferences = true) {
    readRows(dir / "transaction_history.txt", 6, [&](const Fields& f, unsigned) {
        uniqueID(d.history, f[0], "LS");
        if (validateReferences) require(findID(d.employees, f[2]), "Thieu nhan vien");
        require(f[3] == "IMPORT" || f[3] == "EXPORT", "Sai loai giao dich");
        bool importing = f[3] == "IMPORT";
        if (validateReferences)
            require(importing ? d.imports.findByID(f[1]) != nullptr : findID(d.invoices, f[1]) != nullptr, "Thieu chung tu");
        require(f[4] == "CREATED" || f[4] == "COMPLETED" || f[4] == "CANCELLED", "Sai hanh dong");
        require(!ManagerUtils::isBlank(f[5]), "Thieu thoi gian");
        auto action = f[4] == "CREATED" ? TransactionAction::Created :
                      f[4] == "COMPLETED" ? TransactionAction::Completed : TransactionAction::Cancelled;
        d.history.pushBack(TransactionHistory(f[0], f[1], f[2], importing ? TransactionType::Import : TransactionType::Export, action, f[5]));
    }, false, &d.adminInitialized);
}

std::string typeText(TransactionType type) {
    switch (type) {
        case TransactionType::Import: return "IMPORT";
        case TransactionType::Export: return "EXPORT";
    }
    return "";
}

std::string actionText(TransactionAction action) {
    switch (action) {
        case TransactionAction::Created: return "CREATED";
        case TransactionAction::Completed: return "COMPLETED";
        case TransactionAction::Cancelled: return "CANCELLED";
    }
    return "";
}

void saveHistory(const fs::path& dir, const Data& d) {
    writeRows(dir / "transaction_history.txt", [&](std::ostream& out, unsigned& lineNo) {
        // Dau khoi tao nam ngoai employees.txt de phat hien file nhan vien bi mat noi dung.
        if (d.adminInitialized) {
            out << "# ADMIN_INITIALIZED\n";
            ++lineNo;
        }
        d.history.forEach([&](const auto& item) {
            row(out, lineNo, {item.getID(), item.getDocumentID(), item.getEmployeeID(), 
                               typeText(item.getType()), actionText(item.getAction()), item.getTimestamp()});
        });
    });
}

void loadImports(const fs::path& dir, Data& d) {
    struct Pending {
        ImportReceipt receipt;
        std::string status;
        unsigned line;
    };
    DoublyLinkedList<Pending> pending;
    DoublyLinkedList<std::string> detailIDs;
    auto headers = dir / "import_receipts.txt";
    readRows(headers, 3, [&](const Fields& f, unsigned line) {
        checkID(f[0], "PN");
        require(!pending.findIf([&](const Pending& p) { return p.receipt.getId() == f[0]; }), "Trung ma chung tu");
        require(!ManagerUtils::isBlank(f[1]), "Thieu ngay");
        
        pending.pushBack({ImportReceipt(f[0], f[1]), f[2], line});
    });
    readRows(dir / "import_details.txt", 5, [&](const Fields& f, unsigned) {
        auto parent = pending.findIf([&](const Pending& p) { return p.receipt.getId() == f[0]; });
        require(parent && d.variants.findByID(f[2]), "Thieu chung tu cha hoac bien the");
        checkID(f[1], "CTPN");
        require(!detailIDs.findIf([&](const std::string& id) { return id == f[1]; }), "Trung ma chi tiet");
        require(parent->receipt.addDetail(ImportDetail(f[1], f[2], number(f[3]), price(f[4]))), "Chi tiet khong hop le");
        detailIDs.pushBack(f[1]);
    });
    // Chi doi trang thai cua model, khong goi nghiep vu cap nhat ton kho.
    pending.forEach([&](Pending& p) {
        bool valid = p.status == "DRAFT" ||
            (p.status == "CONFIRMED" && p.receipt.confirm()) ||
            (p.status == "COMPLETED" && p.receipt.complete()) ||
            (p.status == "CANCELLED" && p.receipt.cancel());
        require(valid && d.imports.addExisting(p.receipt), headers.string() + ":" + std::to_string(p.line) + ": Chung tu khong hop le");
        
    });
}

void saveImports(const fs::path& dir, const Data& d) {
    writeRows(dir / "import_receipts.txt", [&](std::ostream& out, unsigned& lineNo) {
        out << "# NEXT " << d.imports.getNextNumber() << ' ' << d.imports.getNextDetailNumber() << '\n';
        ++lineNo;
        d.imports.getAll().forEach([&](const ImportReceipt& r) {
            
            const char* status = r.getStatus() == ImportStatus::Draft ? "DRAFT" :
                r.getStatus() == ImportStatus::Confirmed ? "CONFIRMED" :
                r.getStatus() == ImportStatus::Completed ? "COMPLETED" : "CANCELLED";
            row(out, lineNo, {r.getId(), r.getDate(), status});
        });
    });
    writeRows(dir / "import_details.txt", [&](std::ostream& out, unsigned& lineNo) {
        d.imports.getAll().forEach([&](const ImportReceipt& r) {
            r.getDetails().forEach([&](const ImportDetail& item) {
                row(out, lineNo, {r.getId(), item.getID(), item.getVariantID(), 
                               std::to_string(item.getQuantity()), priceText(item.getImportPrice())});
            });
        });
    });
}

void loadInvoices(const fs::path& dir, Data& d, const std::string& owner = {},
                  const std::string& document = {}, bool validateReferences = true) {
    struct Pending {
        InvoiceReceipt receipt;
        std::string status;
        unsigned line;
    };
    DoublyLinkedList<Pending> pending;
    DoublyLinkedList<std::string> detailIDs;
    auto headers = dir / "invoice_receipts.txt";
    DoublyLinkedList<std::string> skipped;
    DoublyLinkedList<std::string> receiptIDs;
    readRows(headers, 5, [&](const Fields& f, unsigned line) {
        checkID(f[0], "HD");
        require(!receiptIDs.findIf([&](const std::string& id) { return id == f[0]; }), "Trung ma chung tu");
        receiptIDs.pushBack(f[0]);
        if ((!owner.empty() && f[3] != owner) || (!document.empty() && f[0] != document)) {
            skipped.pushBack(f[0]);
            d.lastInvoiceNumber = std::max(d.lastInvoiceNumber, ManagerUtils::sequenceOf(f[0], "HD"));
            return;
        }
        require(!ManagerUtils::isBlank(f[1]), "Thieu ngay");
        if (validateReferences)
            require(findID(d.customers, f[2]) && findID(d.employees, f[3]), "Thieu khach hang hoac nhan vien");
        pending.pushBack({InvoiceReceipt(f[0], f[1], f[2], f[3]), f[4], line});
    });
    if (!document.empty() && pending.empty()) return;
    readRows(dir / "invoice_details.txt", 5, [&](const Fields& f, unsigned) {
        checkID(f[1], "CTHD");
        require(!detailIDs.findIf([&](const std::string& id) { return id == f[1]; }), "Trung ma chi tiet");
        detailIDs.pushBack(f[1]);
        if (skipped.findIf([&](const std::string& id) { return id == f[0]; })) {
            d.lastInvoiceDetailNumber = std::max(d.lastInvoiceDetailNumber, ManagerUtils::sequenceOf(f[1], "CTHD"));
            return;
        }
        auto parent = pending.findIf([&](const Pending& p) { return p.receipt.getID() == f[0]; });
        require(parent && (!validateReferences || d.variants.findByID(f[2])), "Thieu chung tu cha hoac bien the");
        require(parent->receipt.addDetail(InvoiceDetail(f[1], f[0], f[2], number(f[3]), price(f[4]))), "Chi tiet khong hop le");
    });
    // Chi doi trang thai cua model, khong goi nghiep vu cap nhat ton kho.
    pending.forEach([&](Pending& p) {
        bool valid = p.status == "DRAFT" ||
            (p.status == "COMPLETED" && p.receipt.complete()) ||
            (p.status == "CANCELLED" && p.receipt.cancel());
        require(valid, headers.string() + ":" + std::to_string(p.line) + ": Chung tu khong hop le");
        d.invoices.pushBack(p.receipt);
    });
}

// TXT khong co chi muc. Doc tung dong va giu nguyen cac dong ngoai pham vi.
template<class Keep>
void copyRows(std::ostream& out, unsigned& lineNo, const fs::path& source, Keep keep) {
    std::ifstream input(source, std::ios::binary);
    require(input.is_open(), "Khong mo duoc " + source.string());
    std::string line;
    while (std::getline(input, line)) {
        std::string record = line;
        if (!record.empty() && record.back() == '\r') record.pop_back();
        if (ManagerUtils::isBlank(record) || record.front() == '#' || keep(record)) {
            out << line << '\n';
            ++lineNo;
        }
    }
    require(!input.bad() && input.eof(), "Loi doc " + source.string());
}

// Ban hang chi can biet bien the nao da duoc nhap. Khong nap gia nhap
// hoac tao danh sach phieu nhap trong phien Employee.
bool lockSoldImports(const fs::path& source, const fs::path& temp, const InvoiceReceipt& invoice) {
    DoublyLinkedList<std::string> confirmed;
    DoublyLinkedList<std::string> used;
    const auto receipts = source / "import_receipts.txt";
    readRows(receipts, 3, [&](const Fields& fields, unsigned) {
        if (fields[2] == "CONFIRMED") confirmed.pushBack(fields[0]);
    });
    if (confirmed.empty()) return false;

    readRows(source / "import_details.txt", 5, [&](const Fields& fields, unsigned) {
        auto matches = [&](const std::string& id) { return id == fields[0]; };
        if (confirmed.findIf(matches) && !used.findIf(matches) &&
            invoice.getDetails().findIf([&](const InvoiceDetail& line) {
                return line.getVariantID() == fields[2];
            })) used.pushBack(fields[0]);
    });
    if (used.empty()) return false;

    writeRows(temp / "import_receipts.txt", [&](std::ostream& out, unsigned& lineNo) {
        copyRows(out, lineNo, receipts, [&](const std::string& record) {
            auto id = record.substr(0, record.find('|'));
            if (!used.findIf([&](const std::string& item) { return item == id; })) return true;
            out << record.substr(0, record.rfind('|') + 1) << "COMPLETED\n";
            ++lineNo;
            return false;
        });
    });
    return true;
}

void saveInvoices(const fs::path& dir, const Data& d, const fs::path& source = {}) {
    auto keep = [&](const std::string& record) {
        return !findID(d.invoices, record.substr(0, record.find('|')));
    };
    writeRows(dir / "invoice_receipts.txt", [&](std::ostream& out, unsigned& lineNo) {
        if (!source.empty()) copyRows(out, lineNo, source / "invoice_receipts.txt", keep);
        d.invoices.forEach([&](const InvoiceReceipt& r) {
            require(!r.getDetails().empty() || r.getTotalAmount() == 0, "Hoa don co tong tien nhung thieu chi tiet");
            const char* status = r.getStatus() == InvoiceStatus::Draft ? "DRAFT" :
                r.getStatus() == InvoiceStatus::Completed ? "COMPLETED" : "CANCELLED";
            row(out, lineNo, {r.getID(), r.getInvoiceDate(), r.getCustomerID(), 
                               r.getEmployeeID(), status});
        });
    });
    writeRows(dir / "invoice_details.txt", [&](std::ostream& out, unsigned& lineNo) {
        if (!source.empty()) copyRows(out, lineNo, source / "invoice_details.txt", keep);
        d.invoices.forEach([&](const InvoiceReceipt& r) {
            r.getDetails().forEach([&](const InvoiceDetail& item) {
                row(out, lineNo, {r.getID(), item.getInvoice_detailID(), item.getVariantID(), 
                               std::to_string(item.getQuantity()), priceText(item.getUnitPrice())});
            });
        });
    });
}

void restoreImportCounters(const fs::path& dir, Data& d) {
    std::ifstream input(dir / "import_receipts.txt");
    std::string line;
    if (std::getline(input, line) && line.rfind("# NEXT ", 0) == 0) {
        std::istringstream values(line.substr(7));
        int receipt, detail;
        std::string extra;
        require((values >> receipt >> detail) && !(values >> extra) &&
                d.imports.restoreIDCounters(receipt, detail), "import_receipts.txt:1: Bo dem sai");
    }
}

void validateAdmin(Data& d) {
    if (d.employees.findIf([](const Employees& e) { return !e.getPasswordHash().empty(); }))
        d.adminInitialized = true;
    if (d.adminInitialized) {
        require(d.employees.findIf([](const Employees& e) {
            return e.getStatus() && e.getPosition() == "ADMIN" && !e.getPasswordHash().empty();
        }), "employees.txt: He thong da thiet lap nhung thieu Admin hoat dong co mat khau");
    }
}

void readData(const fs::path& dir, Data& d) {
    loadCategories(dir, d);
    loadProducts(dir, d);
    loadVariants(dir, d);
    loadCustomers(dir, d);
    loadEmployees(dir, d);
    loadImports(dir, d);
    loadInvoices(dir, d);
    loadHistory(dir, d);
    validateAdmin(d);
    restoreImportCounters(dir, d);
}

}

FileHandler::FileHandler(fs::path path) : directory(std::move(path)) {}

namespace {
std::string nextID(const std::string& prefix, int maximum) {
    return maximum >= INT_MAX - 1 ? "" : IDGenerator::generate(prefix, maximum + 1);
}

template<class T>
std::string nextRecordID(const DoublyLinkedList<T>& list, const std::string& prefix, int maximum = 0) {
    list.forEach([&](const T& item) {
        maximum = std::max(maximum, ManagerUtils::sequenceOf(item.getID(), prefix));
    });
    return nextID(prefix, maximum);
}
}

std::string FileHandler::Data::nextCustomerID() const { return nextRecordID(customers, "KH"); }
std::string FileHandler::Data::nextEmployeeID() const { return nextRecordID(employees, "NV"); }
std::string FileHandler::Data::nextInvoiceID() const { return nextRecordID(invoices, "HD", lastInvoiceNumber); }
std::string FileHandler::Data::nextHistoryID() const { return nextRecordID(history, "LS", lastHistoryNumber); }
std::string FileHandler::Data::nextInvoiceDetailID() const {
    int maximum = lastInvoiceDetailNumber;
    invoices.forEach([&](const InvoiceReceipt& receipt) {
        receipt.getDetails().forEach([&](const InvoiceDetail& detail) {
            maximum = std::max(maximum, ManagerUtils::sequenceOf(detail.getInvoice_detailID(), "CTHD"));
        });
    });
    return nextID("CTHD", maximum);
}

namespace {
template<class Stage>
bool replaceFiles(const fs::path& directory, std::string& error, Stage stage) {
    auto temp = directory / ".filehandler-tmp";
    DoublyLinkedList<std::string> selected;
    size_t installed = 0;
    bool ownsTemp = false;
    try {
        fs::create_directories(directory);
        require(fs::create_directory(temp), "Thu muc tam da ton tai: " + temp.string());
        ownsTemp = true;
        stage(temp, selected);
        auto backup = temp / "backup";
        fs::create_directory(backup);
        selected.forEach([&](const std::string& name) {
            if (fs::exists(directory / name))
                fs::copy_file(directory / name, backup / name);
        });
        selected.forEach([&](const std::string& name) {
            fs::rename(temp / name, directory / name);
            ++installed;
        });
        std::error_code cleanup;
        fs::remove_all(temp, cleanup);
        error.clear();
        return true;
    } catch (const std::exception& e) {
        error = e.what();
        try {
            size_t restored = 0;
            selected.forEach([&](const std::string& name) {
                if (restored++ >= installed) return;
                auto old = temp / "backup" / name;
                if (fs::exists(old)) fs::rename(old, directory / name);
                else fs::remove(directory / name);
            });
            if (ownsTemp) fs::remove_all(temp);
        } catch (const std::exception& rollback) {
            error += std::string("; Loi khoi phuc: ") + rollback.what();
        }
        return false;
    }
}
}

FileHandler::Lock::Lock(const fs::path& directory, std::string& error)
    : path(directory / ".shop-lock") {
    std::error_code ec;
    held = fs::create_directory(path, ec);
    if (!held) {
        error = "Du lieu dang duoc su dung hoac khong the khoa: " + path.string();
        return;
    }
    if (fs::exists(directory / ".filehandler-tmp" / "backup", ec) || ec) {
        fs::remove(path, ec);
        held = false;
        error = "Can khoi phuc du lieu tu giao dich TXT dang do";
    }
}

FileHandler::Lock::~Lock() {
    if (!held) return;
    std::error_code ec;
    fs::remove(path, ec);
}

bool FileHandler::readAccounts(Data& data, std::string& error, bool withProfiles) const {
    try {
        Data fresh;
        loadEmployees(directory, fresh, withProfiles);
        // Dau do phien ban cu ghi o dau file. Chi kiem tra khi khong con mat khau.
        if (!fresh.employees.findIf([](const Employees& e) { return !e.getPasswordHash().empty(); })) {
            std::ifstream input(directory / "transaction_history.txt", std::ios::binary);
            require(input.is_open(), "Khong doc duoc dau khoi tao Admin");
            std::string marker;
            if (input.peek() == '#') std::getline(input, marker);
            require(!input.bad(), "Loi doc dau khoi tao Admin");
            fresh.adminInitialized = marker == "# ADMIN_INITIALIZED" || marker == "# ADMIN_INITIALIZED\r";
        }
        validateAdmin(fresh);
        data.adminInitialized = fresh.adminInitialized;
        data.employees = std::move(fresh.employees);
        error.clear();
        return true;
    } catch (const std::exception& ex) {
        error = ex.what();
        return false;
    }
}

bool FileHandler::bootstrapAdmin(const Data& data, std::string& error) const {
    return replaceFiles(directory, error, [&](const fs::path& temp, auto& selected) {
        saveEmployees(temp, data);
        writeRows(temp / "transaction_history.txt", [&](std::ostream& out, unsigned& lineNo) {
            out << "# ADMIN_INITIALIZED\n";
            ++lineNo;
            copyRows(out, lineNo, directory / "transaction_history.txt", [](const auto&) { return true; });
        });
        selected.pushBack("employees.txt");
        selected.pushBack("transaction_history.txt");
    });
}

Permission FileHandler::requiredPermission(Operation operation) {
    switch (operation) {
    case Operation::Categories:
    case Operation::Products:
    case Operation::Stock: return Permission::ReadCatalog;
    case Operation::Customers: return Permission::ReadCustomers;
    case Operation::WriteCustomers: return Permission::EditCustomers;
    case Operation::CustomerStatus: return Permission::ManageCustomers;
    case Operation::Employees:
    case Operation::WriteEmployees: return Permission::ManageEmployees;
    case Operation::ChangePassword: return Permission::ChangePassword;
    case Operation::Invoices: return Permission::ReadInvoices;
    case Operation::WriteInvoices:
    case Operation::InvoiceCustomer:
    case Operation::InvoiceRemoveLine:
    case Operation::InvoiceCreate:
    case Operation::InvoiceComplete:
    case Operation::InvoiceCancel: return Permission::ManageInvoices;
    case Operation::Imports:
    case Operation::ImportsByEmployee:
    case Operation::WriteImports:
    case Operation::ImportTransition:
    case Operation::ImportCreate: return Permission::ManageImports;
    case Operation::History: return Permission::ReadHistory;
    case Operation::Reports: return Permission::ReadReports;
    case Operation::WriteCategories:
    case Operation::WriteProducts:
    case Operation::WriteStock: return Permission::ManageCatalog;
    }
    throw std::logic_error("Thao tac du lieu khong hop le");
}

bool FileHandler::read(Operation op, const AuthManager& auth, Data& d, std::string& error, const std::string& document) const {
    if (!auth.hasPermission(requiredPermission(op))) {
        error = "Khong du quyen";
        return false;
    }
    try {
        auto products = [&] {
            loadCategories(directory, d);
            loadProducts(directory, d, auth.hasPermission(Permission::ViewImportPrice));
        };
        auto stock = [&] {
            products();
            loadVariants(directory, d);
        };
        auto imports = [&] {
            loadImports(directory, d);
            restoreImportCounters(directory, d);
        };
        auto invoices = [&] {
            std::string owner = auth.hasPermission(Permission::ViewAllInvoices) ? "" : auth.getCurrentEmployeeID();
            loadInvoices(directory, d, owner, document, false);
        };
        auto invoiceForWrite = [&] {
            require(!document.empty(), "Thieu ma hoa don");
            invoices();
            auto invoice = findID(d.invoices, document);
            require(invoice, "Hoa don khong ton tai hoac khong thuoc nhan vien");
            return invoice;
        };
        auto historyCounter = [&] {
            readRows(directory / "transaction_history.txt", 6, [&](const Fields& f, unsigned) {
                checkID(f[0], "LS");
                d.lastHistoryNumber = std::max(d.lastHistoryNumber, ManagerUtils::sequenceOf(f[0], "LS"));
            });
        };
        switch (op) {
        case Operation::Categories:
        case Operation::WriteCategories: loadCategories(directory, d); break;
        case Operation::Products:
        case Operation::WriteProducts: products(); break;
        case Operation::Stock:
        case Operation::WriteStock: stock(); break;
        case Operation::Customers:
        case Operation::WriteCustomers:
        case Operation::CustomerStatus: loadCustomers(directory, d); break;
        case Operation::Employees:
        case Operation::WriteEmployees:
        case Operation::ChangePassword: return readAccounts(d, error, true);
        case Operation::Invoices: invoices(); break;
        case Operation::WriteInvoices: invoiceForWrite(); stock(); break;
        case Operation::InvoiceCustomer: invoiceForWrite(); loadCustomers(directory, d); break;
        case Operation::InvoiceRemoveLine: invoiceForWrite(); break;
        case Operation::InvoiceCreate:
            readRows(directory / "invoice_receipts.txt", 5, [&](const Fields& f, unsigned) {
                checkID(f[0], "HD");
                d.lastInvoiceNumber = std::max(d.lastInvoiceNumber, ManagerUtils::sequenceOf(f[0], "HD"));
            });
            loadCustomers(directory, d);
            historyCounter();
            break;
        case Operation::InvoiceComplete:
            invoiceForWrite();
            stock();
            loadCustomers(directory, d);
            historyCounter();
            break;
        case Operation::InvoiceCancel: {
            auto invoice = invoiceForWrite();
            if (invoice->getStatus() == InvoiceStatus::Completed) {
                require(auth.hasPermission(Permission::CancelCompletedInvoice), "Chi Admin duoc huy hoa don da xac nhan");
                stock();
            }
            historyCounter();
            break;
        }
        case Operation::ImportsByEmployee: loadHistory(directory, d, false); [[fallthrough]];
        case Operation::Imports:
        case Operation::WriteImports: stock(); imports(); break;
        case Operation::ImportCreate:
        case Operation::ImportTransition: stock(); imports(); historyCounter(); break;
        case Operation::History: loadHistory(directory, d, false); break;
        case Operation::Reports: readData(directory, d); break;
        }
        error.clear();
        return true;
    } catch (const std::exception& ex) {
        error = ex.what();
        return false;
    }
}

bool FileHandler::write(Operation op, const AuthManager& auth, const Data& d, std::string& error) const {
    if (!auth.hasPermission(requiredPermission(op))) {
        error = "Khong du quyen";
        return false;
    }
    return replaceFiles(directory, error, [&](const fs::path& temp, auto& selected) {
        auto stock = [&] {
            saveVariants(temp, d);
            selected.pushBack("variants.txt");
        };
        auto imports = [&] {
            saveImports(temp, d);
            selected.pushBack("import_receipts.txt");
            selected.pushBack("import_details.txt");
        };
        auto invoices = [&] {
            bool all = auth.hasPermission(Permission::ViewAllInvoices);
            if (!all) d.invoices.forEach([&](const InvoiceReceipt& invoice) {
                require(invoice.getEmployeeID() == auth.getCurrentEmployeeID(), "Hoa don khong thuoc nhan vien");
            });
            saveInvoices(temp, d, directory);
            selected.pushBack("invoice_receipts.txt");
            selected.pushBack("invoice_details.txt");
        };
        auto appendHistory = [&] {
            writeRows(temp / "transaction_history.txt", [&](std::ostream& out, unsigned& lineNo) {
                copyRows(out, lineNo, directory / "transaction_history.txt", [](const auto&) { return true; });
                d.history.forEach([&](const TransactionHistory& item) {
                    row(out, lineNo, {item.getID(), item.getDocumentID(), item.getEmployeeID(),
                                      typeText(item.getType()), actionText(item.getAction()), item.getTimestamp()});
                });
            });
            selected.pushBack("transaction_history.txt");
        };
        switch (op) {
        case Operation::WriteCategories: saveCategories(temp, d); selected.pushBack("categories.txt"); break;
        case Operation::WriteProducts: saveProducts(temp, d); selected.pushBack("products.txt"); break;
        case Operation::WriteStock: stock(); break;
        case Operation::WriteCustomers:
        case Operation::CustomerStatus: saveCustomers(temp, d); selected.pushBack("customers.txt"); break;
        case Operation::WriteEmployees:
        case Operation::ChangePassword: saveEmployees(temp, d); selected.pushBack("employees.txt"); break;
        case Operation::WriteImports: imports(); break;
        case Operation::ImportCreate: imports(); appendHistory(); break;
        case Operation::ImportTransition: imports(); stock(); appendHistory(); break;
        case Operation::WriteInvoices:
        case Operation::InvoiceCustomer:
        case Operation::InvoiceRemoveLine: invoices(); break;
        case Operation::InvoiceCreate: invoices(); appendHistory(); break;
        case Operation::InvoiceComplete: {
            auto entry = d.history.findIf([](const TransactionHistory&) { return true; });
            auto invoice = entry ? findID(d.invoices, entry->getDocumentID()) : nullptr;
            require(invoice, "Thieu hoa don vua xac nhan");
            if (lockSoldImports(directory, temp, *invoice)) selected.pushBack("import_receipts.txt");
            invoices();
            stock();
            appendHistory();
            break;
        }
        case Operation::InvoiceCancel:
            invoices();
            if (!d.variants.getAll().empty()) stock();
            appendHistory();
            break;
        default: throw std::logic_error("Thao tac chi doc");
        }
    });
}
