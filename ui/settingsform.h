// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SETTINGSFORM_H
#define SETTINGSFORM_H

#include <functional>

#include <QFormLayout>
#include <QList>
#include <QPair>
#include <QWidget>

/* Settings below each other. The lists to choose from have their names in front */
class settingsForm : public QWidget
{
public:
    explicit settingsForm(QWidget *parent);
    void addTitle(const QString &text);
    void addText(const QString &text);
    void addWide(QWidget *w); // without a name
    // set gets the number of the chosen entry
    QWidget *addList(QWidget *name, const QList<QPair<QString, int>> &entries, const int &current, const std::function<void(int)> &set);
    QWidget *addList(const QString &name, const QList<QPair<QString, int>> &entries, const int &current, const std::function<void(int)> &set);

private:
    QFormLayout *form;
};

#endif // SETTINGSFORM_H
