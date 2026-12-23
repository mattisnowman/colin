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

#include "grid.h"

grid *grid::instance_ = 0;

void grid::loadSettings()
{
    QSettings settings("clazzes.org", "Colin", this);
    maxabs = settings.value("grid/maxabs", 200).toInt();
    minabs = maxabs / 10 - 1;
}

void grid::saveSettings()
{
    QSettings settings("clazzes.org", "Colin", this);
    settings.setValue("grid/maxabs", maxabs);
}

// The size of a cell in pixels, it is 10^exponent meters long. The zoom has to be finite and more than 0
double grid::cellSize(double zoom, int *exponent) const
{
    int e = 0;
    for(; zoom > maxabs; e--)
        zoom /= 10;
    for(; zoom < minabs; e++)
        zoom *= 10;
    if(exponent)
        *exponent = e;
    return zoom;
}

void grid::drawGrid(QPainter *p, const QTransform &t, const QRect &rect)
{
    const double z = cellSize(t.m11());

    const auto drawLines = [&](double distance)
    {
        for(double x = std::fmod(t.dx(), distance); x < rect.width(); x += distance)
            p->drawLine(QLineF(x, 0, x, rect.height()));
        for(double y = std::fmod(t.dy(), distance); y < rect.height(); y += distance)
            p->drawLine(QLineF(0, y, rect.width(), y));
    };

    p->fillRect(rect, backgroundColor());

    p->setPen(QPen(QBrush(QColor(gridColor().red() / 3 + backgroundColor().red() * 2 / 3,
                                 gridColor().green() / 3 + backgroundColor().green() * 2 / 3,
                                 gridColor().blue() / 3 + backgroundColor().blue() * 2 / 3)),
                   0.1));
    drawLines(z < (maxabs + minabs) / 2 ? z / 2 : z / 4);

    p->setPen(QPen(QBrush(gridColor()), 1));
    drawLines(z);
}

void grid::drawCordsys(QPainter *p)
{
    QPoint po[3];
    po[0] = QPoint(40, -3);
    po[1] = QPoint(40, 3);
    po[2] = QPoint(48, 0);
    p->setPen(QColor(47, 158, 91));
    p->setBrush(QColor(47, 158, 91));
    p->drawLine(-10, 0, 40, 0);
    p->drawPolygon(po, 3);

    po[0] = QPoint(-3, 40);
    po[1] = QPoint(3, 40);
    po[2] = QPoint(0, 48);
    p->setPen(QColor(224, 72, 62));
    p->setBrush(QColor(224, 72, 62));
    p->drawLine(0, -10, 0, 40);
    p->drawPolygon(po, 3);

    po[0] = QPoint(27, 0);
    po[1] = QPoint(33, 0);
    po[2] = QPoint(30, -8);

    QTransform t;
    t.rotate(-45);

    for(int i = 0; i < 3; i++)
        po[i] = t.map(po[i]);
    p->setPen(QColor(59, 130, 246));
    p->setBrush(QColor(59, 130, 246));
    p->drawArc(-30, -30, 60, 60, -45 * 16, 90 * 16);
    p->drawPolygon(po, 3);
}

// 10^exponent meters
static QString lengthText(const int &exponent)
{
    if(exponent >= 3 && exponent < 6)
        return QString("%1 km").arg(qRound(std::pow(10., exponent - 3)));
    if(exponent >= 0 && exponent < 3)
        return QString("%1 m").arg(qRound(std::pow(10., exponent)));
    if(exponent == -1 || exponent == -2)
        return QString("%1 cm").arg(qRound(std::pow(10., exponent + 2)));
    if(exponent == -3)
        return QString("1 mm");
    return QString("1e%1 m").arg(exponent);
}

void grid::drawScale(QPainter *p, double zoom)
{
    int exponent;
    // a bracket as long as one cell of the grid, its length is to the right
    const int x = 10;
    const int w = qRound(cellSize(zoom, &exponent));
    const QPoint bracket[] = {QPoint(x, 12), QPoint(x, 18), QPoint(x + w, 18), QPoint(x + w, 12)};
    p->setRenderHint(QPainter::Antialiasing, false);
    p->setPen(QPen(viewPortSettings::instance().ink(), 2, Qt::SolidLine, Qt::FlatCap, Qt::MiterJoin));
    p->setBrush(Qt::NoBrush);
    p->drawPolyline(bracket, 4);
    p->drawText(QRect(x + w + 8, 5, 100, 20), Qt::AlignLeft | Qt::AlignVCenter | Qt::TextDontClip, lengthText(exponent));
}

// moves the length in pixels to the nearest line of the grid if it is in the range
bool grid::gridCatch(double *length, double zoom, const int &range)
{
    if(!(zoom > 0) || !qIsFinite(zoom)) // there is no grid with 0, inf and nan
        return false;
    const double distance = std::remainder(*length, cellSize(zoom));
    if(fabs(distance) >= range)
        return false;
    *length -= distance;
    return true;
}

bool grid::gridCatch(QPointF *point, const QTransform &t, const int &range)
{
    const QPointF origin(t.dx(), t.dy());
    QPointF p = *point - origin;
    if(!gridCatch(&p.rx(), t.m11(), range) || !gridCatch(&p.ry(), t.m11(), range))
        return false;
    *point = p + origin;
    return true;
}
