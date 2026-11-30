#include "Pages.h"
#include "EntryForms.h"
#include <QColor>
#include <QSignalBlocker>

namespace {
QComboBox* activeFilter(Grid* g) {
    auto box=g->filter("Mọi trạng thái");
    box->addItems({state(true),state(false)});
    return box;
}
bool matchesStatus(QComboBox* filter,bool active) {
    return !filter->currentIndex() || filter->currentText()==state(active);
}
}
Grid* categoryPage(ShopManager& shop) {
    if (!shop.hasPermission(Permission::ManageCatalog)) return nullptr;
    auto g=new Grid({"Mã danh mục","Tên danh mục","Trạng thái"});
    g->read=[=,&shop]{shop.categories().forEach([&](const Category& c){g->row({q(c.getID()),q(c.getName()),state(c.getStatus())});});};
    auto edit=[=,&shop](bool existing){
        categoryForm(g,shop,existing?g->cell():QString());
        g->reload();
    };
    g->button("Thêm danh mục",[=]{edit(false);})->setObjectName("primary");
    g->button("Sửa",[=]{edit(true);},[=]{return g->cell(2)==state(true);});
    g->button("Ngừng / khôi phục",[=,&shop]{
        if(confirmed(g,"Thay đổi trạng thái danh mục đã chọn?")){
            auto id=g->cell().toStdString();
            outcome(g,shop,g->cell(2)==state(true)?shop.deleteCategory(id):shop.restoreCategory(id));
        }
    },[=]{return !g->cell().isEmpty();});
    g->reload();return g;
}
Grid* productPage(ShopManager& shop) {
    if (!shop.hasPermission(Permission::ReadCatalog)) return nullptr;
    const bool showCost = shop.hasPermission(Permission::ViewImportPrice);
    QStringList headers{"Mã","Tên sản phẩm","Danh mục","Thương hiệu","Chất liệu"};
    if (showCost) headers << "Giá nhập";
    headers << "Giá bán" << "Trạng thái";
    auto g=new Grid(headers);
    auto cat=g->filter("Mọi danh mục"); categoryChoices(shop,cat,false);
    auto status=activeFilter(g);
    g->read=[=,&shop]{
        shop.products("",cat->currentData().toString().toStdString()).forEach([&](const Product& p){
            if (!matchesStatus(status,p.getStatus())) return;
            QStringList values{q(p.getID()),q(p.getName()),q(p.getCategoryID()),q(p.getBrand()),q(p.getMaterial())};
            if (showCost) values << money(p.getImportPrice());
            values << money(p.getSalePrice()) << state(p.getStatus());
            g->row(values);
        });
    };
    auto edit=[=,&shop](bool existing){
        productForm(g,shop,existing?g->cell():QString());
        auto selected=cat->currentData();
        { QSignalBlocker block(cat);
          cat->clear();cat->addItem("Mọi danh mục");categoryChoices(shop,cat,false);
          cat->setCurrentIndex(std::max(0,cat->findData(selected))); }
        g->reload();
    };
    if(shop.hasPermission(Permission::ManageCatalog)){
        g->button("Thêm sản phẩm",[=]{edit(false);})->setObjectName("primary");
        g->button("Sửa",[=]{edit(true);},[=]{return g->cell(7)==state(true);});
        g->button("Ngừng / khôi phục",[=,&shop]{
            if(confirmed(g,"Thay đổi trạng thái sản phẩm đã chọn?")){
                auto id=g->cell().toStdString();
                outcome(g,shop,g->cell(7)==state(true)?shop.deleteProduct(id):shop.restoreProduct(id));
            }
        },[=]{return !g->cell().isEmpty();});
    }
    g->button("Chi tiết và biến thể",[=,&shop]{showPanel(g,g->cell(1)+" · "+g->cell(),inventoryPage(shop,g->cell()));g->reload();},[=]{return !g->cell().isEmpty();});
    g->reload();return g;
}
Grid* inventoryPage(ShopManager& shop,const QString& product) {
    if (!shop.hasPermission(Permission::ReadCatalog)) return nullptr;
    auto g=new Grid({"Mã biến thể","Sản phẩm","Màu sắc","Kích thước","Giá bán","Số lượng","Tồn kho","Trạng thái"});
    auto cat=g->filter("Mọi danh mục"); categoryChoices(shop,cat,false);
    auto color=g->filter("Mọi màu"), size=g->filter("Mọi cỡ"), stock=g->filter("Mọi mức tồn");
    stock->addItems({"Còn hàng","Sắp hết","Hết hàng"});
    auto fillFilters=[=,&shop]{
        shop.variants(product.toStdString()).forEach([&](const Variant& v){
            if(color->findText(q(v.getColor()))<0)color->addItem(q(v.getColor()));
            if(size->findText(q(v.getSize()))<0)size->addItem(q(v.getSize()));
        });
    };
    fillFilters();
    g->read=[=,&shop]{
        const auto variants = shop.variants(product.toStdString(),
            color->currentIndex() ? color->currentText().toStdString() : "",
            size->currentIndex() ? size->currentText().toStdString() : "");
        shop.products("",cat->currentData().toString().toStdString()).forEach([&](const Product& p){
            if(!product.isEmpty() && product!=q(p.getID()))return;
            variants.forEach([&](const Variant& v){
                if (v.getProductID() != p.getID()) return;
                auto label=stockState(v.getStockQuantity());
                if(stock->currentIndex() && stock->currentText()!=label)return;
                g->row({q(v.getID()),q(p.getName()),q(v.getColor()),q(v.getSize()),money(p.getSalePrice()),
                        QString::number(v.getStockQuantity()),label,state(v.getStatus())});
                g->table->item(g->table->rowCount()-1,6)->setForeground(QColor(label=="Hết hàng"?"#D13438":label=="Sắp hết"?"#CA5010":"#107C10"));
            });
        });
    };
    if(shop.hasPermission(Permission::ManageCatalog)){
        auto edit=[=,&shop](bool existing){
            variantForm(g,shop,product,existing?g->cell():QString());
            fillFilters();g->reload();
        };
        g->button("Thêm biến thể",[=]{edit(false);})->setObjectName("primary");
        g->button("Sửa",[=]{edit(true);},[=]{return g->cell(7)==state(true);});
        g->button("Ngừng / khôi phục",[=,&shop]{
            if(confirmed(g,"Thay đổi trạng thái biến thể đã chọn?")){
                auto id=g->cell().toStdString();
                outcome(g,shop,g->cell(7)==state(true)?shop.deleteVariant(id):shop.restoreVariant(id));
            }
        },[=]{return !g->cell().isEmpty();});
    }
    g->reload();return g;
}
