// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef COLORSETTINGSWIDGET_H
#define COLORSETTINGSWIDGET_H

#include "colorsettings.h"
#include "page.h"

/* All colors of the drawing, a click changes one */
class colorSettingsWidget : public pageList
{
    Q_OBJECT
public:
    colorSettingsWidget(colorSettings *colors, QWidget *parent);

private slots:
    void actualize(); // light and dark mode have their own colors
    void change(const int &i);

private:
    colorSettings *colors;
};

#endif // COLORSETTINGSWIDGET_H
