#include "Pages.h"
#include "EntryForms.h"
Grid* customerPage(ShopManager& shop) {
    if (!shop.hasPermission(Permission::ReadCustomers)) return nullptr;
    auto g=new Grid({"Mã","Họ và tên","Điện thoại","Địa chỉ","Điểm hiện có","Trạng thái"});
    g->read=[=,&shop]{shop.customers().forEach([&](const Customer& c){
        g->row({q(c.getID()),q(c.getName()),q(c.getPhone()),q(c.getAddress()),QString::number(c.getLoyaltyPoints()),state(c.getStatus())});
    });};
    auto edit=[=,&shop](bool existing){
        customerForm(g,shop,existing?g->cell():QString());
        g->reload();
    };
    if (shop.hasPermission(Permission::EditCustomers)) {
        g->button("Thêm khách hàng",[=]{edit(false);})->setObjectName("primary");
        g->button("Sửa",[=]{edit(true);},[=]{return g->cell(5)==state(true);});
    }
    if(shop.hasPermission(Permission::ManageCustomers))g->button("Ngừng / khôi phục",[=,&shop]{
        if(confirmed(g,"Thay đổi trạng thái khách hàng đã chọn?"))
            outcome(g,shop,shop.setCustomerActive(g->cell().toStdString(),g->cell(5)!=state(true)));
    },[=]{return !g->cell().isEmpty();});
    g->button("Lịch sử mua hàng",[=,&shop]{showPanel(g,"Hóa đơn · "+g->cell(1),documentsPage(shop,false,g->cell()));},[=]{return !g->cell().isEmpty();});
    g->reload();return g;
}
Grid* employeePage(ShopManager& shop, std::function<void()> roleChanged) {
    if (!shop.hasPermission(Permission::ManageEmployees)) return nullptr;
    auto g=new Grid({"Mã","Họ và tên","Điện thoại","Tên đăng nhập","Chức vụ","Ngày công","Trạng thái"});
    g->read=[=,&shop]{shop.employees().forEach([&](const Employees& e){
        g->row({q(e.getID()),q(e.getName()),q(e.getPhone()),q(e.getUsername()),e.getPosition()=="ADMIN"?"Quản trị viên":"Nhân viên",QString::number(e.getAttendance()),state(e.getStatus())});
    });};
    auto edit=[=,&shop](bool existing){
        Form f(g,existing?"Sửa nhân viên":"Thêm nhân viên");
        auto n=f.text("Họ và tên",existing?g->cell(1):QString());
        auto p=f.text("Điện thoại",existing?g->cell(2):QString());
        auto role=f.choice("Chức vụ");
        role->addItem("Nhân viên","EMPLOYEE");
        role->addItem("Quản trị viên","ADMIN");
        if(existing)role->setCurrentText(g->cell(4));
        auto user=existing?nullptr:f.text("Tên đăng nhập");
        auto password=existing?nullptr:f.text("Mật khẩu",{},true);
        string id=g->cell().toStdString();
        if(f.run(shop,[&]{
            auto name=n->text().toStdString(),phone=p->text().toStdString(),r=role->currentData().toString().toStdString();
            return existing?shop.updateEmployee(id,name,phone,r):
                shop.addEmployee(name,phone,r,user->text().toStdString(),password->text().toStdString(),id);
        })) {
            g->reload();
            if (!shop.hasPermission(Permission::ManageEmployees)) roleChanged();
        }
    };
    auto active=[=]{return g->cell(6)==state(true);};
    auto selected=[=]{return !g->cell().isEmpty();};
    g->button("Thêm nhân viên",[=]{edit(false);})->setObjectName("primary");
    g->button("Sửa",[=]{edit(true);},active);
    g->button("Ngày công",[=,&shop]{
        Form f(g,"Cập nhật ngày công");
        auto days=f.integer("Số ngày công",g->cell(5).toInt());
        if(f.run(shop,[&]{return shop.setAttendance(g->cell().toStdString(),days->value());}))g->reload();
    },active);
    g->button("Ngừng / khôi phục",[=,&shop]{
        if(confirmed(g,"Thay đổi trạng thái nhân viên đã chọn?")) {
            outcome(g,shop,shop.setEmployeeActive(g->cell().toStdString(),g->cell(6)!=state(true)));
            if (!shop.hasPermission(Permission::ManageEmployees)) roleChanged();
        }
    },selected);
    g->button("Đặt lại mật khẩu",[=,&shop]{
        Form f(g,"Đặt lại mật khẩu · "+g->cell(1));
        auto pw=f.text("Mật khẩu mới",{},true);
        if(f.run(shop,[&]{return shop.resetPassword(g->cell().toStdString(),pw->text().toStdString());}))
            QMessageBox::information(g,"Tài khoản","Đã đặt lại mật khẩu.");
    },selected);
    g->reload();return g;
}
