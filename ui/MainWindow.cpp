#include "MainWindow.h"
#include "Pages.h"
#include "Fluent.h"
#include <QPropertyAnimation>
#include <QVariantAnimation>
#include <QTimer>
#include <QCloseEvent>
#include <QStackedWidget>
#include <QStyle>
#include <QButtonGroup>

namespace {
const Permission pagePermissions[] = {
    Permission::ReadCatalog, Permission::ManageCatalog, Permission::ReadCatalog,
    Permission::ReadCatalog, Permission::ManageImports, Permission::ManageInvoices,
    Permission::ReadInvoices, Permission::ReadCustomers, Permission::ManageEmployees,
    Permission::ReadHistory, Permission::ReadReports
};
const QStringList titles = {"Tổng quan","Danh mục","Sản phẩm","Tồn kho","Nhập hàng","Bán hàng",
                            "Hóa đơn","Khách hàng","Nhân viên","Lịch sử giao dịch","Thống kê"};
}
MainWindow::MainWindow(ShopManager& source) : shop(source) {
    setWindowTitle("Quản lý cửa hàng quần áo");
    resize(1280,800);
    auto surface = new QWidget;
    surface->setObjectName("surface");
    setCentralWidget(surface);
    auto base = new QHBoxLayout(surface);
    base->setContentsMargins(0,0,0,0);
    auto rail = new QWidget;
    rail->setObjectName("rail");
    rail->setFixedWidth(230);
    auto nav = new QVBoxLayout(rail);
    nav->setContentsMargins(12,18,12,16);
    auto brand = new QLabel("Cửa hàng quần áo");
    brand->setObjectName("brand");
    auto logo=new QLabel;
    logo->setPixmap(fluentIcon("bag").pixmap(26,26));
    auto brandRow=new QHBoxLayout;
    brandRow->addWidget(logo);brandRow->addWidget(brand,1);
    nav->addLayout(brandRow);
    auto collapse=new QPushButton(fluentIcon("menu"),"Thu gọn");
    collapse->setAccessibleName("Thu gọn hoặc mở rộng thanh điều hướng");
    nav->addWidget(collapse);
    nav->addSpacing(14);
    auto group = new QButtonGroup(this);
    const QStringList icons={"overview","folder","shirt","box","import","cart","invoice","people","staff","clock","chart"};
    auto indicator=new QFrame(rail);
    indicator->setObjectName("indicator");
    indicator->setFixedSize(3,18);
    indicator->setAttribute(Qt::WA_TransparentForMouseEvents);
    auto slide=new QPropertyAnimation(indicator,"pos",indicator);
    slide->setDuration(170);
    slide->setEasingCurve(QEasingCurve::OutCubic);
    auto positionIndicator=[=](QPushButton* b,bool animate){
        if (!b) return;
        QPoint end(b->x()+2,b->y()+(b->height()-indicator->height())/2);
        slide->stop();
        indicator->raise();
        if(!animate){indicator->move(end);return;}
        slide->setStartValue(indicator->pos());slide->setEndValue(end);slide->start();
    };
    for (int i=0;i<titles.size();++i) {
        if (!shop.hasPermission(pagePermissions[i])) continue;
        auto button = new QPushButton(fluentIcon(icons[i]),titles[i]);
        button->setObjectName("nav");
        button->setCheckable(true);
        button->setIconSize(QSize(20,20));
        button->setToolTip(titles[i]);
        button->setAccessibleName(titles[i]);
        group->addButton(button);
        nav->addWidget(button);
        connect(button,&QPushButton::clicked,this,[=]{positionIndicator(button,true);openPage(i);});
        if (!i) {button->setChecked(true);QTimer::singleShot(0,this,[=]{positionIndicator(button,false);});}
    }
    nav->addStretch();
    auto name = new QLabel(q(shop.currentEmployeeName()));
    auto avatar=new QLabel(name->text().section(' ',-1).left(1).toUpper());
    avatar->setObjectName("avatar");avatar->setFixedSize(36,36);avatar->setAlignment(Qt::AlignCenter);
    auto account=new QHBoxLayout;
    account->addWidget(avatar);account->addWidget(name,1);nav->addLayout(account);
    auto role = new QLabel(shop.isAdmin()?"Quản trị viên":"Nhân viên");
    role->setObjectName("subtle");
    nav->addWidget(role);
    auto change = new QPushButton(fluentIcon("key"),"Đổi mật khẩu");
    nav->addWidget(change);
    connect(change,&QPushButton::clicked,this,[this]{
        if (!shop.hasPermission(Permission::ChangePassword)) return;
        Form f(this,"Đổi mật khẩu");
        auto old = f.text("Mật khẩu hiện tại",{},true);
        auto next = f.text("Mật khẩu mới",{},true);
        if (f.run(shop,[&]{return shop.changePassword(old->text().toStdString(),next->text().toStdString());}))
            QMessageBox::information(this,"Tài khoản","Đã đổi mật khẩu.");
    });
    auto logout = new QPushButton(fluentIcon("logout"),"Đăng xuất");
    nav->addWidget(logout);
    connect(logout,&QPushButton::clicked,this,[this]{
        if (!confirmed(this,"Đăng xuất?")) return;
        shop.logout();
        signedOut=true;
        close();
    });
    auto width=new QVariantAnimation(rail);
    width->setDuration(220);width->setEasingCurve(QEasingCurve::OutCubic);
    connect(width,&QVariantAnimation::valueChanged,rail,[rail](QVariant v){rail->setFixedWidth(v.toInt());});
    connect(width,&QVariantAnimation::finished,rail,[=]{
        positionIndicator(static_cast<QPushButton*>(group->checkedButton()),false);
    });
    collapse->setCheckable(true);
    connect(collapse,&QPushButton::toggled,rail,[=](bool compact){
        width->stop();
        for(auto b:group->buttons()){
            b->setText(compact?QString():b->accessibleName());
            b->setProperty("compact",compact);
            b->style()->unpolish(b);b->style()->polish(b);
        }
        collapse->setText(compact?"":"Thu gọn");collapse->setToolTip(compact?"Mở rộng":"Thu gọn");
        change->setToolTip("Đổi mật khẩu");logout->setToolTip("Đăng xuất");
        change->setText(compact?"":"Đổi mật khẩu");logout->setText(compact?"":"Đăng xuất");
        name->setVisible(!compact);role->setVisible(!compact);brand->setVisible(!compact);
        width->setStartValue(rail->width());width->setEndValue(compact?70:230);width->start();
    });
    base->addWidget(rail);
    auto content = new QVBoxLayout;
    content->setContentsMargins(24,18,24,18);
    title = new QLabel;
    title->setObjectName("heading");
    content->addWidget(title);
    stack = new QStackedWidget;
    content->addWidget(stack,1);
    base->addLayout(content,1);
    openPage(0);
}
void MainWindow::openPage(int index) {
    if (index < 0 || index >= titles.size() || !shop.hasPermission(pagePermissions[index])) return;
    QWidget* page = nullptr;
    switch(index) {
    case 0: page=dashboardPage(shop); break;
    case 1: page=categoryPage(shop); break;
    case 2: page=productPage(shop); break;
    case 3: page=inventoryPage(shop); break;
    case 4: page=documentsPage(shop,true); break;
    case 5: page=salesPage(shop); break;
    case 6: page=documentsPage(shop,false); break;
    case 7: page=customerPage(shop); break;
    case 8: page=employeePage(shop,[this]{
        signedOut=true;
        shop.logout();
        close();
    }); break;
    case 9: page=historyPage(shop); break;
    case 10: page=dashboardPage(shop,true); break;
    }
    if (!page) return;
    delete stack->currentWidget();
    stack->addWidget(page);
    fadePage(page);
    title->setText(titles[index]);
}
void MainWindow::closeEvent(QCloseEvent* event) {
    if (!signedOut && !shop.shutdown()) {
        QMessageBox::warning(this,"Không thể lưu dữ liệu",q(shop.lastError()));
        event->ignore();
    } else event->accept();
}
void showPanel(QWidget* parent,QString title,QWidget* panel) {
    if (!panel) return;
    QDialog dialog(parent);
    dialog.setWindowTitle(title);
    dialog.resize(980,580);
    auto layout = new QVBoxLayout(&dialog);
    layout->addWidget(panel);
    dialog.exec();
}
