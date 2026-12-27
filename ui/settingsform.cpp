// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "settingsform.h"

settingsForm::settingsForm(QWidget *parent) :
    QWidget(parent)
{
    form = new QFormLayout(this);
    form->setContentsMargins(0, 0, 0, 0);
    form->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow); // short boxes, wide tables
}

void settingsForm::addTitle(const QString &text)
{
    addWide(new pageTitle(text, this));
}

void settingsForm::addText(const QString &text)
{
    addWide(new QLabel(text, this));
}

void settingsForm::addWide(QWidget *w)
{
    form->addRow(w);
}

pageBox *settingsForm::newBox(const QList<QPair<QString, int>> &entries, const int &current)
{
    pageBox *box = new pageBox(this);
    box->setMinimumContentsLength(16); // all have the same width
    for(const QPair<QString, int> &e : entries)
        box->addItem(e.first, e.second);
    box->setCurrentIndex(box->findData(current));
    return box;
}
