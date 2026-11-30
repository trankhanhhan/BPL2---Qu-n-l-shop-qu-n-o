#pragma once
#include <QComboBox>

class QFrame;
class QLineEdit;
class QListWidget;

class SearchableComboBox : public QComboBox {
public:
    explicit SearchableComboBox(QWidget* parent = nullptr);
    void showPopup() override;
    void hidePopup() override;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    QFrame* popup;
    QLineEdit* search;
    QListWidget* results;

    void filterResults();
    void selectResult();
    void moveHighlight(int step);
};
