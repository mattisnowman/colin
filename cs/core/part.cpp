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

#include "part.h"

#include <QTransform>
#include <QtMath>
#include <algorithm>
#include <cmath>

double length(const QPointF &p)
{
    return std::hypot(p.x(), p.y());
}

double angle(const QPointF &p)
{
    return qRadiansToDegrees(std::atan2(p.y(), p.x()));
}

QPointF polar(double r, double degrees)
{
    return QTransform().rotate(degrees).map(QPointF(r, 0)); // exact for right angles
}

// on the line in this direction
static QPointF projected(const QPointF &p, double degrees)
{
    const QPointF u = polar(1, degrees);
    return QPointF::dotProduct(p, u) * u;
}

static double cross(const QPointF &a, const QPointF &b)
{
    return a.x() * b.y() - a.y() * b.x();
}

double angleBetween(double from, double to)
{
    return std::fmod(to - from + 720, 360);
}

double sectorSpan(const QList<QPointF> &p)
{
    const double tiny = 1e-9;
    const double span = angleBetween(angle(p[1] - p[0]), angle(p[2] - p[0]));
    return span < tiny || span > 360 - tiny ? 360 : span;
}

// ---------------------------------------------------------------- formulas

// from the principal axes u and v to x and y
static areaValues turnedValues(double A, const QPointF &c, double Iu, double Iv, const QPointF &u)
{
    return {A, c,
            Iu * u.x() * u.x() + Iv * u.y() * u.y(),
            Iu * u.y() * u.y() + Iv * u.x() * u.x(),
            (Iv - Iu) * u.x() * u.y()};
}

rectangleSteps::rectangleSteps(const part &rectangle)
{
    const QList<QPointF> &p = rectangle.points();
    u = polar(1, rectangle.rotation());
    v = QPointF(-u.y(), u.x());
    const double along = QPointF::dotProduct(p[1] - p[0], u), across = QPointF::dotProduct(p[1] - p[0], v);
    corner = p[0] + qMin(0., along) * u + qMin(0., across) * v;
    b = std::abs(along);
    h = std::abs(across);
    Iu = b * h * h * h / 12;
    Iv = h * b * b * b / 12;
}

static areaValues rectangleValues(const part &p)
{
    const rectangleSteps q(p);
    return turnedValues(q.b * q.h, (p.points()[0] + p.points()[1]) / 2, q.Iu, q.Iv, q.u);
}

static areaValues circleValues(const QList<QPointF> &p)
{
    const double r = length(p[1] - p[0]);
    const double I = M_PI * std::pow(r, 4) / 4;
    return {M_PI * r * r, p[0], I, I, 0};
}

sectorSteps::sectorSteps(const part &sector)
{
    const QList<QPointF> &p = sector.points();
    const double span = sectorSpan(p);
    r = length(p[1] - p[0]);
    alpha = qDegreesToRadians(span / 2);
    phi = angle(p[1] - p[0]) + span / 2;
    A = r * r * alpha;
    s = 2 * r * std::sin(alpha) / (3 * alpha);
    Iu = std::pow(r, 4) / 4 * (alpha - std::sin(alpha) * std::cos(alpha));
    Iv = std::pow(r, 4) / 4 * (alpha + std::sin(alpha) * std::cos(alpha)) - A * s * s;
}

bool isQuarterCircle(const part &sector)
{
    const sectorSteps q(sector);
    return std::abs(q.alpha - M_PI / 4) < 1e-6 && std::abs(std::remainder(q.phi - 45, 90)) < 1e-4;
}

static areaValues sectorValues(const part &p)
{
    const sectorSteps q(p);
    const QPointF u = polar(1, q.phi);
    return turnedValues(q.A, p.points()[0] + q.s * u, q.Iu, q.Iv, u);
}

static areaValues triangleValues(const QList<QPointF> &p)
{
    areaValues v;
    v.A = std::abs(cross(p[1] - p[0], p[2] - p[0])) / 2;
    v.c = (p[0] + p[1] + p[2]) / 3;
    for(int i = 0; i < 3; i++)
    {
        const QPointF d = p[(i + 1) % 3] - p[i];
        v.Ix += v.A / 36 * d.y() * d.y();
        v.Iy += v.A / 36 * d.x() * d.x();
        v.Ixy += v.A / 36 * d.x() * d.y();
    }
    return v;
}

// ---------------------------------------------------------------- polygons

// cross products smaller than that are rounding errors
static double tolerance(const QList<QPointF> &p)
{
    const QRectF r = QPolygonF(p).boundingRect();
    return 1e-12 * (r.width() * r.width() + r.height() * r.height());
}

static int turn(const QPointF &a, const QPointF &b, const QPointF &c, double tol)
{
    const double t = cross(b - a, c - a);
    return t > tol ? 1 : (t < -tol ? -1 : 0);
}

// p is on the straight line through a and b
static bool isBetween(const QPointF &p, const QPointF &a, const QPointF &b)
{
    return QPointF::dotProduct(a - p, b - p) <= 0;
}

static bool touch(const QPointF &a, const QPointF &b, const QPointF &c, const QPointF &d, double tol)
{
    const int c1 = turn(a, b, c, tol), d1 = turn(a, b, d, tol);
    const int a1 = turn(c, d, a, tol), b1 = turn(c, d, b, tol);
    return (c1 * d1 < 0 && a1 * b1 < 0) ||
           (c1 == 0 && isBetween(c, a, b)) || (d1 == 0 && isBetween(d, a, b)) ||
           (a1 == 0 && isBetween(a, c, d)) || (b1 == 0 && isBetween(b, c, d));
}

static bool isSimple(const QList<QPointF> &p)
{
    const int n = p.size();
    if(n < 3)
        return false;
    const double tol = tolerance(p);
    for(int i = 0; i < n; i++)
    {
        const QPointF &a = p[i], &b = p[(i + 1) % n], &c = p[(i + 2) % n];
        if(a == b || (turn(a, b, c, tol) == 0 && QPointF::dotProduct(b - a, c - b) <= 0)) // turns back
            return false;
        for(int j = i + 2; j < n && (j + 1) % n != i; j++)
            if(touch(a, b, p[j], p[(j + 1) % n], tol))
                return false;
    }
    return true;
}

static bool isEar(const QList<QPointF> &p, int i, int orientation, double tol)
{
    const int n = p.size();
    const int before = (i + n - 1) % n, after = (i + 1) % n;
    const QPointF t[] = {p[before], p[i], p[after]};
    if(turn(t[0], t[1], t[2], tol) != orientation)
        return false;
    for(int j = 0; j < n; j++)
    {
        if(j == before || j == i || j == after)
            continue;
        bool inside = true;
        for(int k = 0; k < 3; k++)
            inside = inside && turn(t[k], t[(k + 1) % 3], p[j], tol) != -orientation;
        if(inside)
            return false;
    }
    return true;
}

// cuts off one corner after the other
static QList<QList<QPointF>> triangles(QList<QPointF> p)
{
    const double tol = tolerance(p);
    double doubleArea = 0;
    for(int i = 0; i < p.size(); i++)
        doubleArea += cross(p[i] - p[0], p[(i + 1) % p.size()] - p[0]);
    const int orientation = doubleArea > 0 ? 1 : -1;

    QList<QList<QPointF>> result;
    for(int i = 0; i < p.size() && p.size() > 2;)
    {
        const int n = p.size();
        const QList<QPointF> t = {p[(i + n - 1) % n], p[i], p[(i + 1) % n]};
        const bool straight = turn(t[0], t[1], t[2], tol) == 0;
        if(!straight && !isEar(p, i, orientation, tol))
        {
            i++;
            continue;
        }
        if(!straight)
            result.append(t);
        p.removeAt(i);
        i = 0;
    }
    return result;
}

// -------------------------------------------------------------------- part

part part::sector(bool hole, const QPointF &centre, double r, double from, double to)
{
    return part(Sector, hole, {centre, centre + polar(r, from), centre + polar(r, to)});
}

int part::pointCount(Type type)
{
    return type == Polygon ? 0 : (type == Sector ? 3 : 2);
}

QString part::name(Type type)
{
    static const char *const names[] = {"rectangle", "circle", "sector", "polygon"};
    return names[type];
}

double part::radius() const
{
    return length(points_[1] - points_[0]);
}

void part::translate(const QPointF &d)
{
    for(QPointF &p : points_)
        p += d;
}

void part::rotate(const QPointF &centre, double degrees)
{
    const QTransform t = QTransform().rotate(degrees);
    for(QPointF &p : points_)
        p = centre + t.map(p - centre);
    if(type_ == Rectangle)
        rotation_ = std::remainder(rotation_ + degrees, 360);
}

part part::mirrored(bool aboutX, bool aboutY) const
{
    part m = *this;
    for(QPointF &p : m.points_)
        p = QPointF(aboutY ? -p.x() : p.x(), aboutX ? -p.y() : p.y());
    if(aboutX != aboutY)
    {
        m.rotation_ = -rotation_;
        if(type_ == Sector) // still counter-clockwise
            m.points_.swapItemsAt(1, 2);
    }
    return m;
}

bool part::hasSameShape(const part &mirrored) const
{
    const auto outlinePoints = [](const part &p)
    {
        QList<QPointF> points = p.cornerPoints();
        for(const QLineF &l : p.lines())
            points.append(l.center());
        return points;
    };
    const double tolerance = 1e-4 * qMax(bounds().width(), bounds().height());
    const QList<QPointF> others = outlinePoints(mirrored);
    for(const QPointF &p : outlinePoints(*this))
        if(std::none_of(others.begin(), others.end(), [&](const QPointF &q)
                        { return length(q - p) < tolerance; }))
            return false;
    return true;
}

void part::setPoint(int i, const QPointF &p)
{
    const QPointF centre = points_[0];
    if((type_ == Circle || type_ == Sector) && i == 0)
        translate(p - centre);
    else if(type_ == Sector && i == 1)
        *this = sector(hole_, centre, length(p - centre), angle(p - centre), angle(points_[2] - centre));
    else if(type_ == Sector)
        points_[2] = centre + polar(radius(), angle(p - centre));
    else if(type_ == Rectangle && i > 1)
    {
        const QPointF fixed = handles()[5 - i], b = projected(p - fixed, rotation_);
        points_[i - 2] = fixed + b; // see cornerPoints()
        points_[3 - i] = p - b;
    }
    else
        points_[i] = p;
}

part part::standard(Type type)
{
    if(type == Sector)
        return sector(false, QPointF(), 1, 0, 90);
    if(type == Polygon)
        return part(type, false, {QPointF()});
    return part(type, false, {QPointF(), QPointF(1, type == Rectangle ? 1 : 0)});
}

QList<dimension> part::dimensions() const
{
    QList<dimension> list;
    const auto addPoint = [&](const QPointF &p)
    {
        list.append({"x", dimension::Coordinate, p.x()});
        list.append({"y", dimension::Coordinate, p.y()});
    };
    if(type_ == Polygon)
    {
        for(const QPointF &p : points_)
            addPoint(p);
        return list;
    }
    if(type_ == Rectangle)
    {
        const rectangleSteps r(*this);
        addPoint(r.corner);
        list.append({"b", dimension::Size, r.b});
        list.append({"h", dimension::Size, r.h});
        list.append({"φ", dimension::Angle, rotation_});
        return list;
    }
    addPoint(points_[0]);
    list.append({"r", dimension::Size, radius()});
    if(type_ == Sector)
    {
        const double from = angle(points_[1] - points_[0]);
        list.append({"from", dimension::Angle, from});
        list.append({"to", dimension::Angle, from + sectorSpan(points_)});
    }
    return list;
}

void part::setDimension(int i, double value)
{
    if(type_ == Polygon)
    {
        (i % 2 == 0 ? points_[i / 2].rx() : points_[i / 2].ry()) = value;
        return;
    }
    QList<dimension> d = dimensions();
    d[i].value = value;
    const QPointF p(d[0].value, d[1].value);
    if(type_ == Rectangle)
    {
        *this = part(type_, hole_, {p, p + QPointF(d[2].value, d[3].value)});
        rotate(p, d[4].value);
    }
    else if(type_ == Circle)
        points_ = {p, p + QPointF(d[2].value, 0)};
    else
        *this = sector(hole_, p, d[2].value, d[3].value, d[4].value);
}

bool part::isValid() const
{
    for(const QPointF &p : points_)
        if(!(std::abs(p.x()) < 1e9 && std::abs(p.y()) < 1e9)) // also nan
            return false;
    if(type_ == Polygon)
        return isSimple(points_);
    return points_.size() == pointCount(type_) && pieces().first().values.A > 0;
}

QList<piece> part::pieces() const
{
    switch(type_)
    {
    case Rectangle:
        return {{points_, rectangleValues(*this)}};
    case Circle:
        return {{points_, circleValues(points_)}};
    case Sector:
        return {{points_, sectorValues(*this)}};
    case Polygon:
        break;
    }
    QList<piece> result;
    for(const QList<QPointF> &t : triangles(points_))
        result.append({t, triangleValues(t)});
    return result;
}

double part::area() const
{
    double sum = 0;
    for(const piece &p : pieces())
        sum += p.values.A;
    return sum;
}

bool part::contains(const QPointF &p) const
{
    if(type_ == Rectangle || type_ == Polygon)
        return outline().containsPoint(p, Qt::OddEvenFill);
    const QPointF d = p - points_[0];
    return length(d) < radius() && (type_ == Circle || sectorSpan({{}, points_[1] - points_[0], d}) < sectorSpan(points_));
}

QPainterPath part::path() const
{
    QPainterPath path;
    if(type_ == Rectangle || type_ == Polygon)
        path.addPolygon(outline());
    else
    {
        const double r = radius();
        const QRectF circle(points_[0] - QPointF(r, r), QSizeF(2 * r, 2 * r));
        if(type_ == Circle)
            path.addEllipse(circle);
        else
        {
            path.moveTo(points_[0]);
            path.arcTo(circle, -angle(points_[1] - points_[0]), -sectorSpan(points_)); // for Qt y goes down
        }
    }
    path.closeSubpath();
    return path;
}

QPolygonF part::outline() const
{
    const QList<QPointF> corners = cornerPoints();
    return type_ == Rectangle ? QPolygonF{corners[0], corners[3], corners[1], corners[2]} : corners;
}

QList<QLineF> part::lines() const
{
    if(type_ == Circle)
        return {};
    if(type_ == Sector)
        return {{points_[0], points_[1]}, {points_[0], points_[2]}};
    const QPolygonF corners = outline();
    QList<QLineF> lines;
    for(int i = 0; i < corners.size(); i++)
        lines.append(QLineF(corners[i], corners[(i + 1) % corners.size()]));
    return lines;
}

QList<QPointF> part::cornerPoints() const
{
    QList<QPointF> corners = points_;
    if(type_ == Rectangle)
    {
        const QPointF b = projected(points_[1] - points_[0], rotation_);
        corners.append(points_[1] - b);
        corners.append(points_[0] + b);
    }
    else if(type_ != Polygon)
    {
        const double r = radius();
        const double from = type_ == Sector ? angle(points_[1] - points_[0]) : 0;
        const double span = type_ == Sector ? sectorSpan(points_) : 360;
        if(type_ == Circle)
            corners.removeLast(); // any point on it
        const QPointF outermost[] = {{r, 0}, {0, r}, {-r, 0}, {0, -r}};
        for(const QPointF &p : outermost)
            if(angleBetween(from, angle(p)) <= span)
                corners.append(points_[0] + p);
    }
    return corners;
}

QRectF part::bounds() const
{
    return QPolygonF(cornerPoints()).boundingRect();
}
