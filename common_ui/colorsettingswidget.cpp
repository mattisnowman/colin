// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "colorsettingswidget.h"

#include <QColorDialog>

colorSettingsWidget::colorSettingsWidget(colorSettings *colors, QWidget *parent) :
    pageList(parent), colors(colors)
{
    for(const colorSettings::entry &e : colors->entries())
        addRow(QIcon(), e.name);
    showAllRows();
    actualize();

    connect(this, &pageList::cellClicked, this, &colorSettingsWidget::change);
    connect(&appearance::instance(), &appearance::changed, this, &colorSettingsWidget::actualize);
}

void colorSettingsWidget::actualize()
{
    QPixmap pix(32, 32);
    for(int i = 0; i < rowCount(); i++)
    {
        pix.fill(colors->color(i));
        item(i, iconColumn)->setIcon(QIcon(pix));
    }
}

void colorSettingsWidget::change(const int &i)
{
    const QColor chosen = QColorDialog::getColor(colors->color(i), this, colors->entries().at(i).name, QColorDialog::ShowAlphaChannel);
    if(!chosen.isValid()) // canceled
        return;
    colors->setColor(i, chosen);
    actualize();
}
