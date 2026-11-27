#include "AuthDialog.h"
#include "Widgets.h"
#include "Fluent.h"
#include "../bll/ShopManager.h"
#include <QCheckBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

AuthDialog::AuthDialog(ShopManager& shop) {
    const bool setup = shop.needsAdminSetup();
    setWindowTitle("Quản lý cửa hàng quần áo");
    setMinimumWidth(450);
    auto outer = new QVBoxLayout(this);
    outer->setContentsMargins(24, 20, 24, 24);
    outer->setSpacing(16);
    auto brand = new QLabel("Quản lý cửa hàng quần áo");
    brand->setObjectName("brand");
    auto identity=new QHBoxLayout;
    auto logo=new QLabel;
    logo->setPixmap(fluentIcon("bag").pixmap(26,26));
    logo->setObjectName("iconTile");logo->setAlignment(Qt::AlignCenter);logo->setFixedSize(42,42);
    identity->addWidget(logo);identity->addWidget(brand,1);
    outer->addLayout(identity);
    fadeDialog(this);
    auto card = new QFrame;
    card->setObjectName("card");
    outer->addWidget(card);
    auto layout = new QVBoxLayout(card);
    layout->setContentsMargins(22, 20, 22, 22);
    layout->setSpacing(12);
    auto title = new QLabel(setup ? "Thiết lập quản trị viên" : "Đăng nhập");
    title->setObjectName("heading");
    layout->addWidget(title);
    auto form = new QFormLayout;
    form->setRowWrapPolicy(QFormLayout::WrapAllRows);
    layout->addLayout(form);
    auto field = [&](QString label, QString key, bool secret = false) {
        auto edit = new QLineEdit;
        edit->setObjectName(key);
        if (secret) edit->setEchoMode(QLineEdit::Password);
        form->addRow(label, edit);
        return edit;
    };
    auto name = setup ? field("Họ và tên", "name") : nullptr;
    auto phone = setup ? field("Số điện thoại", "phone") : nullptr;
    auto user = field("Tên đăng nhập", "username");
    auto password = field("Mật khẩu", "password", true);
    auto confirm = setup ? field("Xác nhận mật khẩu", "confirmation", true) : nullptr;
    auto show = new QCheckBox("Hiện mật khẩu");
    layout->addWidget(show);
    connect(show, &QCheckBox::toggled, this, [=](bool visible) {
        auto mode = visible ? QLineEdit::Normal : QLineEdit::Password;
        password->setEchoMode(mode);
        if (confirm) confirm->setEchoMode(mode);
    });
    auto error = new QLabel;
    error->setObjectName("error");
    error->setWordWrap(true);
    layout->addWidget(error);
    auto submit = new QPushButton(setup ? "Khởi tạo Admin" : "Đăng nhập");
    submit->setObjectName("primary");
    submit->setDefault(true);
    layout->addWidget(submit);
    connect(submit, &QPushButton::clicked, this, [=, &shop] {
        auto username = user->text().toStdString();
        auto secret = password->text().toStdString();
        bool ok = setup ? shop.setupAdmin(name->text().toStdString(), phone->text().toStdString(),
                                          username, secret, confirm->text().toStdString())
                        : shop.login(username, secret);
        if (ok) accept();
        else error->setText(setup ? QStringLiteral("Thiết lập thất bại. ") + errorText(shop)
                                  : QStringLiteral("Tên đăng nhập hoặc mật khẩu không đúng, hoặc tài khoản đã ngừng hoạt động."));
    });
}
