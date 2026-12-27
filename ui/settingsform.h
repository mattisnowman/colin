// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SETTINGSFORM_H
#define SETTINGSFORM_H

#include <QFormLayout>
#include <QList>
#include <QPair>
#include <QWidget>

#include "page.h"

/* Settings below each other. The lists to choose from have their names in front */
class settingsForm : public QWidget
{
public:
    explicit settingsForm(QWidget *parent);
    void addTitle(const QString &text);
    void addText(const QString &text);
    void addWide(QWidget *w); // without a name
    // set gets the number of the chosen entry
    template <typename Slot>
    QWidget *addList(const QString &name, const QList<QPair<QString, int>> &entries, const int &current, Slot set)
    {
        return addList(new QLabel(name, this), entries, current, set);
    }
    template <typename Slot>
    QWidget *addList(QWidget *name, const QList<QPair<QString, int>> &entries, const int &current, Slot set)
    {
        pageBox *box = newBox(entries, current);
        connect(box, &QComboBox::currentIndexChanged, this, [=](int i)
                { set(box->itemData(i).toInt()); });
        form->addRow(name, box);
        return box;
    }

private:
    pageBox *newBox(const QList<QPair<QString, int>> &entries, const int &current);

    QFormLayout *form;
};

#endif // SETTINGSFORM_H
