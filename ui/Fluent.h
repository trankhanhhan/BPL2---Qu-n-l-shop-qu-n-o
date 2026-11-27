#pragma once
#include <QIcon>
class QApplication;
class QWidget;
void applyFluentLight(QApplication& app);
QIcon fluentIcon(const QString& name);
void fadePage(QWidget* widget);
void fadeDialog(QWidget* dialog);
