#include "../ui/Fluent.h"
#include "../ui/MainWindow.h"
#include <QApplication>
#include <QMessageBox>
#include <QTemporaryDir>

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    applyFluentLight(app);

    QTemporaryDir temp;
    if (!temp.isValid()) return 1;
    const std::filesystem::path data(temp.path().toStdWString());
    const auto fixture = std::filesystem::path(__FILE__).parent_path() / "fixtures/data";
    std::error_code error;
    std::filesystem::copy(fixture, data, std::filesystem::copy_options::recursive, error);
    if (error) {
        QMessageBox::critical(nullptr, "UI test", QString::fromStdString(error.message()));
        return 1;
    }

    ShopManager shop(data);
    const std::string password = "ui-test";
    std::string customerID;
    if (!shop.initialize() ||
        !shop.setupAdmin("Admin test", "0901111111", "admin", password, password) ||
        !shop.login("admin", password) ||
        !shop.addCustomer("Nguyễn Văn An", "0901234567", "Đà Nẵng", customerID) ||
        !shop.addCustomer("Nguyễn Văn An", "0907654321", "Đà Nẵng", customerID)) {
        QMessageBox::critical(nullptr, "UI test", QString::fromStdString(shop.lastError()));
        return 1;
    }

    MainWindow window(shop);
    window.show();
    return app.exec();
}
