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

#ifndef NOTEBOOK_H
#define NOTEBOOK_H

#include <QPainter>

/* The look of a calculation written by hand. The texts are HTML */
namespace notebook
{
    QFont font(); // of the calculation page
    QString number(const double &value);
    QString text(const double &value, const char &format = 'f'); // rounded as in the settings
    QString power(const int &exponent);                          // of 10
    QString symbol(const QString &name, const QString &index = QString());
    QSize size(const QString &html, const QFont &font);
    void draw(QPainter *p, const QRectF &rect, const QString &html); // in the middle, in the color of the pen
} // namespace notebook

#endif // NOTEBOOK_H
