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

#include "swidget.h"
#include "unitsettings.h"
#include "viewportsettings.h"
#include "shortcutsettings.h"

sWidget::sWidget(QWidget *parent) :
    QWidget(parent)
{
    group = new QButtonGroup(this);
    central = new QStackedWidget(this);

    colors = new colorSettingsWidget(this);
    QPushButton *colorB = new QPushButton(tr("colors"), this);
    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setWidget(colors);
    scrollArea->setWidgetResizable(true);
    group->addButton(colorB, central->addWidget(scrollArea));

    shortcuts = new shortcutSettingsWidget(this);
    QPushButton *shortcutB = new QPushButton(tr("shortcuts"), this);
    scrollArea = new QScrollArea(this);
    scrollArea->setWidget(shortcuts);
    group->addButton(shortcutB, central->addWidget(scrollArea));

    misc = new miscSettingsWidget(this);
    QPushButton *miscB = new QPushButton(tr("miscellaneous"), this);
    scrollArea = new QScrollArea(this);
    scrollArea->setWidget(misc);
    group->addButton(miscB, central->addWidget(scrollArea));

    QPushButton *restoreB = new QPushButton(tr("restore Settings"), this);

    foreach(QAbstractButton *b, group->buttons())
    {
        b->setCheckable(true);
    }
    group->setExclusive(true);
    colorB->setChecked(true);
    central->setCurrentIndex(0);

    connect(group, SIGNAL(idClicked(int)),
                          central, SLOT(setCurrentIndex(int)));

    connect(restoreB, SIGNAL(clicked()),
                             this, SLOT(restore()));

    QGridLayout *layout = new QGridLayout(this);

    layout->addWidget(colorB, 0, 0, 1, 1);
    layout->addWidget(shortcutB, 0, 1, 1, 1);
    layout->addWidget(miscB, 0, 2, 1, 1);
    layout->addWidget(restoreB, 0, 3, 1, 1);

    layout->addWidget(central, 1, 0, 1, 4);
}

void sWidget::restore()
{
    QSettings settings("clazzes.org", "Colin");
    settings.remove("appearance");
    settings.remove("colors");
    settings.remove("colorsDark");
    settings.remove("elements");
    settings.remove("modifier");
    settings.remove("drawing");
    settings.remove("EH");
    appearance::instance().loadSettings();
    unitSettings::instance().loadSettings();
    viewPortSettings::instance().loadSettings();
    shortcutSettings::instance().loadSettings();
    colors->actualize();
    emit closeMe();
}
