// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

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
