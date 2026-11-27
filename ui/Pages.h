#pragma once
#include "Widgets.h"
QWidget* dashboardPage(ShopManager& shop, bool report = false);
Grid* categoryPage(ShopManager& shop);
Grid* productPage(ShopManager& shop);
Grid* inventoryPage(ShopManager& shop, const QString& product = {});
Grid* customerPage(ShopManager& shop);
Grid* employeePage(ShopManager& shop, std::function<void()> roleChanged);
Grid* documentsPage(ShopManager& shop, bool importing, const QString& customer = {});
QWidget* salesPage(ShopManager& shop, const QString& draft = {});
Grid* historyPage(ShopManager& shop);
void showDocument(QWidget* parent, ShopManager& shop, bool importing, const QString& id);
void showPanel(QWidget* parent, QString title, QWidget* panel);
