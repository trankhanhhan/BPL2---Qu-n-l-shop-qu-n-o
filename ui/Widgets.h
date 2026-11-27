#pragma once
#include "../bll/ShopManager.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>
#include <functional>

QComboBox* choiceBox();
QString q(const std::string& value);
QString errorText(const ShopManager& shop);
QString money(long double amount);
QString when(const std::string& iso);
QString state(bool active);
QString state(ImportStatus status);
QString state(InvoiceStatus status);
QString actionName(TransactionAction action);
QString stockState(int count);
bool confirmed(QWidget* parent, const QString& question);

class Form : public QDialog {
public:
    Form(QWidget* parent, const QString& title);
    QLineEdit* text(QString label, QString value = {}, bool password = false);
    QLabel* info(QString label);
    QComboBox* choice(QString label, QString addLabel = {}, std::function<void(QComboBox*)> add = {});
    QSpinBox* integer(QString label, int value, int minimum = 0);
    QDoubleSpinBox* price(QString label, double value);
    bool run(ShopManager& shop, std::function<bool()> submit);
private:
    QFormLayout* fields;
    QLabel* error;
    QPushButton* save;
};

// Bang dung chung: tim kiem, bo loc, chon dong va cac lenh theo trang.
class Grid : public QWidget {
public:
    explicit Grid(QStringList columns);
    QLineEdit* search;
    QHBoxLayout* filters;
    QHBoxLayout* actions;
    QVBoxLayout* layout;
    QTableWidget* table;
    QLabel* emptyMessage;
    std::function<void()> read;
    void reload();
    void row(QStringList cells);
    QString cell(int column = 0) const;
    QComboBox* filter(QString label);
    QPushButton* button(QString label, std::function<void()> click,
                        std::function<bool()> enabled = {});
    QList<std::function<void()>> checks;
};

struct Period {
    QCheckBox* enabled;
    QDateEdit* from;
    QDateEdit* to;
    explicit Period(Grid* grid);
    std::string first() const;
    std::string last() const;
};
void outcome(Grid* grid, ShopManager& shop, bool ok);
void productChoices(ShopManager& shop, QComboBox* combo, bool activeOnly);
void categoryChoices(ShopManager& shop, QComboBox* combo, bool activeOnly);
void variantChoices(ShopManager& shop, QComboBox* combo, const std::string& product);
