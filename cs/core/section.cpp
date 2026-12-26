/***********************************************************
 * Colin
 *
 * Copyright (C) 2026 Matthias Rauter (matthias@rauter.it)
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

#include "section.h"

#include <QtMath>
#include <cmath>

QList<image> section::images() const
{
    QList<image> all;
    for(int i = 0; i < parts.size(); i++)
        all.append({parts[i], i, 0});
    for(int i = 0; i < parts.size(); i++)
    {
        QList<part> shapes = {parts[i]};
        const auto add = [&](bool aboutX, bool aboutY)
        {
            const part m = parts[i].mirrored(aboutX, aboutY);
            for(const part &p : shapes)
                if(p.hasSameShape(m))
                    return;
            all.append({m, i, int(shapes.size())});
            shapes.append(m);
        };
        if(symmetricX)
            add(true, false);
        if(symmetricY)
            add(false, true);
        if(symmetricX && symmetricY)
            add(true, true);
    }
    return all;
}

section section::whole() const
{
    section s;
    for(const image &m : images())
        s.parts.append(m.shape);
    return s;
}

areaValues section::values() const
{
    const QList<part> all = whole().parts;
    areaValues sum;
    QPointF S;
    for(const part &p : all)
        for(const piece &q : p.pieces())
        {
            sum.A += p.sign() * q.values.A;
            S += p.sign() * q.values.A * q.values.c;
        }
    if(!(sum.A > 0))
        return sum;
    sum.c = S / sum.A;

    // parallel axis theorem
    for(const part &p : all)
        for(const piece &q : p.pieces())
        {
            const areaValues &v = q.values;
            const QPointF d = v.c - sum.c;
            sum.Ix += p.sign() * (v.Ix + v.A * d.y() * d.y());
            sum.Iy += p.sign() * (v.Iy + v.A * d.x() * d.x());
            sum.Ixy += p.sign() * (v.Ixy + v.A * d.x() * d.y());
        }
    return sum;
}

QRectF section::bounds() const
{
    QRectF r;
    for(const part &p : whole().parts)
        if(!p.isHole())
            r |= p.bounds();
    return r;
}

QRectF section::extent() const
{
    QRectF r;
    for(const part &p : whole().parts)
        r |= p.bounds();
    return r;
}

double section::tolerance() const
{
    const QRectF r = extent();
    return 1e-4 * qMax(r.width(), r.height());
}

principalValues principal(const areaValues &v)
{
    const double middle = (v.Ix + v.Iy) / 2;
    const double r = std::hypot((v.Ix - v.Iy) / 2, v.Ixy);
    return {middle + r, middle - r, qRadiansToDegrees(std::atan2(-v.Ixy, (v.Ix - v.Iy) / 2)) / 2};
}

bool isPossible(const areaValues &v)
{
    return v.A > 0 && principal(v).I2 > 0;
}

bool isRotated(const areaValues &v)
{
    return std::abs(v.Ixy) > 1e-9 * (std::abs(v.Ix) + std::abs(v.Iy));
}
