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
    pFac = settings.value("grid/loadFactor", 4).toDouble();
    minabs = maxabs / 10 - 1;
}

void grid::saveSettings()
{
    QSettings settings("clazzes.org", "Colin", this);
    settings.setValue("grid/maxabs", maxabs);
    settings.setValue("grid/loadFactor", pFac);
}

QPixmap grid::gridmap(double *zoomf)
{
    double z = *zoomf;
    if(!(z > 0) || !qIsFinite(z)) // 0, inf and nan never reach [minabs, maxabs] below
        z = maxabs;
    forever
    {
        if(z > maxabs)
            z /= 10;
        else if(z < minabs)
            z *= 10;
        else
            break;
    }
    QPixmap pic(z, z);
    QPainter p(&pic);

    p.fillRect(pic.rect(), backgroundColor());

    p.setPen(QPen(QBrush(QColor(gridColor().red() / 3 + backgroundColor().red() * 2 / 3,
                                gridColor().green() / 3 + backgroundColor().green() * 2 / 3,
                                gridColor().blue() / 3 + backgroundColor().blue() * 2 / 3)),
                  0.1));

    if(pic.size().width() < (maxabs + minabs) / 2)
    {
        p.drawLine(pic.width() / 2.0, 0, pic.width() / 2.0, pic.height());
        p.drawLine(0, pic.height() / 2.0, pic.width(), pic.height() / 2.0);
    }
    else
    {
        for(int i = 1; i < 5; i++)
        {
            p.drawLine(i * pic.width() / 4.0, 0, i * pic.width() / 4.0, pic.width());
            p.drawLine(0, i * pic.width() / 4.0, pic.width(), i * pic.width() / 4.0);
        }
    }
    p.setPen(QPen(QBrush(gridColor()), 1));
    p.drawLine(0, 0, 0, pic.width());
    p.drawLine(0, 0, pic.width(), 0);

    *zoomf = (static_cast<double>(pic.width())) / z;

    return pic;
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

void grid::drawScale(QPainter *p, double scale)
{
    if(!(scale > 0) || !qIsFinite(scale)) // 0, inf and nan never reach [minabs, maxabs] below
        return;
    int unitPrefix = 0;
    forever
    {
        if(scale > maxabs)
        {
            scale /= 10;
            unitPrefix--;
        }
        else if(scale < minabs)
        {
            scale *= 10;
            unitPrefix++;
        }
        else
            break;
    }
    // a bracket as long as one cell of the grid, its length is to the right
    const int x = 10;
    const int w = qRound(scale);
    const QPoint bracket[] = {QPoint(x, 12), QPoint(x, 18), QPoint(x + w, 18), QPoint(x + w, 12)};
    p->setRenderHint(QPainter::Antialiasing, false);
    p->setPen(QPen(viewPortSettings::instance().ink(), 2, Qt::SolidLine, Qt::FlatCap, Qt::MiterJoin));
    p->setBrush(Qt::NoBrush);
    p->drawPolyline(bracket, 4);
    p->drawText(QRect(x + w + 8, 5, 100, 20), Qt::AlignLeft | Qt::AlignVCenter | Qt::TextDontClip, lengthText(unitPrefix));
}

bool grid::gridCatch(double *length, double z, const int &catchRange_)
{
    if(!(z > 0) || !qIsFinite(z)) // 0, inf and nan never reach [minabs, maxabs] below
        return false;

    int maxabs_ = maxabs;
    int minabs_ = maxabs_ / 10 - 1;
    forever
    {
        if(z > maxabs_)
            z /= 10;
        else if(z < minabs_)
            z *= 10;
        else
            break;
    }
    double dl = mod(*length, z);
    if(abs(dl) < (catchRange_))
    {
        *length -= dl;
        return true;
    }
    else if(abs(dl + z) < (catchRange_))
    {
        *length -= (dl + z);
        return true;
    }
    return false;
}

bool grid::gridCatch(QPointF *point, const QTransform &t, const int &catchRange_)
{
    double z = t.m11();
    if(!(z > 0) || !qIsFinite(z)) // 0, inf and nan never reach [minabs, maxabs] below
        return false;
    forever
    {
        if(z > maxabs)
            z /= 10;
        else if(z < minabs)
            z *= 10;
        else
            break;
    }

    double dx = mod(point->x() - t.dx(), z);
    double dy = mod(point->y() - t.dy(), z);

    // distance in pixels between the input point and a main line of the grid

    // is it within the range in which we catch?

    if(abs(dx) < (catchRange_))
    {
        if(abs(dy) < (catchRange_))
        {
            // move the input point to the grid
            point->rx() -= dx;
            point->ry() -= dy;
            return true;
        }
        else if(abs(dy + z) < (catchRange_))
        {
            point->rx() -= dx;
            point->ry() -= (dy + z);
            return true;
        }
        else if(abs(dy - z) < (catchRange_))
        {
            point->rx() -= dx;
            point->ry() -= (dy - z);
            return true;
        }
    }
    else if(abs(dx - z) < (catchRange_))
    {
        if(abs(dy) < (catchRange_))
        {
            point->rx() -= (dx - z);
            point->ry() -= dy;
            return true;
        }
        else if(abs(dy + z) < (catchRange_))
        {
            point->rx() -= (dx - z);
            point->ry() -= (dy + z);
            return true;
        }
        else if(abs(dy - z) < (catchRange_))
        {
            point->rx() -= (dx - z);
            point->ry() -= (dy - z);
            return true;
        }
    }
    else if(abs(dx + z) < (catchRange_))
    {
        if(abs(dy) < (catchRange_))
        {
            point->rx() -= (dx + z);
            point->ry() -= dy;
            return true;
        }
        else if(abs(dy + z) < (catchRange_))
        {
            point->rx() -= (dx + z);
            point->ry() -= (dy + z);
            return true;
        }
        else if(abs(dy - z) < (catchRange_))
        {
            point->rx() -= (dx + z);
            point->ry() -= (dy - z);
            return true;
        }
    }
    return false;
}

double grid::mod(double dend, double visor)
{
    int result = dend / visor;

    return (dend - result * visor);
}

void grid::setAbs(const int &i)
{
    maxabs = i;
}

const int &grid::mAbs() const
{
    return maxabs;
}
