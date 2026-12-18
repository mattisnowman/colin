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

#ifndef MISCSETTINGSWIDGET_H
#define MISCSETTINGSWIDGET_H

#include <functional>

#include <QGridLayout>
#include <QList>
#include <QPair>
#include <QPixmap>
#include <QWidget>

class miscSettingsWidget : public QWidget
{
    Q_OBJECT
public:
    miscSettingsWidget(QWidget *parent = 0);

private:
    void addTitle(const int &row, const QString &text);
    void addSign(const int &row, const int &column, const QString &text);
    void addPixmap(const int &row, const int &column, const std::function<QPixmap()> &pixmap);
    void addRow(const int &row, const QString &name, QWidget *field);

    QWidget *list(const QList<QPair<QString, int>> &entries, const int &current, const std::function<void(int)> &set);
    QWidget *number(const double &min, const double &max, const int &decimals, const double &current, const std::function<void(double)> &set);

    QGridLayout *layout;
};

#endif // MISCSETTINGSWIDGET_H
