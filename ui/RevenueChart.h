#pragma once
#include <QDate>
#include <QWidget>
#include <array>

class RevenueChart : public QWidget {
public:
    RevenueChart(QDate end, const std::array<long double,7>& values);
protected:
    void paintEvent(QPaintEvent*) override;
private:
    QDate end;
    std::array<long double,7> values;
};
