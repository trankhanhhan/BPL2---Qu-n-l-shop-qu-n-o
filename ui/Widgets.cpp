#include "Widgets.h"
#include "Fluent.h"
#include <QListView>
#include <QStyledItemDelegate>
#include <QMouseEvent>
#include <QPainter>

QComboBox* choiceBox() {
    auto box=new QComboBox;
    auto list=new QListView;
    list->setObjectName("choices");
    list->setFrameShape(QFrame::NoFrame);
    list->setMouseTracking(true);
    box->setView(list);
    box->setMaxVisibleItems(10);
    auto popup=list->window();
    popup->setWindowFlag(Qt::NoDropShadowWindowHint,true);
    if(auto frame=qobject_cast<QFrame*>(popup)) frame->setFrameShape(QFrame::NoFrame);
    return box;
}

namespace {
class RowDelegate : public QStyledItemDelegate {
public:
    explicit RowDelegate(QTableWidget* view) : QStyledItemDelegate(view),table(view) {
        table->viewport()->installEventFilter(this);
    }
    bool eventFilter(QObject* source,QEvent* event) override {
        if(source==table->viewport() && (event->type()==QEvent::MouseMove || event->type()==QEvent::Leave)) {
            int next=-1;
            if(event->type()==QEvent::MouseMove)
                next=table->indexAt(static_cast<QMouseEvent*>(event)->position().toPoint()).row();
            if(next!=hovered){hovered=next;table->viewport()->update();}
        }
        return QStyledItemDelegate::eventFilter(source,event);
    }
    void paint(QPainter* painter,const QStyleOptionViewItem& option,const QModelIndex& index) const override {
        auto opt=option;
        opt.state &= ~(QStyle::State_HasFocus | QStyle::State_MouseOver);
        if(index.row()==hovered && !(opt.state & QStyle::State_Selected)){
            opt.features &= ~QStyleOptionViewItem::Alternate;
            painter->fillRect(opt.rect,QColor("#F1F6FB"));
        }
        QStyledItemDelegate::paint(painter,opt,index);
    }
private:
    QTableWidget* table;
    int hovered=-1;
};
bool numericColumn(const QString& label) {
    return label.contains("giá",Qt::CaseInsensitive) || label.contains("tiền",Qt::CaseInsensitive) ||
           label=="Số lượng" || label=="Tồn" || label=="Ngày công" || label=="Điểm hiện có";
}
}

#include <QDateTime>
#include <climits>
QString q(const std::string& value) { return QString::fromStdString(value); }
QString errorText(const ShopManager& shop) {
    QString text=q(shop.lastError());
    if(text.startsWith("addInvoiceLine") || text.startsWith("editInvoiceLine"))
        return "Kiểm tra số lượng mua, lượng tồn và trạng thái hóa đơn.";
    if(text.startsWith("addImportLine") || text.startsWith("editImportLine"))
        return "Kiểm tra số lượng, đơn giá, biến thể trùng và trạng thái phiếu nhập.";
    if(text.startsWith("updateEmployee") || text.startsWith("setEmployeeActive"))
        return "Thông tin nhân viên không hợp lệ hoặc thao tác sẽ vô hiệu hóa quản trị viên cuối cùng.";
    if(text.startsWith("Username")) return "Tên đăng nhập đã được dùng hoặc thông tin tài khoản không hợp lệ.";
    if(text.contains("mat khau",Qt::CaseInsensitive)) return "Vui lòng kiểm tra lại mật khẩu đã nhập.";
    if(text.contains("so dien thoai",Qt::CaseInsensitive)) return "Họ tên hoặc số điện thoại không hợp lệ.";
    if(text.contains("ton kho")) return "Trạng thái chứng từ hoặc số lượng tồn kho không cho phép thao tác này.";
    if(text.contains("du lieu, trang thai")) return "Kiểm tra thông tin đã nhập, dữ liệu trùng và trạng thái của bản ghi liên quan.";
    if(text.startsWith("Khach hang khong hoat dong")) return "Hãy chọn một khách hàng đang hoạt động để tạo hóa đơn.";
    return text;
}
QString money(long double amount) {
    return QLocale(QLocale::Vietnamese).toString(double(amount), 'f', 0) + " ₫";
}
QString when(const std::string& iso) {
    auto text = q(iso);
    if (text.size() == 10) text += " 00:00:00";
    if (text.size() == 16) text += ":00";
    auto date = QDateTime::fromString(text, "yyyy-MM-dd HH:mm:ss");
    return date.isValid() ? date.toString("dd/MM/yyyy HH:mm") : text;
}
QString state(bool active) { return active ? "Hoạt động" : "Ngừng hoạt động"; }
QString state(ImportStatus s) {
    switch (s) {
    case ImportStatus::Draft: return "Nháp";
    case ImportStatus::Confirmed: return "Đã nhập kho";
    case ImportStatus::Completed: return "Hoàn tất";
    default: return "Đã hủy";
    }
}
QString state(InvoiceStatus s) {
    if (s == InvoiceStatus::Draft) return "Nháp";
    return s == InvoiceStatus::Completed ? "Hoàn tất" : "Đã hủy";
}
QString actionName(TransactionAction a) {
    if (a == TransactionAction::Created) return "Tạo mới";
    return a == TransactionAction::Completed ? "Xác nhận" : "Hủy";
}
QString stockState(int n) { return n == 0 ? "Hết hàng" : n <= 5 ? "Sắp hết" : "Còn hàng"; }
bool confirmed(QWidget* parent, const QString& question) {
    QMessageBox box(QMessageBox::Question,"Xác nhận thao tác",question,
                    QMessageBox::Yes | QMessageBox::No,parent);
    box.button(QMessageBox::Yes)->setText("Đồng ý");
    box.button(QMessageBox::No)->setText("Quay lại");
    box.setDefaultButton(QMessageBox::No);
    return box.exec() == QMessageBox::Yes;
}
Form::Form(QWidget* parent, const QString& title) : QDialog(parent) {
    setWindowTitle(title);
    setMinimumWidth(400);
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins(22,20,22,20);
    layout->setSpacing(14);
    auto heading=new QLabel(title);heading->setObjectName("dialogTitle");layout->addWidget(heading);
    fields = new QFormLayout;
    fields->setVerticalSpacing(12);
    layout->addLayout(fields);
    error = new QLabel;
    error->setObjectName("error");
    error->setWordWrap(true);
    layout->addWidget(error);
    auto buttons = new QDialogButtonBox;
    save = buttons->addButton("Lưu", QDialogButtonBox::AcceptRole);
    save->setObjectName("primary");
    auto cancel = buttons->addButton("Hủy", QDialogButtonBox::RejectRole);
    connect(cancel,&QPushButton::clicked,this,&QDialog::reject);
    layout->addWidget(buttons);
}
QLineEdit* Form::text(QString label, QString value, bool password) {
    auto edit = new QLineEdit(value);
    if (password) edit->setEchoMode(QLineEdit::Password);
    fields->addRow(label, edit);
    return edit;
}
QLabel* Form::info(QString label) {
    auto value=new QLabel;
    fields->addRow(label,value);
    return value;
}
QComboBox* Form::choice(QString label, QString addLabel, std::function<void(QComboBox*)> add) {
    auto box = choiceBox();
    if(addLabel.isEmpty()) fields->addRow(label,box);
    else {
        auto line=new QHBoxLayout;
        line->addWidget(box,1);
        auto button=new QPushButton(fluentIcon("plus"),addLabel);
        button->setAutoDefault(false);
        line->addWidget(button);
        fields->addRow(label,line);
        connect(button,&QPushButton::clicked,this,[box,add]{add(box);});
    }
    return box;
}
QSpinBox* Form::integer(QString label, int value, int minimum) {
    auto spin = new QSpinBox;
    spin->setRange(minimum,INT_MAX);
    spin->setValue(value);
    fields->addRow(label,spin);
    return spin;
}
QDoubleSpinBox* Form::price(QString label, double value) {
    auto spin = new QDoubleSpinBox;
    spin->setRange(0,1e100);
    spin->setLocale(QLocale(QLocale::Vietnamese));
    spin->setGroupSeparatorShown(true);
    spin->setDecimals(2);
    spin->setValue(value);
    fields->addRow(label,spin);
    return spin;
}
bool Form::run(ShopManager& shop, std::function<bool()> submit) {
    connect(save,&QPushButton::clicked,this,[&,submit] {
        if (submit()) accept();
        else error->setText("Không thể lưu. " + errorText(shop));
    });
    fadeDialog(this);
    return exec() == Accepted;
}
Grid::Grid(QStringList columns) {
    layout = new QVBoxLayout(this);
    filters = new QHBoxLayout;
    actions = new QHBoxLayout;
    search = new QLineEdit;
    search->setPlaceholderText("Tìm kiếm…");
    search->setClearButtonEnabled(true);
    search->addAction(fluentIcon("search"),QLineEdit::LeadingPosition);
    filters->addWidget(search,1);
    layout->addLayout(filters);
    layout->addLayout(actions);
    table = new QTableWidget(0,columns.size());
    table->setHorizontalHeaderLabels(columns);
    table->verticalHeader()->hide();
    table->verticalHeader()->setDefaultSectionSize(44);
    table->setMouseTracking(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->setItemDelegate(new RowDelegate(table));
    int stretchColumn=columns.size()>1?1:0;
    for(int i=0;i<columns.size();++i){
        bool numeric=numericColumn(columns[i]);
        table->horizontalHeaderItem(i)->setTextAlignment((numeric?Qt::AlignRight:Qt::AlignLeft)|Qt::AlignVCenter);
        if(columns[i].startsWith("Tên") || columns[i]=="Sản phẩm")stretchColumn=i;
    }
    table->horizontalHeader()->setSectionResizeMode(stretchColumn,QHeaderView::Stretch);
    table->horizontalHeader()->setMinimumSectionSize(68);
    layout->addWidget(table,1);
    emptyMessage=new QLabel("Không có dữ liệu phù hợp.");
    emptyMessage->setAlignment(Qt::AlignCenter);
    emptyMessage->setObjectName("subtle");
    layout->addWidget(emptyMessage);
    emptyMessage->hide();
    connect(search,&QLineEdit::textChanged,this,[this]{reload();});
    connect(table,&QTableWidget::itemSelectionChanged,this,[this]{for(auto& f:checks) f();});
    auto refresh = new QPushButton(fluentIcon("refresh"),"Làm mới");
    filters->addWidget(refresh);
    connect(refresh,&QPushButton::clicked,this,[this]{reload();});
}
void Grid::reload() {
    table->setRowCount(0);
    if (read) read();
    bool hasRows=false;
    for(int i=0;i<table->rowCount() && !hasRows;++i) hasRows=!table->isRowHidden(i);
    emptyMessage->setVisible(!hasRows);
    for (auto& f:checks) f();
}
void Grid::row(QStringList values) {
    int r = table->rowCount();
    table->insertRow(r);
    for (int i=0;i<values.size();++i) {
        auto item=new QTableWidgetItem(values[i]);
        if(numericColumn(table->horizontalHeaderItem(i)->text()))item->setTextAlignment(Qt::AlignRight|Qt::AlignVCenter);
        if(values[i]=="Nháp")item->setForeground(QColor("#CA5010"));
        if(values[i]=="Đã hủy")item->setForeground(QColor("#D13438"));
        if(values[i]=="Hoàn tất" || values[i]=="Đã nhập kho")item->setForeground(QColor("#107C10"));
        table->setItem(r,i,item);
    }
    bool match = values.join(" ").contains(search->text().trimmed(),Qt::CaseInsensitive);
    table->setRowHidden(r,!match);
}
QString Grid::cell(int col) const {
    auto item = table->item(table->currentRow(),col);
    return item && !table->selectedItems().isEmpty() ? item->text() : QString();
}
QComboBox* Grid::filter(QString label) {
    auto combo = choiceBox();
    combo->addItem(label);
    filters->addWidget(combo);
    connect(combo,&QComboBox::currentIndexChanged,this,[this]{reload();});
    return combo;
}
QPushButton* Grid::button(QString label,std::function<void()> click,std::function<bool()> enabled) {
    auto b = new QPushButton(label);
    if(label.startsWith("Thêm")) b->setIcon(fluentIcon("plus"));
    else if(label.startsWith("Sửa")) b->setIcon(fluentIcon("edit"));
    else if(label.startsWith("Xóa") || label.startsWith("Hủy")) b->setIcon(fluentIcon("trash"));
    actions->addWidget(b);
    connect(b,&QPushButton::clicked,this,click);
    if (enabled) {
        checks.append([b,enabled]{b->setEnabled(enabled());});
        checks.last()();
    }
    return b;
}
Period::Period(Grid* grid) {
    enabled = new QCheckBox("Lọc ngày");
    from = new QDateEdit(QDate::currentDate().addMonths(-1));
    to = new QDateEdit(QDate::currentDate());
    grid->filters->addWidget(enabled);
    for (auto edit : {from,to}) {
        edit->setDisplayFormat("dd/MM/yyyy");
        edit->setCalendarPopup(true);
        grid->filters->addWidget(edit);
        QObject::connect(edit,&QDateEdit::dateChanged,grid,[grid]{grid->reload();});
    }
    QObject::connect(enabled,&QCheckBox::toggled,grid,[grid]{grid->reload();});
}
std::string Period::first() const { return enabled->isChecked()?from->date().toString(Qt::ISODate).toStdString():""; }
std::string Period::last() const { return enabled->isChecked()?to->date().toString(Qt::ISODate).toStdString():""; }
void outcome(Grid* g,ShopManager& shop,bool ok) {
    if (!ok) QMessageBox::warning(g,"Thao tác thất bại",errorText(shop));
    g->reload();
}
void categoryChoices(ShopManager& s,QComboBox* box,bool activeOnly) {
    s.categories().forEach([&](const Category& c){
        if (!activeOnly || c.getStatus()) box->addItem(q(c.getName())+" · "+q(c.getID()),q(c.getID()));
    });
}
void productChoices(ShopManager& s,QComboBox* box,bool activeOnly) {
    s.products().forEach([&](const Product& p){
        if (!activeOnly || p.getStatus()) box->addItem(q(p.getName())+" · "+q(p.getID()),q(p.getID()));
    });
}
void variantChoices(ShopManager& s,QComboBox* box,const std::string& product) {
    box->clear();
    if(product.empty())return;
    s.variants(product).forEach([&](const Variant& v){
        if (s.isVariantAvailable(v.getID())) box->addItem(q(v.getColor())+" / "+q(v.getSize())+" · "+q(v.getID()),q(v.getID()));
    });
}
