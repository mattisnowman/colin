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

#ifndef PART_H
#define PART_H

#include <QLineF>
#include <QList>
#include <QPainterPath>
#include <QPointF>
#include <QPolygonF>
#include <QString>

/* The area, its centre and the moments of inertia about the axes through this centre.
 * Ixy is the integral of x*y */
struct areaValues
{
    double A = 0;
    QPointF c;
    double Ix = 0, Iy = 0, Ixy = 0;
};

/* Something with a formula: a part, or one of the triangles of a polygon */
struct piece
{
    QList<QPointF> points;
    areaValues values; // always positive, also of a hole
};

/* One number the user can edit */
struct dimension
{
    enum Kind
    {
        Coordinate,
        Size, // more than 0
        Angle // in degrees
    };
    QString name;
    Kind kind;
    double value;
};

/* One part of the cross section, in meters, y goes up. It is defined by its points:
 *   rectangle: two opposite corners, and the angle its side b is turned by
 *   circle:    centre, a point on the circle
 *   sector:    centre, start and end of the arc (counter-clockwise)
 *   polygon:   all corners */
class part
{
public:
    enum Type
    {
        Rectangle,
        Circle,
        Sector,
        Polygon
    };

    part(Type type, bool hole, const QList<QPointF> &points, double rotation = 0) :
        type_(type), hole_(hole), points_(points), rotation_(rotation) {}

    static part sector(bool hole, const QPointF &centre, double r, double from, double to); // in degrees
    static int pointCount(Type type);                                                       // 0 for any number

    Type type() const { return type_; }
    static QString name(Type type); // also in the files
    QString name() const { return name(type_); }

    bool isHole() const { return hole_; }
    void setHole(bool hole) { hole_ = hole; }
    int sign() const { return hole_ ? -1 : 1; }

    const QList<QPointF> &points() const { return points_; }
    // what can be dragged: the points, and also the other corners of a rectangle
    QList<QPointF> handles() const { return type_ == Rectangle ? cornerPoints() : points_; }
    void setPoint(int i, const QPointF &p); // a handle, the first one of a circle or sector moves all
    void insertPoint(int i, const QPointF &p) { points_.insert(i, p); }
    void removePoint(int i) { points_.removeAt(i); }
    double rotation() const { return rotation_; } // in degrees, 0 if it is not a rectangle
    void translate(const QPointF &d);
    void rotate(const QPointF &centre, double degrees); // counter-clockwise
    part mirrored(bool aboutX, bool aboutY) const;      // about the axes of the coordinate system
    bool hasSameShape(const part &mirrored) const;      // with a tolerance for rounded numbers

    static part standard(Type type);     // to set its dimensions, a polygon has only one point
    QList<dimension> dimensions() const; // of a polygon x and y of each corner
    void setDimension(int i, double value);

    // false without an area, if the outline of a polygon touches itself, or too large to calculate with
    bool isValid() const;
    QList<piece> pieces() const;

    double area() const;                   // also of holes more than 0
    bool contains(const QPointF &p) const; // exact, for Qt a curve in a path is only good to 0.01
    QPainterPath path() const;
    QPolygonF outline() const;           // of a rectangle or polygon
    QList<QLineF> lines() const;         // the straight parts of the outline
    QList<QPointF> cornerPoints() const; // corners, centres and the outermost points of arcs
    QRectF bounds() const;

    bool operator==(const part &other) const = default;

private:
    double radius() const;

    Type type_;
    bool hole_;
    QList<QPointF> points_;
    double rotation_;
};

double length(const QPointF &p);
double angle(const QPointF &p); // of the direction in degrees
QPointF polar(double r, double degrees);
double angleBetween(double from, double to); // counter-clockwise, from 0 to less than 360
double sectorSpan(const QList<QPointF> &p);  // in degrees, more than 0 and up to 360

/* The steps to the values of a rectangle */
struct rectangleSteps
{
    explicit rectangleSteps(const part &rectangle);

    QPointF u, v;   // the directions of b and h
    QPointF corner; // the lower left one before it is turned
    double b, h;
    double Iu, Iv;
};

/* The steps to the values of a sector. u is its axis of symmetry */
struct sectorSteps
{
    explicit sectorSteps(const part &sector);

    double r;
    double alpha; // half of the angle in radians
    double phi;   // direction of u in degrees
    double A;
    double s; // from the centre of the circle to the one of the area
    double Iu, Iv;
};

bool isQuarterCircle(const part &sector); // its lines have the directions of x and y

#endif // PART_H
