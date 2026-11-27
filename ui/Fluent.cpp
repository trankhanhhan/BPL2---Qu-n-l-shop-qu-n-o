#include "Fluent.h"
#include <QApplication>
#include <QFile>
#include <QFontDatabase>
#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QStyleHints>
#include <QWidget>

void applyFluentLight(QApplication& app) {
    app.setStyle("Fusion");
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    app.styleHints()->setColorScheme(Qt::ColorScheme::Light);
#endif
    QString family="Segoe UI";
    for(const QString& candidate : {"Segoe UI Variable Text","Segoe UI Variable","Segoe UI"}) {
        if(QFontDatabase::families().contains(candidate)) { family=candidate;break; }
    }
    QFont font(family);font.setPixelSize(14);app.setFont(font);
    QPalette p;
    p.setColor(QPalette::Window, QColor("#F3F5F9"));
    p.setColor(QPalette::Base, Qt::white);
    p.setColor(QPalette::AlternateBase, QColor("#FAFBFC"));
    p.setColor(QPalette::Button, Qt::white);
    p.setColor(QPalette::ToolTipBase, Qt::white);
    p.setColor(QPalette::ToolTipText, QColor("#172033"));
    for (auto role : {QPalette::WindowText,QPalette::Text,QPalette::ButtonText})
        p.setColor(role,QColor("#172033"));
    p.setColor(QPalette::Highlight,QColor("#E5F1FB"));
    p.setColor(QPalette::HighlightedText,QColor("#172033"));
    p.setColor(QPalette::PlaceholderText,QColor("#64748B"));
    app.setPalette(p);
    QFile sheet(":/fluent.qss");
    if(sheet.open(QIODevice::ReadOnly)) app.setStyleSheet(QString::fromUtf8(sheet.readAll()));
}
QIcon fluentIcon(const QString& name) { return QIcon(":/icons/"+name+".png"); }
void fadePage(QWidget* widget) {
    auto effect=new QGraphicsOpacityEffect(widget);
    widget->setGraphicsEffect(effect);
    auto fade=new QPropertyAnimation(effect,"opacity",effect);
    fade->setDuration(200);
    fade->setStartValue(0.35);
    fade->setEndValue(1.0);
    fade->setEasingCurve(QEasingCurve::OutCubic);
    QObject::connect(fade,&QPropertyAnimation::finished,widget,[widget,effect]{
        if(widget->graphicsEffect()==effect) widget->setGraphicsEffect(nullptr);
    }, Qt::QueuedConnection);
    fade->start();
}
void fadeDialog(QWidget* dialog) {
    auto fade=new QPropertyAnimation(dialog,"windowOpacity",dialog);
    fade->setDuration(180);
    fade->setEasingCurve(QEasingCurve::OutCubic);
    fade->setStartValue(0.65);
    fade->setEndValue(1.0);
    fade->start(QAbstractAnimation::DeleteWhenStopped);
}
