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

#include "corners.h"

#include <QtMath>
#include <algorithm>
#include <cmath>

namespace
{
    // from a point along an edge
    struct ray
    {
        double angle;
        bool curved;
        bool material = false; // between it and the next one
    };
} // namespace

static bool isSameAngle(double a, double b)
{
    const double tolerance = 0.01;
    return angleBetween(a, b + tolerance) < 2 * tolerance;
}

static bool hasArc(const part &p)
{
    return p.type() == part::Circle || p.type() == part::Sector;
}

// the ends of all lines, and where they cross each other or an arc
static QList<QPointF> candidates(const section &s, const QList<QLineF> &lines, double tolerance)
{
    QList<QPointF> points;
    const auto add = [&](const QPointF &p)
    {
        for(const QPointF &q : points)
            if(length(q - p) < tolerance)
                return;
        points.append(p);
    };
    for(int i = 0; i < lines.size(); i++)
    {
        add(lines[i].p1());
        add(lines[i].p2());
        for(int j = 0; j < i; j++)
        {
            QPointF p;
            if(lines[i].intersects(lines[j], &p) == QLineF::BoundedIntersection)
                add(p);
        }
        for(const part &a : s.parts)
            if(hasArc(a))
            {
                const QPointF centre = a.points()[0], start = lines[i].p1(), u = (lines[i].p2() - start) / lines[i].length();
                const QPointF middle = start + QPointF::dotProduct(centre - start, u) * u;
                const double r = length(a.points()[1] - centre), d = length(middle - centre);
                if(d < r)
                {
                    add(middle + std::sqrt(r * r - d * d) * u);
                    add(middle - std::sqrt(r * r - d * d) * u);
                }
            }
    }
    return points;
}

// how far p is along the line from a to b and how far beside it
static QPointF positionOn(const QPointF &p, const QPointF &a, const QPointF &b)
{
    const QPointF u = (b - a) / length(b - a);
    return QPointF(QPointF::dotProduct(p - a, u), QPointF::dotProduct(p - a, QPointF(-u.y(), u.x())));
}

// sorted, edges on top of each other are only one ray
static QList<ray> raysFrom(const QPointF &p, const section &s, const QList<QLineF> &lines, double tolerance)
{
    QList<ray> rays;
    const auto add = [&](double direction, bool curved)
    {
        for(ray &r : rays)
            if(isSameAngle(r.angle, direction))
            {
                r.curved = r.curved || curved;
                return;
            }
        rays.append({angleBetween(0, direction), curved});
    };
    for(const QLineF &l : lines)
    {
        const QPointF a = l.p1(), b = l.p2(), q = positionOn(p, a, b);
        const double end = length(b - a);
        if(std::abs(q.y()) > tolerance || q.x() < -tolerance || q.x() > end + tolerance)
            continue;
        if(q.x() < end - tolerance)
            add(angle(b - a), false);
        if(q.x() > tolerance)
            add(angle(a - b), false);
    }
    for(const part &c : s.parts)
    {
        if(!hasArc(c))
            continue;
        const QPointF centre = c.points()[0], start = c.points()[1] - centre;
        if(std::abs(length(p - centre) - length(start)) > tolerance)
            continue;
        const double direction = angle(p - centre);
        const bool isCircle = c.type() == part::Circle, isStart = isSameAngle(angle(start), direction);
        const double before = isStart ? 0 : angleBetween(angle(start), direction), span = isCircle ? 360 : sectorSpan(c.points());
        if(isCircle || (before < span && !isSameAngle(before, span)))
            add(direction + 90, true);
        if(isCircle || (!isStart && (before < span || isSameAngle(before, span))))
            add(direction - 90, true);
    }
    std::sort(rays.begin(), rays.end(), [](const ray &a, const ray &b)
              { return a.angle < b.angle; });
    return rays;
}

// only the rays between material and nothing
static QList<ray> bordersFrom(const QPointF &p, const section &s, const QList<QLineF> &lines, double tolerance)
{
    QList<ray> rays = raysFrom(p, s, lines, tolerance);
    for(int i = 0; i < rays.size(); i++)
    {
        const double span = angleBetween(rays[i].angle, rays[(i + 1) % rays.size()].angle);
        const QPointF q = p + polar(2 * tolerance, rays[i].angle + span / 2);
        int count = 0;
        for(const part &a : s.parts)
            count += a.contains(q) ? a.sign() : 0;
        rays[i].material = count > 0;
    }
    QList<ray> borders;
    for(int i = 0; i < rays.size(); i++)
        if(rays[i].material != rays[(i + rays.size() - 1) % rays.size()].material)
            borders.append(rays[i]);
    return borders;
}

// The arc of the rounding would go through the nearest obstacle
static double maxRadiusBetween(const QPointF &p, double from, double span, const QList<QPointF> &obstacles)
{
    const double c = std::cos(qDegreesToRadians(span / 2)), s = std::sin(qDegreesToRadians(span / 2));
    double most = INFINITY;
    for(const QPointF &q : obstacles)
    {
        const double beside = std::cos(qDegreesToRadians(angle(q - p) - from - span / 2)); // 1 in the middle, c on the edges
        if(q != p && beside > c - 1e-4)
            most = qMin(most, length(q - p) * s * (beside + std::sqrt(qMax(0., beside * beside - c * c))) / (c * c));
    }
    return most;
}

static QList<corner> allCorners(const section &s)
{
    QList<QLineF> lines;
    for(const part &p : s.parts)
        lines += p.lines();
    const double tolerance = s.tolerance();
    const QList<QPointF> points = candidates(s, lines, tolerance);
    QList<QList<ray>> borders;
    for(const QPointF &p : points)
        borders.append(bordersFrom(p, s, lines, tolerance));

    QList<QPointF> obstacles; // where the outline does not go straight on
    for(int k = 0; k < points.size(); k++)
    {
        const QList<ray> &b = borders[k];
        if(!b.isEmpty() && (b.size() > 2 || b[0].curved || b[1].curved || !isSameAngle(b[0].angle + 180, b[1].angle)))
            obstacles.append(points[k]);
    }

    QList<corner> corners;
    for(int k = 0; k < points.size(); k++)
        for(int i = 0; i < borders[k].size(); i++)
        {
            const ray &r = borders[k][i], &next = borders[k][(i + 1) % borders[k].size()];
            const double span = angleBetween(r.angle, next.angle);
            if(span > 1 && span < 179 && !r.curved && !next.curved)
                corners.append({points[k], r.angle, span, !r.material, maxRadiusBetween(points[k], r.angle, span, obstacles)});
        }
    return corners;
}

// how much of the edges a rounding with the radius 1 needs
static double needed(const corner &c)
{
    return 1 / std::tan(qDegreesToRadians(c.angle / 2));
}

double maxRadius(const QList<corner> &corners)
{
    double most = INFINITY;
    for(const corner &c : corners)
    {
        most = qMin(most, c.maxRadius);
        for(const corner &other : corners) // at the other end of an edge
        {
            const QPointF d = other.p - c.p;
            if(!d.isNull() && (isSameAngle(angle(d), c.from) || isSameAngle(angle(d), c.from + c.angle)))
                most = qMin(most, length(d) / (needed(c) + needed(other)));
        }
    }
    return most;
}

QList<corner> findCorners(const section &s)
{
    const double tolerance = s.tolerance();
    const auto inside = [&](const corner &c) // others can be at the same point
    { return c.p + polar(10 * tolerance, c.from + c.angle / 2); };
    const auto isImage = [&](const corner &a, const corner &b)
    {
        const QPointF p = inside(a), q = inside(b);
        return (s.symmetricX && length(q - QPointF(p.x(), -p.y())) < tolerance) ||
               (s.symmetricY && length(q - QPointF(-p.x(), p.y())) < tolerance) ||
               (s.symmetricX && s.symmetricY && length(q + p) < tolerance);
    };
    QList<corner> corners;
    for(const corner &c : allCorners(s.whole()))
    {
        const auto original = std::find_if(corners.begin(), corners.end(), [&](const corner &o)
                                           { return isImage(o, c); });
        if(original == corners.end())
            corners.append(c);
        else // both are rounded
            original->maxRadius = maxRadius({*original, c});
    }
    return corners;
}

QList<part> rounding(const corner &c, double radius)
{
    const double to = c.from + c.angle;
    const QPointF centre = c.p + polar(radius / std::sin(qDegreesToRadians(c.angle / 2)), c.from + c.angle / 2);
    const part sector = part::sector(c.inner, centre, radius, to + 90, c.from + 270);
    if(std::abs(c.angle - 90) < 1e-6)
    {
        const double turned = std::remainder(c.from, 90);
        return {part(part::Rectangle, !c.inner, {c.p, centre}, std::abs(turned) < 1e-9 ? 0 : turned), sector};
    }
    const double side = radius * needed(c);
    return {part(part::Polygon, !c.inner, {c.p, c.p + polar(side, c.from), centre, c.p + polar(side, to)}), sector};
}
