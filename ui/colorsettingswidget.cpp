/***********************************************************
 * Colin
 *
 * Copyright (C) 2011 Matthias Rauter (matthias@rauter.it)
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 3
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, see
 *
 * http://www.gnu.org/licenses/.
 *
 * Author: Matthias Rauter
 *
 ***********************************************************/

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
