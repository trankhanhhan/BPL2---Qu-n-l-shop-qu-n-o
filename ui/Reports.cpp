#include "Pages.h"
#include "Fluent.h"
#include "RevenueChart.h"
#include <QGridLayout>
#include <QResizeEvent>
#include <QScrollArea>

namespace {
QFrame* card(QLayout* owner,QString title) {
    auto box = new QFrame;
    box->setObjectName("card");
    auto content = new QVBoxLayout(box);
    content->setContentsMargins(18,16,18,16);
    content->setSpacing(12);
    auto label = new QLabel(title);
    label->setObjectName("section");
    content->addWidget(label);
    owner->addWidget(box);
    return box;
}
class MetricCards : public QWidget {
public:
    MetricCards() {
        grid=new QGridLayout(this);
        grid->setContentsMargins(0,0,0,0);grid->setSpacing(16);
    }
    void add(QString title,QString text,QString icon) {
        auto frame=new QFrame;
        frame->setObjectName("card");
        auto box=new QVBoxLayout(frame);
        box->setContentsMargins(16,14,16,16);
        auto head=new QHBoxLayout;
        auto tile=new QLabel;
        tile->setObjectName("iconTile");tile->setFixedSize(32,32);tile->setAlignment(Qt::AlignCenter);
        tile->setPixmap(fluentIcon(icon).pixmap(18,18));
        auto caption=new QLabel(title);caption->setWordWrap(true);caption->setObjectName("subtle");
        head->addWidget(tile);head->addWidget(caption,1);box->addLayout(head);
        auto number=new QLabel(text);number->setObjectName("metric");box->addWidget(number);
        cards.append(frame);
        arrange();
    }
protected:
    void resizeEvent(QResizeEvent* event) override {QWidget::resizeEvent(event);arrange();}
private:
    QGridLayout* grid;
    QList<QFrame*> cards;
    int lastColumns=0, lastCount=0;
    void arrange() {
        int columns=qBound(1,(width()+16)/185,5);
        if(cards.size()==5 && columns==4) columns=3;
        if(columns==lastColumns && cards.size()==lastCount) return;
        lastColumns=columns;lastCount=cards.size();
        for(int i=0;i<cards.size();++i) grid->addWidget(cards[i],i/columns,i%columns);
    }
};
void note(QFrame* box,QString text) {
    auto label=new QLabel(text);
    label->setWordWrap(true);
    box->layout()->addWidget(label);
}
}
QWidget* dashboardPage(ShopManager& shop,bool report) {
    if (!shop.hasPermission(report ? Permission::ReadReports : Permission::ReadCatalog)) return nullptr;
    auto scroll=new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->viewport()->setObjectName("dashboardViewport");
    auto panel=new QWidget;
    panel->setObjectName("dashboardSurface");
    scroll->setWidget(panel);
    auto outer=new QVBoxLayout(panel);
    auto controls=new QHBoxLayout;
    outer->addLayout(controls);
    auto range=choiceBox();
    range->addItems({"Theo ngày","Theo tháng","Theo năm"});
    auto date=new QDateEdit(QDate::currentDate());
    date->setCalendarPopup(true);
    date->setDisplayFormat("dd/MM/yyyy");
    if (report) {controls->addWidget(range); controls->addWidget(date);}
    else {delete range; delete date; range=nullptr; date=nullptr;}
    if(!report) {
        auto greeting=new QLabel("Xin chào, "+q(shop.currentEmployeeName()));
        greeting->setObjectName("section");
        controls->addWidget(greeting);
        auto day=new QLabel(QLocale(QLocale::Vietnamese).toString(QDate::currentDate(),"dddd, dd/MM/yyyy"));
        day->setObjectName("subtle");
        controls->addWidget(day);
    }
    controls->addStretch();
    auto refresh=new QPushButton(fluentIcon("refresh"),"Làm mới");
    controls->addWidget(refresh);
    auto body=new QVBoxLayout;
    outer->addLayout(body);
    outer->addStretch();
    auto render=[=,&shop] {
        bool refreshed=body->count()>0;
        if (auto old=body->takeAt(0)) {delete old->widget();delete old;}
        auto inner=new QWidget;
        auto layout=new QVBoxLayout(inner);
        layout->setContentsMargins(0,0,0,0);
        layout->setSpacing(16);
        body->addWidget(inner);
        auto metrics=new MetricCards;
        layout->addWidget(metrics);
        if(refreshed) fadePage(metrics);
        if (!shop.hasPermission(Permission::ReadReports)) {
            metrics->add("Sản phẩm",QString::number(shop.products().size()),"shirt");
            metrics->add("Khách hàng",QString::number(shop.customers().size()),"people");
            metrics->add("Hóa đơn của tôi",QString::number(shop.invoices().size()),"invoice");
            auto grid=documentsPage(shop,false);
            layout->addWidget(grid);
            grid->setMinimumHeight(360);
            return;
        }
        auto today=QDate::currentDate();
        QString key=today.toString(Qt::ISODate);
        if (report) {
            const QStringList formats={"yyyy-MM-dd","yyyy-MM","yyyy"};
            key=date->date().toString(formats[range->currentIndex()]);
        }
        auto stats=shop.statistics(key.toStdString(),key.toStdString());
        metrics->add(report?"Doanh thu trong kỳ":"Doanh thu hôm nay",money(stats.revenue),"wallet");
        metrics->add(report?"Hóa đơn trong kỳ":"Hóa đơn hôm nay",QString::number(stats.invoices),"invoice");
        metrics->add("Sản phẩm",QString::number(stats.products),"shirt");
        metrics->add("Tổng tồn kho",QString::number(stats.stock),"box");
        metrics->add("Khách hàng",QString::number(stats.customers),"people");
        if (report) {
            metrics->add("Tiền nhập",money(stats.importCost),"import");
            metrics->add("Đã bán",QString::number(stats.sold),"shirt");
        }
        auto chart=card(layout,"Doanh thu 7 ngày gần nhất");
        std::array<long double,7> amounts{};
        for (int i=0;i<7;++i) {
            auto day=today.addDays(i-6).toString(Qt::ISODate).toStdString();
            amounts[i]=shop.statistics(day,day).revenue;

        }
        chart->layout()->addWidget(new RevenueChart(today,amounts));
        auto lists=new QHBoxLayout;
        layout->addLayout(lists);
        auto low=card(lists,"Biến thể sắp hết");
        stats.lowStock.forEach([&](const Variant& v){note(low,q(v.getID()+" · "+v.getColor()+" / "+v.getSize())+"  ·  "+QString::number(v.getStockQuantity()));});
        if(stats.lowStock.empty()) note(low,"Chưa có biến thể sắp hết.");
        auto best=card(lists,"Sản phẩm bán chạy trong kỳ");
        stats.bestSellers.forEach([&](const ProductSales& sale){
            auto products=shop.products(sale.productID);
            auto p=products.findIf([&](const Product& item){return item.getID()==sale.productID;});
            note(best,q(p?p->getName():sale.productID)+"  ·  "+QString::number(sale.quantity));
        });
        if(stats.bestSellers.empty()) note(best,"Chưa có sản phẩm bán trong kỳ.");
        auto recent=card(layout,"Giao dịch gần đây");
        auto logs=shop.recentTransactions(5);
        auto entries=new QGridLayout;
        entries->setHorizontalSpacing(18);entries->setVerticalSpacing(12);
        static_cast<QVBoxLayout*>(recent->layout())->addLayout(entries);
        QStringList headers={"Thời gian","Chứng từ","Nhân viên","Thao tác"};
        int row=0;
        for(int i=0;i<headers.size();++i){
            auto label=new QLabel(headers[i]);label->setObjectName("subtle");entries->addWidget(label,row,i);
        }
        logs.forEach([&](const TransactionHistory& h){
            ++row;
            QStringList values={when(h.getTimestamp()),q(h.getDocumentID()),q(h.getEmployeeID()),actionName(h.getAction())};
            for(int i=0;i<values.size();++i){
                auto label=new QLabel(values[i]);
                if(i==3) label->setStyleSheet(h.getAction()==TransactionAction::Cancelled?"color:#D13438":h.getAction()==TransactionAction::Completed?"color:#107C10":"color:#005A9E");
                entries->addWidget(label,row,i);
            }
        });
        if(logs.empty()) note(recent,"Chưa có giao dịch.");
    };
    QObject::connect(refresh,&QPushButton::clicked,panel,render);
    if (report) {
        QObject::connect(range,&QComboBox::currentIndexChanged,panel,render);
        QObject::connect(date,&QDateEdit::dateChanged,panel,render);
    }
    render();
    return scroll;
}

Grid* historyPage(ShopManager& shop) {
    if (!shop.hasPermission(Permission::ReadHistory)) return nullptr;
    auto g=new Grid({"Mã lịch sử","Loại","Chứng từ","Thao tác","Nhân viên","Thời gian"});
    Period period(g);
    auto staff=g->filter("Mọi nhân viên");
    shop.employees().forEach([&](const Employees& e){staff->addItem(q(e.getName()),q(e.getID()));});
    auto action=g->filter("Mọi thao tác");
    action->addItems({"Tạo mới","Xác nhận","Hủy"});
    g->read=[=,&shop]{
        shop.history("",staff->currentData().toString().toStdString(),period.first(),period.last()).forEach([&](const TransactionHistory& h){
            QString a=actionName(h.getAction());
            if(action->currentIndex() && action->currentText()!=a)return;
            g->row({q(h.getID()),h.getType()==TransactionType::Import?"Nhập hàng":"Bán hàng",
                 q(h.getDocumentID()),a,q(h.getEmployeeID()),when(h.getTimestamp())});
        });
    };
    g->button("Xem chứng từ",[=,&shop]{showDocument(g,shop,g->cell(1)=="Nhập hàng",g->cell(2));},[=]{return !g->cell().isEmpty();});
    g->reload();
    return g;
}
