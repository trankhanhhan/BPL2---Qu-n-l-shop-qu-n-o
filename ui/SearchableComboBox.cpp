#include "SearchableComboBox.h"
#include <QFrame>
#include <QKeyEvent>
#include <QLineEdit>
#include <QListWidget>
#include <QPersistentModelIndex>
#include <QPointer>
#include <QScreen>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <algorithm>

namespace {
constexpr int visibleRows = 7;

QString searchKey(const QString& text) {
    QString key;
    for (QChar ch : text.toCaseFolded().normalized(QString::NormalizationForm_D)) {
        auto category = ch.category();
        if (category == QChar::Mark_NonSpacing || category == QChar::Mark_SpacingCombining ||
            category == QChar::Mark_Enclosing) continue;
        key += (ch == QChar(u'đ') ? QChar(u'd') : ch);
    }
    return key;
}
}

SearchableComboBox::SearchableComboBox(QWidget* parent) : QComboBox(parent) {
    popup = new QFrame(this, Qt::Popup | Qt::NoDropShadowWindowHint);
    popup->setObjectName("choicePopup");
    auto layout = new QVBoxLayout(popup);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->setSpacing(4);

    search = new QLineEdit(popup);
    search->setPlaceholderText(QStringLiteral("Tìm kiếm…"));
    search->setAccessibleName(QStringLiteral("Tìm trong danh sách"));
    search->setClearButtonEnabled(true);
    layout->addWidget(search);

    results = new QListWidget(popup);
    results->setObjectName("choices");
    results->setAccessibleName(QStringLiteral("Kết quả tìm kiếm"));
    results->setUniformItemSizes(true);
    results->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    results->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    layout->addWidget(results);

    for (QObject* widget : {static_cast<QObject*>(popup), static_cast<QObject*>(search),
                            static_cast<QObject*>(results)}) widget->installEventFilter(this);
    connect(search, &QLineEdit::textChanged, this, &SearchableComboBox::filterResults);
    connect(results, &QListWidget::itemClicked, this, [this](QListWidgetItem* item) {
        if (item->flags().testFlag(Qt::ItemIsEnabled)) selectResult();
    });
}

void SearchableComboBox::showPopup() {
    if (popup->isVisible() || count() == 0) return;
    {
        const QSignalBlocker blocker(search);
        search->clear();
    }
    filterResults();

    const QRect available = screen()->availableGeometry();
    const QPoint above = mapToGlobal(QPoint(0, 0));
    const QPoint below = mapToGlobal(QPoint(0, height()));
    const int spaceBelow = available.bottom() + 1 - below.y();
    const int spaceAbove = above.y() - available.top();
    const int listHeight = visibleRows * (std::max(results->sizeHintForRow(0), fontMetrics().height()) + 1) + 12;
    const int desiredHeight = listHeight + search->sizeHint().height() + 16;
    const bool openBelow = spaceBelow >= desiredHeight || spaceBelow >= spaceAbove;
    const int popupHeight = std::min(desiredHeight, openBelow ? spaceBelow : spaceAbove);
    const int contentWidth = results->sizeHintForColumn(0) + results->verticalScrollBar()->sizeHint().width() + 24;
    const int popupWidth = std::min(available.width(), std::max(width(), contentWidth));
    const int x = std::clamp(below.x(), available.left(), available.right() - popupWidth + 1);
    popup->setGeometry(x, openBelow ? below.y() : above.y() - popupHeight, popupWidth, popupHeight);
    popup->show();
    results->scrollToItem(results->currentItem());
    search->setFocus(Qt::PopupFocusReason);
}

void SearchableComboBox::hidePopup() {
    popup->hide();
    QComboBox::hidePopup();
}

void SearchableComboBox::filterResults() {
    results->clear();
    const auto words = searchKey(search->text()).simplified().split(u' ', Qt::SkipEmptyParts);
    QListWidgetItem* highlight = nullptr;
    for (int row = 0; row < count(); ++row) {
        const auto source = model()->index(row, modelColumn(), rootModelIndex());
        const auto key = searchKey(itemText(row));
        if (!std::all_of(words.begin(), words.end(), [&](const QString& word) {
            return key.contains(word);
        })) continue;

        auto item = new QListWidgetItem(itemIcon(row), itemText(row), results);
        item->setData(Qt::UserRole, QVariant::fromValue(QPersistentModelIndex(source)));
        item->setFlags(source.flags() & (Qt::ItemIsEnabled | Qt::ItemIsSelectable));
        if (!item->flags().testFlag(Qt::ItemIsEnabled) || !item->flags().testFlag(Qt::ItemIsSelectable)) continue;
        if (!highlight || row == currentIndex()) highlight = item;
    }
    results->setCurrentItem(highlight);
    if (highlight) results->scrollToItem(highlight);
}

void SearchableComboBox::selectResult() {
    auto item = results->currentItem();
    if (!item || !item->flags().testFlag(Qt::ItemIsEnabled) ||
        !item->flags().testFlag(Qt::ItemIsSelectable)) return;
    const auto source = item->data(Qt::UserRole).value<QPersistentModelIndex>();
    if (!source.isValid() || source.model() != model() || source.parent() != rootModelIndex()) {
        hidePopup();
        return;
    }

    const int row = source.row();
    const QString label = itemText(row);
    const QPointer<SearchableComboBox> guard(this);
    hidePopup();
    setFocus(Qt::PopupFocusReason);
    setCurrentIndex(row);
    if (guard) emit activated(row);
    if (guard) emit textActivated(label);
}

void SearchableComboBox::moveHighlight(int step) {
    const int first = results->currentRow() < 0 && step < 0 ? results->count() : results->currentRow();
    for (int row = first + step; row >= 0 && row < results->count(); row += step) {
        auto item = results->item(row);
        if (item->flags().testFlag(Qt::ItemIsEnabled) && item->flags().testFlag(Qt::ItemIsSelectable)) {
            results->setCurrentItem(item);
            return;
        }
    }
}

bool SearchableComboBox::eventFilter(QObject* watched, QEvent* event) {
    if (watched == popup && event->type() == QEvent::Hide) QComboBox::hidePopup();
    if (event->type() == QEvent::KeyPress) {
        auto key = static_cast<QKeyEvent*>(event);
        switch (key->key()) {
        case Qt::Key_Escape:
            hidePopup();
            setFocus(Qt::PopupFocusReason);
            return true;
        case Qt::Key_Return:
        case Qt::Key_Enter:
            selectResult();
            return true;
        case Qt::Key_Up:
        case Qt::Key_Down:
            moveHighlight(key->key() == Qt::Key_Up ? -1 : 1);
            return true;
        case Qt::Key_PageUp:
        case Qt::Key_PageDown:
            for (int i = 0; i < visibleRows; ++i) moveHighlight(key->key() == Qt::Key_PageUp ? -1 : 1);
            return true;
        default:
            break;
        }
    }
    return QComboBox::eventFilter(watched, event);
}
