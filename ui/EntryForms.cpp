#include "EntryForms.h"

QString categoryForm(QWidget* parent, ShopManager& shop, QString id) {
    if(!shop.hasPermission(Permission::ManageCatalog)) return {};
    auto rows=shop.categories(id.toStdString());
    auto c=rows.findIf([&](const Category& item){return q(item.getID())==id;});
    Form f(parent,c?"Sửa danh mục":"Thêm danh mục");
    auto name=f.text("Tên danh mục",c?q(c->getName()):QString());
    auto key=id.toStdString();
    bool ok=f.run(shop,[&]{return c?shop.updateCategory(key,name->text().toStdString())
                                    :shop.addCategory(name->text().toStdString(),key);});
    return ok?q(key):QString();
}

QString productForm(QWidget* parent, ShopManager& shop, QString id) {
    if(!shop.hasPermission(Permission::ManageCatalog)) return {};
    auto rows=shop.products(id.toStdString());
    auto p=rows.findIf([&](const Product& item){return q(item.getID())==id;});
    Form f(parent,p?"Sửa sản phẩm":"Thêm sản phẩm");
    auto name=f.text("Tên sản phẩm",p?q(p->getName()):QString());
    auto category=f.choice("Danh mục","Thêm danh mục",[&](QComboBox* box){
        auto created=categoryForm(&f,shop);
        if(created.isEmpty()) return;
        box->clear(); categoryChoices(shop,box,true);
        box->setCurrentIndex(box->findData(created));
    });
    categoryChoices(shop,category,true);
    if(p) category->setCurrentIndex(category->findData(q(p->getCategoryID())));
    auto brand=f.text("Thương hiệu",p?q(p->getBrand()):QString());
    auto material=f.text("Chất liệu",p?q(p->getMaterial()):QString());
    auto cost=f.price("Giá nhập (₫)",p?p->getImportPrice():0);
    auto price=f.price("Giá bán (₫)",p?p->getSalePrice():0);
    auto key=id.toStdString();
    bool ok=f.run(shop,[&]{
        auto n=name->text().toStdString(),c=category->currentData().toString().toStdString();
        auto b=brand->text().toStdString(),m=material->text().toStdString();
        return p?shop.updateProduct(key,n,c,b,m,cost->value(),price->value()):
                 shop.addProduct(n,c,b,m,cost->value(),price->value(),key);
    });
    return ok?q(key):QString();
}

QString variantForm(QWidget* parent, ShopManager& shop, QString product, QString id) {
    if(!shop.hasPermission(Permission::ManageCatalog)) return {};
    auto rows=shop.variants("","","",id.toStdString());
    auto v=rows.findIf([&](const Variant& item){return q(item.getID())==id;});
    Form f(parent,v?"Sửa biến thể":"Thêm biến thể");
    auto products=f.choice("Sản phẩm",v?QString():QString("Thêm sản phẩm"),[&](QComboBox* box){
        auto created=productForm(&f,shop);
        if(created.isEmpty()) return;
        box->clear(); productChoices(shop,box,true);
        box->setCurrentIndex(box->findData(created));
    });
    productChoices(shop,products,true);
    if(v || !product.isEmpty())products->setCurrentIndex(products->findData(v?q(v->getProductID()):product));
    products->setEnabled(!v);
    auto color=f.text("Màu sắc",v?q(v->getColor()):QString());
    auto size=f.text("Kích thước",v?q(v->getSize()):QString());
    auto key=id.toStdString();
    bool ok=f.run(shop,[&]{
        auto c=color->text().toStdString(),s=size->text().toStdString();
        return v?shop.updateVariant(key,c,s):shop.addVariant(products->currentData().toString().toStdString(),c,s,key);
    });
    return ok?q(key):QString();
}

QString customerForm(QWidget* parent, ShopManager& shop, QString id) {
    if (!shop.hasPermission(Permission::EditCustomers)) return {};
    auto rows=shop.customers(id.toStdString());
    auto c=rows.findIf([&](const Customer& item){return q(item.getID())==id;});
    Form f(parent,c?"Sửa khách hàng":"Thêm khách hàng");
    auto n=f.text("Họ và tên",c?q(c->getName()):QString());
    auto p=f.text("Điện thoại",c?q(c->getPhone()):QString());
    auto a=f.text("Địa chỉ",c?q(c->getAddress()):QString());
    auto key=id.toStdString();
    bool ok=f.run(shop,[&]{
        auto name=n->text().toStdString(),phone=p->text().toStdString(),address=a->text().toStdString();
        return c?shop.updateCustomer(key,name,phone,address):shop.addCustomer(name,phone,address,key);
    });
    return ok?q(key):QString();
}
