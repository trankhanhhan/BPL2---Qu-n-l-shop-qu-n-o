#pragma once
#include <QDialog>
class ShopManager;
class AuthDialog : public QDialog {
public:
    explicit AuthDialog(ShopManager& shop);
};
