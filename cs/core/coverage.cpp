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

#include "coverage.h"

#include <QMap>
#include <QtMath>
#include <algorithm>
#include <cmath>

namespace
{
    /* A piece of an outline with only one y for each x: a straight line, or a part of the
     * upper or lower half of a circle */
    struct edge
    {
        int part;
        double x0, x1; // from left to right
        QPointF a, b;  // the ends of a line, a is the centre of a circle
        double r;      // 0 for a line
        bool upper;

        double y(double x) const
        {
            if(r == 0)
                return a.y() + (b.y() - a.y()) * (x - a.x()) / (b.x() - a.x());
            const double h = std::sqrt(qMax(0., r * r - (x - a.x()) * (x - a.x())));
            return a.y() + (upper ? h : -h);
        }
    };

    // what is between two edges that follow each other in a vertical strip
    struct cell
    {
        double left, right;
        edge below, above;
        QList<int> parts;
        int count; // areas minus holes

        double middle() const { return (left + right) / 2; }
        double height() const { return above.y(middle()) - below.y(middle()); }
    };
} // namespace

static QList<edge> edgesOf(const part &p, int i)
{
    QList<edge> edges;
    const auto addLine = [&](const QPointF &a, const QPointF &b)
    {
        if(a.x() != b.x())
            edges.append({i, qMin(a.x(), b.x()), qMax(a.x(), b.x()), a, b, 0, false});
    };
    const auto addArc = [&](const QPointF &centre, double r, double from, double to)
    {
        while(from < to)
        {
            const double end = qMin(to, (std::floor(from / 180) + 1) * 180); // where the half circle ends
            const double x0 = centre.x() + r * std::cos(qDegreesToRadians(from)), x1 = centre.x() + r * std::cos(qDegreesToRadians(end));
            edges.append({i, qMin(x0, x1), qMax(x0, x1), centre, QPointF(), r, std::sin(qDegreesToRadians((from + end) / 2)) > 0});
            from = end;
        }
    };

    for(const QLineF &l : p.lines())
        addLine(l.p1(), l.p2());
    const QList<QPointF> &q = p.points();
    if(p.type() == part::Circle || p.type() == part::Sector)
    {
        const double from = angle(q[1] - q[0]);
        addArc(q[0], length(q[1] - q[0]), from, from + (p.type() == part::Circle ? 360 : sectorSpan(q)));
    }
    return edges;
}

// Where the endless lines or whole circles of two edges cross
static QList<double> crossings(const edge &e, const edge &f)
{
    if(e.r == 0 && f.r == 0)
    {
        const QPointF d = e.b - e.a, g = f.b - f.a, h = f.a - e.a;
        const double cross = d.x() * g.y() - d.y() * g.x();
        return cross == 0 ? QList<double>() : QList<double>{e.a.x() + d.x() * (h.x() * g.y() - h.y() * g.x()) / cross};
    }
    if(e.r == 0)
        return crossings(f, e);

    // the point next to the centre of e on the line, or on the line through both crossings
    QPointF middle, direction;
    if(f.r == 0)
    {
        direction = (f.b - f.a) / length(f.b - f.a);
        middle = f.a + direction * QPointF::dotProduct(e.a - f.a, direction);
    }
    else
    {
        const double d = length(f.a - e.a);
        if(d == 0)
            return {};
        const QPointF u = (f.a - e.a) / d;
        direction = QPointF(-u.y(), u.x());
        middle = e.a + u * (e.r * e.r - f.r * f.r + d * d) / (2 * d);
    }
    const double rest = e.r * e.r - QPointF::dotProduct(middle - e.a, middle - e.a);
    if(rest < 0)
        return {};
    const double dx = std::sqrt(rest) * direction.x();
    return {middle.x() - dx, middle.x() + dx};
}

/* Cuts everything into vertical strips without any corner or crossing inside. The edges do not
 * change their order in a strip, so it is enough to go through them in its middle.
 * The cells are sorted from left to right and upwards */
static QList<cell> cellsOf(const section &s)
{
    QList<edge> edges;
    for(int i = 0; i < s.parts.size(); i++)
        edges += edgesOf(s.parts[i], i);
    const double tolerance = s.tolerance();

    QList<double> xs;
    for(int i = 0; i < edges.size(); i++)
    {
        xs << edges[i].x0 << edges[i].x1;
        for(int j = 0; j < i; j++)
            for(const double x : crossings(edges[i], edges[j]))
                if(x > qMax(edges[i].x0, edges[j].x0) && x < qMin(edges[i].x1, edges[j].x1))
                    xs << x;
    }
    std::sort(xs.begin(), xs.end());

    QList<cell> cells;
    for(int k = 0; k + 1 < xs.size(); k++)
    {
        const double left = xs[k], right = xs[k + 1], x = (left + right) / 2;
        if(right - left < tolerance)
            continue;
        QList<edge> strip;
        for(const edge &e : edges)
            if(e.x0 < x && x < e.x1)
                strip.append(e);
        std::sort(strip.begin(), strip.end(), [x](const edge &e, const edge &f)
                  { return e.y(x) < f.y(x); });

        QList<int> inside;
        for(int j = 0; j + 1 < strip.size(); j++)
        {
            if(!inside.removeOne(strip[j].part))
                inside.append(strip[j].part);
            cell c = {left, right, strip[j], strip[j + 1], inside, 0};
            for(const int i : inside)
                c.count += s.parts[i].sign();
            if(c.height() >= tolerance)
                cells.append(c);
        }
    }
    return cells;
}

QList<mistake> findMistakes(const section &drawn)
{
    const section s = drawn.whole();
    QList<mistake> mistakes;
    for(const cell &c : cellsOf(s))
    {
        if(c.count == 0 || c.count == 1)
            continue;
        mistake m = {c.count, {}, {}};
        for(const int i : c.parts)
            if(s.parts[i].isHole() == (c.count < 0))
                m.parts.append(i);
        std::sort(m.parts.begin(), m.parts.end());
        const int steps = 16;
        for(int n = 0; n <= steps; n++)
        {
            const double x = c.left + (c.right - c.left) * n / steps;
            m.outline.append(QPointF(x, c.above.y(x)));
            m.outline.prepend(QPointF(x, c.below.y(x)));
        }
        mistakes.append(m);
    }
    return mistakes;
}

QList<QList<int>> findPieces(const section &drawn)
{
    const section s = drawn.whole();
    const double tolerance = s.tolerance();
    QList<cell> cells = cellsOf(s);
    cells.removeIf([](const cell &c)
                   { return c.count <= 0; });

    // the first cell of the piece of each cell
    QList<int> first(cells.size());
    const auto join = [&](int i, int j)
    { std::replace(first.begin(), first.end(), qMax(first[i], first[j]), qMin(first[i], first[j])); };
    for(int j = 0; j < cells.size(); j++)
    {
        first[j] = j;
        const cell &c = cells[j];
        for(int i = j - 1; i >= 0 && c.left - cells[i].right < tolerance; i--)
        {
            const cell &d = cells[i];
            if(d.left == c.left)
            {
                if(c.below.y(c.middle()) - d.above.y(c.middle()) < tolerance)
                    join(i, j);
            }
            else if(qMin(c.above.y(c.left), d.above.y(d.right)) - qMax(c.below.y(c.left), d.below.y(d.right)) > tolerance)
                join(i, j);
        }
    }

    struct piece
    {
        double area = 0;
        QList<int> parts;
    };
    QList<double> areas;
    for(const part &p : s.parts)
        areas.append(p.area());
    QMap<int, piece> pieces;
    for(int i = 0; i < cells.size(); i++)
    {
        piece &p = pieces[first[i]];
        p.area += (cells[i].right - cells[i].left) * cells[i].height();
        int seen = -1; // the smallest area, a larger one can be below a hole
        for(const int k : cells[i].parts)
            if(!s.parts[k].isHole() && (seen < 0 || areas[k] < areas[seen]))
                seen = k;
        if(!p.parts.contains(seen))
            p.parts.append(seen);
    }
    QList<piece> sorted = pieces.values();
    std::sort(sorted.begin(), sorted.end(), [](const piece &a, const piece &b)
              { return a.area > b.area; });
    QList<QList<int>> parts;
    for(piece &p : sorted)
    {
        std::sort(p.parts.begin(), p.parts.end());
        parts.append(p.parts);
    }
    return parts;
}

QStringList describeMistakes(const section &s)
{
    const QList<image> images = s.images();
    const auto namesOf = [&](const QList<int> &parts)
    {
        QStringList names;
        for(const int i : parts)
            names << "#" + images[i].number();
        return names.join(", ");
    };
    QStringList lines;
    for(const mistake &m : findMistakes(s))
    {
        const QString all = namesOf(m.parts);
        if(m.count > 1)
            lines << "The areas " + all + " overlap, this is counted more than once.";
        else if(m.parts.size() == 1)
            lines << "The hole " + all + " is not fully covered by an area.";
        else
            lines << "The holes " + all + " overlap, this is subtracted more than once.";
    }
    lines.removeDuplicates();
    lines.sort();

    QList<QList<int>> loose = findPieces(s).mid(1);
    std::sort(loose.begin(), loose.end());
    QStringList pieces;
    for(const QList<int> &parts : loose)
        pieces << namesOf(parts);
    if(!pieces.isEmpty())
        lines << "Not connected with the rest: " + pieces.join(" / ");
    return lines;
}
