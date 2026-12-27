// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "colorsettingswidget.h"

#include <QColorDialog>

#include "colinicons.h"

colorSettingsWidget::colorSettingsWidget(QWidget *parent) :
    pageList(parent)
{
    for(int i = 0; i <= int(Colin::C_Mm); i++)
        addRow(QIcon(), Colin::colorToString(Colin::Color(i)));
    showAllRows();
    actualize();

    connect(this, &pageList::cellClicked, this, &colorSettingsWidget::change);
    connect(&appearance::instance(), &appearance::changed, this, &colorSettingsWidget::actualize);
}

void colorSettingsWidget::actualize()
{
    for(int i = 0; i < rowCount(); i++)
        item(i, iconColumn)->setIcon(colinIcons::instance().icon(Colin::Color(i)));
}

void colorSettingsWidget::change(const int &i)
{
    viewPortSettings &vS = viewPortSettings::instance();
    const Colin::Color color = Colin::Color(i);
    const QColor chosen = QColorDialog::getColor(vS.color(color), this, Colin::colorToString(color), QColorDialog::ShowAlphaChannel);
    if(!chosen.isValid()) // canceled
        return;
    vS.setColor(color, chosen);
    actualize();
}
