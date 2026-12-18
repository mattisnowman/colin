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

#ifndef COLORSETTINGSWIDGET_H
#define COLORSETTINGSWIDGET_H

#include <QWidget>
#include <QGridLayout>
#include <QColorDialog>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QButtonGroup>
#include <QKeyEvent>

#include "viewportsettings.h"
#include "colinicons.h"
#include "grid.h"

class colorSettingsWidget : public QWidget
{
    Q_OBJECT
public:
    explicit colorSettingsWidget(QWidget *parent = 0);
    void keyPressEvent(QKeyEvent *e);

signals:

public slots:
    void actualize(); // light and dark mode have their own colors

private slots:
    void setColor(const int &i);
    void changeCurrentColor(const QColor &c);
    void setScheme(const int &i);

private:
    QColorDialog *dialog;
    QButtonGroup *group;
    QComboBox *scheme;
    QLabel *colorsOf;
};

#endif // COLORSETTINGSWIDGET_H
