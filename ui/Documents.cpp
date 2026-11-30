#include "Pages.h"
#include "EntryForms.h"

namespace {
void changeDocument(Grid* g,ShopManager& shop,bool importing,const QString& id,bool cancel) {
    if(!confirmed(g,(cancel?"Hủy ":"Xác nhận ")+id+"?"))return;
    auto code=id.toStdString();
    bool ok=importing?(cancel?shop.cancelImport(code):shop.completeImport(code)):
                      (cancel?shop.cancelInvoice(code):shop.completeInvoice(code));
    outcome(g,shop,ok);
    if(ok)QMessageBox::information(g,"Chứng từ","Đã cập nhật chứng từ "+id+".");
}
Grid* linesPage(ShopManager& shop,bool importing,QString id) {
    auto g=new Grid(importing?QStringList{"Chi tiết","Biến thể","Số lượng","Đơn giá","Thành tiền"}:QStringList{"Chi tiết","Sản phẩm","Màu","Cỡ","Số lượng","Đơn giá","Thành tiền"});
    auto summary=new QLabel;
    summary->setObjectName("section");
    summary->setTextFormat(Qt::PlainText);
    summary->setWordWrap(true);
    g->layout->insertWidget(0,summary);
    auto totalLabel=new QLabel;
    totalLabel->setObjectName("payment");
    g->layout->addWidget(totalLabel);
    auto footer=new QHBoxLayout;
    g->layout->addLayout(footer);
    if(!importing)g->table->hideColumn(0);
    g->read=[=,&shop]{
        QString status;
        double total=0;
        qint64 quantity=0;
        QString metadata;
        if(importing)shop.imports(id.toStdString()).forEach([&](const ImportReceipt& r){
            status=state(r.getStatus());total=r.calculateTotal();
            r.getDetails().forEach([&](const ImportDetail& d){
                quantity+=d.getQuantity();
                g->row({q(d.getID()),q(d.getVariantID()),QString::number(d.getQuantity()),money(d.getImportPrice()),money(d.calculateTotal())});
            });
        });
        else shop.invoices(id.toStdString()).forEach([&](const InvoiceReceipt& r){
            status=state(r.getStatus()); total=r.getTotalAmount();
            QString customer=q(r.getCustomerID()),employee=q(r.getEmployeeID());
            shop.customers(r.getCustomerID()).forEach([&](const Customer& c){
                if(c.getID()==r.getCustomerID())customer=q(c.getName())+" · "+customer;
            });
            if (shop.hasPermission(Permission::ManageEmployees)) shop.employees(r.getEmployeeID()).forEach([&](const Employees& e){
                if(e.getID()==r.getEmployeeID())employee=q(e.getName())+" · "+employee;
            });
            metadata="Shop quần áo PBL2\n"+when(r.getInvoiceDate())+"\nNhân viên: "+employee+"\nKhách hàng: "+customer+"\n";
            r.getDetails().forEach([&](const InvoiceDetail& d){
                quantity+=d.getQuantity();
                QString name=q(d.getVariantID()),color,size;
                shop.variants("","","",d.getVariantID()).forEach([&](const Variant& v){
                    color=q(v.getColor());size=q(v.getSize());
                    shop.products(v.getProductID()).forEach([&](const Product& p){
                        if(p.getID()==v.getProductID())name=q(p.getName())+" · "+q(v.getID());
                    });
                });
                g->row({q(d.getInvoice_detailID()),name,color,size,QString::number(d.getQuantity()),money(d.getUnitPrice()),money(d.getTotalPrice())});
            });
        });
        summary->setText(metadata+id+"  ·  "+status);
        totalLabel->setText(QString("Tổng %1 món   ·   %2").arg(quantity).arg(money(total)));
        g->setProperty("status",status);
    };
    auto draft=[=]{return g->property("status").toString()=="Nháp";};
    auto editable=[=]{return draft() && !g->cell().isEmpty();};
    if(importing)g->button("Thêm dòng",[=,&shop]{
        Form f(g,"Thêm chi tiết nhập");
        auto p=f.choice("Sản phẩm","Thêm sản phẩm",[&](QComboBox* box){
            auto created=productForm(&f,shop);
            if(created.isEmpty())return;
            box->clear();productChoices(shop,box,true);
            box->setCurrentIndex(box->findData(created));
        });
        productChoices(shop,p,true);
        auto v=f.choice("Biến thể","Thêm biến thể",[&](QComboBox* box){
            auto id=variantForm(&f,shop,p->currentData().toString());
            if(id.isEmpty()) return;
            shop.variants("","","",id.toStdString()).forEach([&](const Variant& line){
                p->clear();productChoices(shop,p,true);
                p->setCurrentIndex(p->findData(q(line.getProductID())));
                variantChoices(shop,box,line.getProductID());
                box->setCurrentIndex(box->findData(id));
            });
        });
        auto update=[&]{variantChoices(shop,v,p->currentData().toString().toStdString());};
        update();QObject::connect(p,&QComboBox::currentIndexChanged,&f,update);
        auto count=f.integer("Số lượng",1,1);
        auto price=f.price("Đơn giá nhập (₫)",0);
        auto preview=f.info("Thành tiền dự kiến");
        auto updateTotal=[=]{preview->setText(money(count->value()*price->value()));};
        QObject::connect(count,&QSpinBox::valueChanged,&f,updateTotal);
        QObject::connect(price,&QDoubleSpinBox::valueChanged,&f,updateTotal);
        updateTotal();
        string detail;
        if(f.run(shop,[&]{return shop.addImportLine(id.toStdString(),v->currentData().toString().toStdString(),count->value(),price->value(),detail);}))g->reload();
    },draft);
    g->button("Sửa dòng",[=,&shop]{
        Form f(g,"Sửa chi tiết · "+g->cell());
        auto count=f.integer("Số lượng",g->cell(importing?2:4).toInt(),1);
        double oldPrice=0;
        if(importing)shop.imports(id.toStdString()).forEach([&](const ImportReceipt& r){
            if(auto d=r.findDetail(g->cell().toStdString()))oldPrice=d->getImportPrice();
        });
        auto price=importing?f.price("Đơn giá nhập (₫)",oldPrice):nullptr;
        if(f.run(shop,[&]{return importing?shop.editImportLine(id.toStdString(),g->cell().toStdString(),count->value(),price->value()):
            shop.editInvoiceLine(id.toStdString(),g->cell().toStdString(),count->value());}))g->reload();
    },editable);
    g->button("Xóa dòng",[=,&shop]{
        if(confirmed(g,"Xóa dòng "+g->cell()+"?"))outcome(g,shop,importing?shop.removeImportLine(id.toStdString(),g->cell().toStdString()):
            shop.removeInvoiceLine(id.toStdString(),g->cell().toStdString()));
    },editable);
    auto confirm=g->button("Xác nhận",[=,&shop]{changeDocument(g,shop,importing,id,false);},[=]{return draft() && g->table->rowCount()>0;});
    auto cancel=g->button("Hủy phiếu",[=,&shop]{changeDocument(g,shop,importing,id,true);},[=,&shop]{
        auto s=g->property("status").toString();
        return draft() || (importing?s=="Đã nhập kho":s=="Hoàn tất" && shop.hasPermission(Permission::CancelCompletedInvoice));
    });
    confirm->setObjectName("primary");
    footer->addWidget(confirm);footer->addWidget(cancel);
    if(!importing && shop.hasPermission(Permission::ReadHistory)){
        auto audit=new QLabel;
        g->layout->addWidget(audit);
        auto read=g->read;
        g->read=[=,&shop]{
            read();
            QStringList entries;
            shop.history(id.toStdString()).forEach([&](const TransactionHistory& h){
                entries<<when(h.getTimestamp())+" · "+actionName(h.getAction())+" · "+q(h.getEmployeeID());
            });
            audit->setText(entries.join("\n"));
        };
    }
    g->reload();return g;
}
}
void showDocument(QWidget* parent,ShopManager& shop,bool importing,const QString& id) {
    if (!shop.hasPermission(importing ? Permission::ManageImports : Permission::ReadInvoices)) return;
    const auto code = id.toStdString();
    if (importing ? shop.imports(code).empty() : shop.invoices(code).empty()) return;
    showPanel(parent,(importing?"Phiếu nhập ":"Hóa đơn ")+id,linesPage(shop,importing,id));
}
Grid* documentsPage(ShopManager& shop,bool importing,const QString& customer) {
    if (!shop.hasPermission(importing ? Permission::ManageImports : Permission::ReadInvoices)) return nullptr;
    QStringList headers={"Mã chứng từ","Thời gian","Nhân viên"};
    if(!importing)headers<<"Khách hàng";
    headers<<"Tổng tiền"<<"Trạng thái";
    auto g=new Grid(headers);
    int statusColumn=headers.size()-1;
    Period period(g);
    auto filter=g->filter("Mọi trạng thái");
    filter->addItem("Nháp");
    if(importing)filter->addItem("Đã nhập kho");
    filter->addItems({"Hoàn tất","Đã hủy"});
    QComboBox* staff=nullptr;
    if(!importing && shop.hasPermission(Permission::ViewAllInvoices)){
        staff=g->filter("Mọi nhân viên");
        shop.employees().forEach([&](const Employees& e){staff->addItem(q(e.getName()),q(e.getID()));});
    }
    g->read=[=,&shop]{
        auto matches=[&](QString s){return !filter->currentIndex() || filter->currentText()==s;};
        if(importing) {
            const auto log = shop.history("", "", "", "", TransactionAction::Created, TransactionType::Import);
            shop.imports("","",period.first(),period.last()).forEach([&](const ImportReceipt& r){
                if(!matches(state(r.getStatus())))return;
                auto entry = log.findIf([&](const TransactionHistory& h) { return h.getDocumentID() == r.getId(); });
                QString actor = entry ? q(entry->getEmployeeID()) : QString("—");
                g->row({q(r.getId()),when(r.getDate()),actor,money(r.calculateTotal()),state(r.getStatus())});
            });
        } else shop.invoices("",customer.toStdString(),staff?staff->currentData().toString().toStdString():"",period.first(),period.last()).forEach([&](const InvoiceReceipt& r){
            if(matches(state(r.getStatus())))g->row({q(r.getID()),when(r.getInvoiceDate()),q(r.getEmployeeID()),q(r.getCustomerID()),money(r.getTotalAmount()),state(r.getStatus())});
        });
    };
    if(importing)g->button("Tạo phiếu nhập",[=,&shop]{
        string id;
        if(!shop.createImport(id)){outcome(g,shop,false);return;}
        showDocument(g,shop,true,q(id));g->reload();
    })->setObjectName("primary");
    g->button("Xem chi tiết",[=,&shop]{showDocument(g,shop,importing,g->cell());g->reload();},[=]{return !g->cell().isEmpty();});
    if(!importing)g->button("Tiếp tục bán",[=,&shop]{showPanel(g,"Bán hàng · "+g->cell(),salesPage(shop,g->cell()));g->reload();},[=]{return g->cell(statusColumn)=="Nháp";});
    g->button("Hủy chứng từ",[=,&shop]{changeDocument(g,shop,importing,g->cell(),true);},[=,&shop]{
        auto s=g->cell(statusColumn);
        return s=="Nháp" || (importing?s=="Đã nhập kho":s=="Hoàn tất" && shop.hasPermission(Permission::CancelCompletedInvoice));
    });
    g->reload();return g;
}
