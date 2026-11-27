#pragma once
#include "Widgets.h"
// Tra ve ma ban ghi da luu; chuoi rong khi dong hoac huy dialog.
QString categoryForm(QWidget* parent, ShopManager& shop, QString id = {});
QString productForm(QWidget* parent, ShopManager& shop, QString id = {});
QString variantForm(QWidget* parent, ShopManager& shop, QString product = {}, QString id = {});
QString customerForm(QWidget* parent, ShopManager& shop, QString id = {});
