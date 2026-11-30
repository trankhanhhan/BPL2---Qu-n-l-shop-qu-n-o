#include "AuthDialog.h"
#include "MainWindow.h"
#include <QApplication>
#include <QEventLoop>
#include <QDir>
#include <QFileInfo>
#include "Fluent.h"
#include <QMessageBox>

int main(int argc,char** argv) {
    QApplication app(argc,argv);
    app.setApplicationName("Quản lý cửa hàng quần áo");
    applyFluentLight(app);
    app.setQuitOnLastWindowClosed(false);
    const auto args = app.arguments();
    const QString path = args.size() > 1 ? args[1] : QCoreApplication::applicationDirPath() + "/../data";
    const QString dataPath = QDir::cleanPath(QFileInfo(path).absoluteFilePath());
    if (path.isEmpty() || !QFileInfo(dataPath).isDir()) {
        QMessageBox::critical(nullptr, "Không thể mở dữ liệu",
                              QStringLiteral("Không tìm thấy thư mục dữ liệu: %1")
                                  .arg(QDir::toNativeSeparators(dataPath)));
        return 1;
    }
    ShopManager shop(std::filesystem::path(dataPath.toStdWString()));
    if (!shop.initialize()) {
        QMessageBox::critical(nullptr,"Không thể mở dữ liệu",QString::fromStdString(shop.lastError()));
        return 1;
    }
    while (true) {
        if (shop.needsAdminSetup() && AuthDialog(shop).exec()!=QDialog::Accepted) return 0;
        if (AuthDialog(shop).exec()!=QDialog::Accepted) return 0;
        MainWindow window(shop);
        QEventLoop session;
        QObject::connect(&app,&QGuiApplication::lastWindowClosed,&session,&QEventLoop::quit);
        window.show();
        session.exec();
        if (!window.signedOut) return 0;
    }
}
