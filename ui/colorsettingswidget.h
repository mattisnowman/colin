// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef COLORSETTINGSWIDGET_H
#define COLORSETTINGSWIDGET_H

#include "page.h"

/* All colors of the drawing in the order of Colin::Color, a click changes one */
class colorSettingsWidget : public pageList
{
    Q_OBJECT
public:
    explicit colorSettingsWidget(QWidget *parent = 0);

private slots:
    void actualize(); // light and dark mode have their own colors
    void change(const int &i);
};

#endif // COLORSETTINGSWIDGET_H
