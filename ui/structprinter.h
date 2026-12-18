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

#ifndef STRUCTPRINTER_H
#define STRUCTPRINTER_H

#include <QPrinter>
#include <functional>
#include "structpainter.h"
#include "viewportsettings.h"
#include "polynom.h"

class structPrinter : public QPrinter
{
    Q_DECLARE_TR_FUNCTIONS(structPrinter)
public:
    structPrinter(wgv_tw *t);
    void print();

private:
    wgv_tw *tw;
    int pageCount;
    int dx;

    // the current table
    QList<int> columns; // their widths
    int row;

    void startChapter(QPainter *p, const QString &title);
    void startTable(QPainter *p, const QString &caption, const QStringList &header, const QList<int> &widths);
    void writeRow(QPainter *p, const QStringList &cells, const Qt::Alignment &last = Qt::AlignRight);
    QString springText(const bool &locked, const double &c, const int &direction) const;

    void addHeader(QPainter *p);
    void addPage(QPainter *p);

    void drawScale(QPainter *p, const int &y, const QColor &color, const double &length, const QString &text);
    void drawElementInfo(QPainter *p, const Colin::Elements &e, const QPointF &dp_);
    void writeMats(QPainter *p);
    void writeNodes(QPainter *p);
    void writeBeams(QPainter *p);
    void writeLoads(QPainter *p);
    void writeLoadTable(QPainter *p, const QString &caption, const std::function<bool(const wgv_load &)> &ofKind);
    QString activeCombination() const;
    void writeResultsNodes(QPainter *p);
    void writeResultsBeams(QPainter *p);
    void usedSpace(int h, QPainter *p);
};

#endif // STRUCTPRINTER_H
