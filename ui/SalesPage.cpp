#include "Pages.h"
#include "EntryForms.h"
#include "Fluent.h"
#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QStyle>
#include <QVariantAnimation>

namespace {
QLabel* label(QString text, QString style = {}) {
    auto result = new QLabel(text);
    result->setTextFormat(Qt::PlainText);
    result->setObjectName(style);
    result->setWordWrap(true);
    return result;
}

QVBoxLayout* panel(QHBoxLayout* parent, int stretch) {
    auto frame = new QFrame;
    frame->setObjectName("card");
    parent->addWidget(frame, stretch);
    auto layout = new QVBoxLayout(frame);
    layout->setContentsMargins(14,14,14,14);
    layout->setSpacing(8);
    return layout;
}

QVBoxLayout* scrollList(QVBoxLayout* parent, QScrollArea*& scroll) {
    scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto body = new QWidget;
    body->setObjectName("posList");
    auto rows = new QVBoxLayout(body);
    rows->setContentsMargins(0,0,4,0);
    rows->setAlignment(Qt::AlignTop);
    scroll->setWidget(body);
    parent->addWidget(scroll,1);
    return rows;
}

void clearRows(QVBoxLayout* rows) {
    while (auto item = rows->takeAt(0)) {
        item->widget()->hide();
        item->widget()->deleteLater();
        delete item;
    }
}

void fly(QWidget* page, QWidget* from, QWidget* to) {
    auto icon = new QLabel(page);
    icon->setAttribute(Qt::WA_TransparentForMouseEvents);
    icon->setPixmap(fluentIcon("shirt").pixmap(24,24));
    icon->setFixedSize(24,24);
    auto motion = new QPropertyAnimation(icon,"pos",icon);
    motion->setStartValue(from->mapTo(page,from->rect().center())-QPoint(12,12));
    motion->setEndValue(to->mapTo(page,QPoint(12,to->height()/2))-QPoint(12,12));
    motion->setDuration(300);
    motion->setEasingCurve(QEasingCurve::OutCubic);
    QObject::connect(motion,&QPropertyAnimation::finished,icon,&QObject::deleteLater);
    icon->show();
    icon->raise();
    motion->start();
}

void reveal(QFrame* row, bool added) {
    if (added) {
        auto effect = new QGraphicsOpacityEffect(row);
        row->setGraphicsEffect(effect);
        auto fade = new QPropertyAnimation(effect,"opacity",effect);
        fade->setDuration(180);
        fade->setStartValue(0.25);
        fade->setEndValue(1.0);
        QObject::connect(fade,&QPropertyAnimation::finished,row,[row]{row->setGraphicsEffect(nullptr);},Qt::QueuedConnection);
        fade->start();
    } else {
        auto pulse = new QVariantAnimation(row);
        pulse->setStartValue(QColor("#D9EEFF"));
        pulse->setEndValue(QColor(Qt::white));
        pulse->setDuration(200);
        QObject::connect(pulse,&QVariantAnimation::valueChanged,row,[row](const QVariant& v){
            row->setStyleSheet("QFrame#cartItem { background: "+v.value<QColor>().name()+"; }");
        });
        pulse->start(QAbstractAnimation::DeleteWhenStopped);
    }
}

class SalesView : public QWidget {
public:
    SalesView(ShopManager& manager, QString draft) : shop(manager), invoice(draft.toStdString()) {
        auto columns = new QHBoxLayout(this);
        columns->setContentsMargins(0,0,0,0);
        columns->setSpacing(12);
        auto left = panel(columns,53);
        left->addWidget(label("Danh sách sản phẩm","section"));
        search = new QLineEdit;
        search->setPlaceholderText("Tìm sản phẩm, màu, cỡ hoặc mã biến thể…");
        search->setClearButtonEnabled(true);
        search->addAction(fluentIcon("search"),QLineEdit::LeadingPosition);
        left->addWidget(search);
        auto filters = new QHBoxLayout;
        category = choiceBox();
        fillCategories();
        filters->addWidget(category,1);
        if (shop.hasPermission(Permission::ManageCatalog)) {
            auto product = new QPushButton(fluentIcon("plus"),"Thêm sản phẩm");
            auto variant = new QPushButton(fluentIcon("plus"),"Thêm biến thể");
            filters->addWidget(product);
            filters->addWidget(variant);
            connect(product,&QPushButton::clicked,this,[this]{
                auto id = productForm(this,shop);
                if (!id.isEmpty()) selectCreated(id,{});
            });
            connect(variant,&QPushButton::clicked,this,[this]{
                auto id = variantForm(this,shop,selectedProduct);
                if (!id.isEmpty()) shop.variants("","","",id.toStdString()).forEach([&](const Variant& v){
                    selectCreated(q(v.getProductID()),id);
                });
            });
        }
        left->addLayout(filters);
        products = scrollList(left,productScroll);
        connect(search,&QLineEdit::textChanged,this,[this]{loadProducts();});
        connect(category,&QComboBox::currentIndexChanged,this,[this]{loadProducts();});

        auto right = panel(columns,47);
        title = label("Hóa đơn mới","section");
        right->addWidget(title);
        seller = label("Nhân viên bán hàng\n"+q(shop.currentEmployeeName()),"posInfo");
        right->addWidget(seller);
        right->addWidget(label("Khách hàng"));
        customer = choiceBox();
        customer->setSizeAdjustPolicy(QComboBox::AdjustToContents);
        fillCustomers({});
        right->addWidget(customer);
        auto commands = new QHBoxLayout;
        auto newCustomer = new QPushButton(fluentIcon("plus"),"Thêm khách hàng");
        commands->addWidget(newCustomer);
        create = new QPushButton("Tạo hóa đơn");
        commands->addWidget(create);
        right->addLayout(commands);
        connect(customer,&QComboBox::currentIndexChanged,this,[this]{
            create->setEnabled(!active && customer->currentData().isValid());
        });
        connect(newCustomer,&QPushButton::clicked,this,[this]{
            auto id = customerForm(this,shop);
            if (id.isEmpty()) return;
            if (active && !success(shop.setDraftCustomer(invoice,id.toStdString()))) {
                fillCustomers(customer->currentData().toString());
                return;
            }
            fillCustomers(id);
        });
        connect(create,&QPushButton::clicked,this,[this]{
            string id;
            if (customer->currentData().isValid() && success(shop.createInvoice(customer->currentData().toString().toStdString(),id))) {
                invoice=id;
                refreshCart();
            }
        });

        cartHeading = label("Giỏ hàng","section");
        right->addWidget(cartHeading);
        cart = scrollList(right,cartScroll);
        auto pay = new QWidget;
        pay->setObjectName("payBox");
        auto amounts = new QVBoxLayout(pay);
        amounts->addWidget(label("Tổng thanh toán","subtle"));
        total = label(money(0),"payment");
        amounts->addWidget(total);
        right->addWidget(pay);
        finish = new QPushButton("Xác nhận bán hàng");
        finish->setObjectName("primary");
        cancel = new QPushButton("Hủy hóa đơn");
        right->addWidget(finish);
        right->addWidget(cancel);
        connect(finish,&QPushButton::clicked,this,[this]{closeInvoice(false);});
        connect(cancel,&QPushButton::clicked,this,[this]{closeInvoice(true);});
        loadProducts();
        refreshCart();
    }

private:
    ShopManager& shop;
    string invoice;
    bool active = false;
    QString selectedProduct, selectedVariant;
    QComboBox *category, *customer;
    QLineEdit* search;
    QScrollArea *productScroll, *cartScroll;
    QVBoxLayout *products, *cart;
    QLabel *title, *seller, *cartHeading, *total;
    QPushButton *create, *finish, *cancel;
    QHash<QString,int> quantities;
    QList<QPushButton*> addButtons;

    bool success(bool ok) {
        if (!ok) QMessageBox::warning(this,"Bán hàng",errorText(shop));
        return ok;
    }

    void fillCategories() {
        category->clear();
        category->addItem("Mọi danh mục");
        categoryChoices(shop,category,true);
    }

    void fillCustomers(QString selected) {
        customer->clear();
        customer->addItem("Chọn khách hàng…");
        shop.customers().forEach([&](const Customer& c){
            if (c.getStatus()) customer->addItem(q(c.getName()+" | "+c.getID()+" | "+c.getPhone()),q(c.getID()));
        });
        if (!selected.isEmpty()) customer->setCurrentIndex(customer->findData(selected));
    }

    void selectCreated(QString product, QString variant) {
        QSignalBlocker blockCategory(category), blockSearch(search);
        fillCategories();
        search->clear();
        selectedProduct=product;
        selectedVariant=variant;
        loadProducts();
    }

    void loadProducts() {
        clearRows(products);
        addButtons.clear();
        const auto categories = shop.categories();
        const auto variants = shop.variants();
        shop.products("",category->currentData().toString().toStdString()).forEach([&](const Product& p){
            if (!p.getStatus()) return;
            bool categoryActive = categories.findIf([&](const Category& c) {
                return c.getID() == p.getCategoryID() && c.getStatus();
            });
            bool hasVariant=false;
            variants.forEach([&](const Variant& v){
                if (!categoryActive || v.getProductID() != p.getID() || !v.getStatus()) return;
                hasVariant=true;
                productCard(p,q(v.getID()),q(v.getColor()+" / "+v.getSize()),v.getStockQuantity());
            });
            if (!hasVariant && shop.hasPermission(Permission::ManageCatalog)) productCard(p,{},"Chưa có biến thể",0);
        });
        if (!products->count()) products->addWidget(label("Không tìm thấy sản phẩm.","subtle"));
        enableButtons();
    }

    void productCard(const Product& p, QString variant, QString description, int stock) {
        QString product=q(p.getID()),name=q(p.getName());
        if (!(product+" "+name+" "+variant+" "+description).contains(search->text().trimmed(),Qt::CaseInsensitive)) return;
        auto frame=new QFrame;
        frame->setObjectName("productCard");
        bool selected=product==selectedProduct && (selectedVariant.isEmpty() || variant==selectedVariant);
        frame->setProperty("selected",selected);
        auto layout=new QVBoxLayout(frame);
        auto head=new QHBoxLayout;
        auto pick=new QPushButton(fluentIcon("shirt"),name);
        pick->setObjectName("pickProduct");
        pick->setToolTip("Chọn sản phẩm "+product);
        head->addWidget(pick,0,Qt::AlignLeft);
        head->addStretch();
        layout->addLayout(head);
        layout->addWidget(label(description,"subtle"));
        auto bottom=new QHBoxLayout;
        auto prices=new QVBoxLayout;
        prices->addWidget(label(money(p.getSalePrice()),"section"));
        prices->addWidget(label(stock?QString("Tồn: %1").arg(stock):"Hết hàng","subtle"));
        bottom->addLayout(prices,1);
        auto plus=new QPushButton("+");
        plus->setObjectName("quantity");
        plus->setAccessibleName("Thêm "+name+" "+description);
        plus->setProperty("variant",variant);
        plus->setProperty("stock",stock);
        bottom->addWidget(plus);
        layout->addLayout(bottom);
        products->addWidget(frame);
        addButtons.append(plus);
        connect(pick,&QPushButton::clicked,this,[=]{
            selectedProduct=product;selectedVariant=variant;
            for (int i=0;i<products->count();++i) {
                auto card=products->itemAt(i)->widget();
                card->setProperty("selected",card==frame);
                card->style()->unpolish(card);card->style()->polish(card);
            }
        });
        connect(plus,&QPushButton::clicked,this,[=]{addOne(variant,plus);});
        if (selected) {
            products->activate();
            productScroll->ensureWidgetVisible(frame);
            pick->setFocus(Qt::OtherFocusReason);
        }
    }

    void enableButtons() {
        for (auto button:addButtons) {
            auto id=button->property("variant").toString();
            bool available=!id.isEmpty() && quantities.value(id)<button->property("stock").toInt();
            button->setEnabled(active && available);
            button->setToolTip(!active?"Chọn khách hàng và tạo hóa đơn trước.":available?"Thêm vào giỏ":"Đã hết số lượng có thể bán.");
        }
    }

    void addOne(QString variant, QWidget* source) {
        if (!active) return;
        string detail;
        int count=0;
        shop.invoices(invoice).forEach([&](const InvoiceReceipt& r){
            if (auto line=r.getDetails().findIf([&](const InvoiceDetail& d){return q(d.getVariantID())==variant;})) {
                detail=line->getInvoice_detailID();
                count=line->getQuantity();
            }
        });
        bool added=detail.empty();
        bool ok=added?shop.addInvoiceLine(invoice,variant.toStdString(),1,detail):
                      shop.editInvoiceLine(invoice,detail,count+1);
        if (!success(ok)) return;
        refreshCart(q(detail),added);
        fly(this,source,cartHeading);
    }

    void refreshCart(QString changed={}, bool added=false) {
        clearRows(cart);
        quantities.clear();
        active=false;
        qint64 count=0;
        double amount=0;
        if (!invoice.empty()) shop.invoices(invoice).forEach([&](const InvoiceReceipt& r){
            active=r.getStatus()==InvoiceStatus::Draft;
            title->setText("Hóa đơn "+q(r.getID())+" · "+state(r.getStatus()));
            if (active) customer->setCurrentIndex(customer->findData(q(r.getCustomerID())));
            QString employee=q(shop.currentEmployeeName());
            if (shop.hasPermission(Permission::ManageEmployees)) shop.employees(r.getEmployeeID()).forEach([&](const Employees& e){
                if (e.getID()==r.getEmployeeID()) employee=q(e.getName());
            });
            seller->setText("Nhân viên bán hàng\n"+employee);
            amount=r.getTotalAmount();
            r.getDetails().forEach([&](const InvoiceDetail& d){
                quantities[q(d.getVariantID())]+=d.getQuantity();
                count+=d.getQuantity();
            });
            r.getDetails().forEach([&](const InvoiceDetail& d){cartItem(d,changed,added);});
        });
        if (!count) cart->addWidget(label(active?"Nhấn + trên sản phẩm để thêm vào giỏ.":"Chọn khách hàng và tạo hóa đơn trước khi thêm sản phẩm.","subtle"));
        total->setText(money(amount));
        cartHeading->setText(QString("Giỏ hàng · %1 sản phẩm").arg(count));
        customer->setEnabled(!active);
        create->setVisible(!active);
        create->setEnabled(!active && customer->currentData().isValid());
        finish->setEnabled(active && count>0);
        cancel->setEnabled(active);
        enableButtons();
    }

    void cartItem(const InvoiceDetail& d, QString changed, bool added) {
        auto id=d.getInvoice_detailID();
        int count=d.getQuantity(),stock=0;
        QString name=q(d.getVariantID()),description;
        shop.variants("","","",d.getVariantID()).forEach([&](const Variant& v){
            stock=v.getStockQuantity();
            description=q(v.getColor()+" / "+v.getSize());
            shop.products(v.getProductID()).forEach([&](const Product& p){
                if (p.getID()==v.getProductID()) name=q(p.getName());
            });
        });
        auto frame=new QFrame;
        frame->setObjectName("cartItem");
        auto layout=new QVBoxLayout(frame);
        auto head=new QHBoxLayout;
        head->addWidget(label(name,"section"),1);
        auto remove=new QPushButton(fluentIcon("trash"),QString());
        remove->setAccessibleName("Xóa "+name);
        remove->setEnabled(active);
        head->addWidget(remove);
        layout->addLayout(head);
        layout->addWidget(label(description,"subtle"));
        auto controls=new QHBoxLayout;
        auto minus=new QPushButton("−"), plus=new QPushButton("+");
        for (auto b:{minus,plus}) b->setObjectName("quantity");
        minus->setAccessibleName("Giảm số lượng");plus->setAccessibleName("Tăng số lượng");
        minus->setEnabled(active && count>1);
        plus->setEnabled(active && quantities.value(q(d.getVariantID()))<stock);
        controls->addWidget(minus);
        controls->addWidget(label(QString::number(count)));
        controls->addWidget(plus);
        controls->addStretch();
        controls->addWidget(label(money(d.getTotalPrice()),"section"));
        layout->addLayout(controls);
        cart->addWidget(frame);
        connect(minus,&QPushButton::clicked,this,[=]{if(success(shop.editInvoiceLine(invoice,id,count-1))) refreshCart(q(id));});
        connect(plus,&QPushButton::clicked,this,[=]{if(success(shop.editInvoiceLine(invoice,id,count+1))) refreshCart(q(id));});
        connect(remove,&QPushButton::clicked,this,[=]{if(success(shop.removeInvoiceLine(invoice,id))) refreshCart();});
        if (q(id)==changed) {
            cart->activate();
            cartScroll->ensureWidgetVisible(frame);
            reveal(frame,added);
        }
    }

    void closeInvoice(bool discard) {
        if (!active || !confirmed(this,(discard?"Hủy hóa đơn ":"Xác nhận bán hàng ")+q(invoice)+"?")) return;
        if (!success(discard?shop.cancelInvoice(invoice):shop.completeInvoice(invoice))) return;
        QString result=q(invoice)+(discard?" · Đã hủy":" · Hoàn tất");
        invoice.clear();
        customer->setCurrentIndex(0);
        title->setText("Hóa đơn mới");
        seller->setText("Nhân viên bán hàng\n"+q(shop.currentEmployeeName()));
        refreshCart();
        loadProducts();
        QMessageBox::information(this,"Bán hàng",result);
    }
};
}

QWidget* salesPage(ShopManager& shop,const QString& draft) {
    if (!shop.hasPermission(Permission::ManageInvoices)) return nullptr;
    if (!draft.isEmpty() && shop.invoices(draft.toStdString()).empty()) return nullptr;
    return new SalesView(shop,draft);
}
