#pragma once
#include "../bll/ShopManager.h"
#include <QMainWindow>
class QStackedWidget;
class QLabel;
class MainWindow : public QMainWindow {
public:
    explicit MainWindow(ShopManager& source);
    bool signedOut = false;
protected:
    void closeEvent(QCloseEvent* event) override;
private:
    ShopManager& shop;
    QStackedWidget* stack;
    QLabel* title;
    void openPage(int index);
};
