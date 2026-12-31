// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "drawnsection.h"

#include <QMap>
#include <QtMath>
#include <algorithm>
#include <cmath>

#include "coverage.h"
#include "drawing.h"

namespace
{
    // adds the parts from the bottom to the top
    class sectionDrawer
    {
    public:
        explicit sectionDrawer(const sectionDrawing &d) :
            shapes(d.size), d(d), c(d.c), t(d.toPixels), images(d.shown.images()), whole(d.shown.whole())
        {
            for(const part &p : whole.parts)
                outlines.append(t.map(p.path()).toFillPolygon());
        }
        QList<shape> draw();

    private:
        void dot(const QPointF &place, double radius, const QColor &inside, const QColor &rim);
        void label(const QPointF &middle, const QString &text, const QColor &ink, double frameRadius) { shapes.addLabel(middle, {}, text, ink, c.background, frameRadius); }

        void drawMirroredSide();
        void drawAreas();
        void drawHoles();
        void drawMistakes();
        void drawSymmetry();
        void drawCentre();
        void drawNumbers(const image &m);
        QColor lineColor(const image &m) const;
        QPainterPath visible(const QPolygonF &line, int part) const;
        QPointF numberPosition(const part &q, const piece &shape) const;

        shapeList shapes;
        const sectionDrawing &d;
        const colors &c;
        const QTransform &t;
        const QList<image> images;
        const section whole;
        QList<QPolygonF> outlines; // of all images, in pixels
    };
} // namespace

void sectionDrawer::dot(const QPointF &place, double radius, const QColor &inside, const QColor &rim)
{
    shapes.addDot(place, radius + lineWidth / 2, rim);
    shapes.addDot(place, radius - lineWidth / 2, inside);
}

QList<QPointF> handlePositions(const part &q, const QTransform &t)
{
    const QRectF size = t.mapRect(q.bounds());
    QList<QPointF> positions;
    if(qMax(size.width(), size.height()) > 40)
        for(const QPointF &h : q.handles())
            positions.append(t.map(h));
    return positions;
}

// gray where nothing can be drawn, the mirror images are there
void sectionDrawer::drawMirroredSide()
{
    const QRectF all(QPointF(), d.size);
    QRectF drawingSide = all;
    if(d.shown.symmetricY)
        drawingSide.setLeft(qBound(0., t.dx(), all.width()));
    if(d.shown.symmetricX)
        drawingSide.setBottom(qBound(0., t.dy(), all.height()));
    QPainterPath mirrored; // the inner rectangle is a hole
    mirrored.addRect(all);
    mirrored.addRect(drawingSide);
    if(drawingSide != all)
        shapes.addFill(mirrored, faded(c.ink, 30));
}

QColor sectionDrawer::lineColor(const image &m) const
{
    return m.primes > 0 ? faded(c.reference, 130) : m.shape.isHole() ? c.ink
                                                                     : c.area(m.original);
}

// All sides of an area farther inside
static QPolygonF inner(const QPolygonF &area, double distance)
{
    const int n = area.size();
    double turn = 0;
    for(int i = 0; i < n; i++)
        turn += area[i].x() * area[(i + 1) % n].y() - area[(i + 1) % n].x() * area[i].y();
    const auto normal = [&](int i)
    {
        const QPointF d = area[(i + 1) % n] - area[i];
        return QPointF(-d.y(), d.x()) / qMax(1e-9, length(d)) * (turn > 0 ? 1 : -1);
    };
    QPolygonF all;
    for(int i = 0; i < n; i++)
    {
        const QPointF sum = normal((i + n - 1) % n) + normal(i);
        all.append(area[i] + sum * distance * 2 / qMax(0.2, QPointF::dotProduct(sum, sum))); // not endless at a sharp corner
    }
    return all;
}

// The pieces of a line that are not covered, or in a hole
QPainterPath sectionDrawer::visible(const QPolygonF &line, int part) const
{
    QList<int> others;
    for(int k = 0; k < outlines.size(); k++)
        if(k != part && outlines[k].boundingRect().intersects(line.boundingRect()))
            others.append(k);
    QPainterPath all;
    for(int i = 0; i + 1 < line.size(); i++)
    {
        const QLineF side(line[i], line[i + 1]);
        QList<double> cuts = {0, 1};
        for(const int k : others)
            for(int j = 0; j + 1 < outlines[k].size(); j++)
            {
                QPointF at;
                if(side.intersects(QLineF(outlines[k][j], outlines[k][j + 1]), &at) == QLineF::BoundedIntersection)
                    cuts.append(QLineF(side.p1(), at).length() / side.length());
            }
        std::sort(cuts.begin(), cuts.end());
        for(int j = 0; j + 1 < cuts.size(); j++)
        {
            const QPointF middle = side.pointAt((cuts[j] + cuts[j + 1]) / 2), from = side.pointAt(cuts[j]);
            QList<int> there = {part}; // rounded numbers could be outside
            for(const int k : others)
                if(outlines[k].containsPoint(middle, Qt::OddEvenFill))
                    there.append(k);
            if(cuts[j] == cuts[j + 1] || seenPart(whole.parts, there) != part)
                continue;
            if(all.currentPosition() != from || all.isEmpty())
                all.moveTo(from);
            all.lineTo(side.pointAt(cuts[j + 1]));
        }
    }
    return all;
}

// the smaller ones cover the larger ones, their lines are inside and do not cover the neighbors
void sectionDrawer::drawAreas()
{
    QMap<int, QPainterPath> visibleAreas;
    for(const visiblePiece &p : visiblePieces(d.shown))
    {
        visibleAreas[p.part].addPolygon(t.map(p.outline));
        visibleAreas[p.part].closeSubpath();
    }
    for(int i = 0; i < images.size(); i++)
    {
        const image &m = images[i];
        if(m.shape.isHole())
            continue;
        shapes.addFill(visibleAreas[i], m.primes > 0 ? faded(c.reference, 25) : faded(c.area(m.original), 70));
        if(d.triangles && m.primes == 0 && m.shape.type() == part::Polygon)
        {
            QList<QLineF> sides = m.shape.lines();
            for(const piece &triangle : m.shape.pieces())
                for(int k = 0; k < 3; k++)
                {
                    const QLineF side(triangle.points[k], triangle.points[(k + 1) % 3]);
                    if(sides.contains(side) || sides.contains(QLineF(side.p2(), side.p1())))
                        continue;
                    sides.append(side); // the next triangle has it too
                    shapes.addLine(visible(t.map(QPolygonF({side.p1(), side.p2()})), i), 1, lineColor(m), Qt::DashLine);
                }
        }
        QPolygonF edges = outlines[i];
        edges.removeLast(); // the first one again
        edges = inner(edges, lineWidth / 2);
        edges.append(edges.first());
        shapes.addLine(visible(edges, i), lineWidth, lineColor(m));
    }
}

void sectionDrawer::drawHoles()
{
    for(const image &m : images)
        if(m.shape.isHole())
            shapes.addLine(t.map(m.shape.path()), lineWidth, lineColor(m));
}

// the lines of both directions inside of a polygon
static QPainterPath hatching(const QPolygonF &outline)
{
    QPainterPath path;
    const double distance = 8;
    for(const int slope : {-1, 1})
    {
        const QTransform turned(1, 1, slope, -slope, 0, 0); // the lines are parallel to its y axis
        const QPolygonF shape = turned.map(outline);
        const QRectF box = shape.boundingRect();
        for(double x = std::ceil(box.left() / distance) * distance; x < box.right(); x += distance)
        {
            QList<double> ends;
            for(int i = 0; i < shape.size(); i++)
            {
                const QPointF a = shape[i], b = shape[(i + 1) % shape.size()];
                if((a.x() < x) != (b.x() < x))
                    ends.append(a.y() + (b.y() - a.y()) * (x - a.x()) / (b.x() - a.x()));
            }
            std::sort(ends.begin(), ends.end());
            for(int i = 0; i + 1 < ends.size(); i += 2)
            {
                path.moveTo(turned.inverted().map(QPointF(x, ends[i])));
                path.lineTo(turned.inverted().map(QPointF(x, ends[i + 1])));
            }
        }
    }
    return path;
}

void sectionDrawer::drawMistakes()
{
    for(const mistake &m : findMistakes(d.shown))
        shapes.addLine(hatching(t.map(m.outline)), 1, c.mistake);
}

void sectionDrawer::drawSymmetry()
{
    if(d.shown.symmetricX)
        shapes.addLine(straight({0, t.dy()}, {d.size.width(), t.dy()}), 1, c.reference, Qt::DashDotLine);
    if(d.shown.symmetricY)
        shapes.addLine(straight({t.dx(), 0}, {t.dx(), d.size.height()}), 1, c.reference, Qt::DashDotLine);
}

void sectionDrawer::drawCentre()
{
    const areaValues v = d.shown.values();
    if(!(v.A > 0))
        return;
    const QPointF S = t.map(v.c);
    const QRectF bounds = t.mapRect(d.shown.bounds());
    const double l = qMax(bounds.width(), bounds.height()) / 2 + 35;
    const auto drawAxis = [&](const QPointF &along, const QString &name, const QColor &color, Qt::PenStyle style = Qt::SolidLine)
    {
        shapes.addArrow(S - l * along, S + l * along, 1, color, arrowHead, style);
        label(S + (l + 10) * along, name, color, 0);
    };
    if(isRotated(v))
    {
        const double a = qDegreesToRadians(principal(v).angle);
        drawAxis(QPointF(std::cos(a), -std::sin(a)), "1", c.reference, Qt::DashLine); // y goes down on the screen
        drawAxis(QPointF(-std::sin(a), -std::cos(a)), "2", c.reference, Qt::DashLine);
    }
    drawAxis(QPointF(1, 0), "x", drawing::axisColor(0));
    drawAxis(QPointF(0, -1), "y", drawing::axisColor(1));
    dot(S, 5, c.ink, c.background);
    label(S + QPointF(13, -12), "S", c.ink, 0);
}

// Not always the centre, it is the same for parts inside of each other
QPointF sectionDrawer::numberPosition(const part &q, const piece &shape) const
{
    if(q.type() == part::Rectangle)
    {
        const rectangleSteps r(q);
        const double margin = 18 / t.m11();
        return t.map(r.corner + qMin(margin, r.b / 2) * r.u + (r.h - qMin(margin, r.h / 2)) * r.v);
    }
    if(q.type() == part::Circle)
    {
        const double r = length(q.points()[1] - q.points()[0]) / 2;
        return t.map(q.points()[0] + QPointF(-r, r));
    }
    return t.map(shape.values.c);
}

void sectionDrawer::drawNumbers(const image &m)
{
    const QList<piece> pieces = m.shape.pieces();
    if(d.triangles && m.shape.type() == part::Polygon)
        for(int k = 0; k < pieces.size(); k++)
            label(numberPosition(m.shape, pieces[k]), m.number() + "." + QString::number(k + 1), lineColor(m), 3);
    else if(!pieces.isEmpty()) // it is while a triangle is dragged flat. The centre of a polygon can be outside of it
        label(numberPosition(m.shape, *std::max_element(pieces.begin(), pieces.end(), [](const piece &a, const piece &b)
                                                        { return a.values.A < b.values.A; })),
              m.number(), lineColor(m), 3);
}

QList<shape> sectionDrawer::draw()
{
    drawMirroredSide();
    for(const int i : d.selection)
        shapes.addLine(t.map(d.shown.parts[i].path()), 10, faded(c.selection, 90));
    drawAreas();
    drawHoles();
    drawMistakes();
    drawSymmetry();
    drawCentre();
    for(const image &m : images)
    {
        if(m.primes > 0)
            continue;
        for(const QPointF &h : handlePositions(m.shape, t))
            dot(h, 4, c.background, lineColor(m));
        drawNumbers(m);
    }
    if(d.hovered >= 0)
        shapes.addFill(t.map(d.shown.parts[d.hovered].path()), faded(c.ink, 40));
    for(const sectionDrawing::line &l : d.dashed)
        shapes.addLine(l.path, lineWidth, l.color, Qt::DashLine);
    for(const sectionDrawing::handle &h : d.corners)
        dot(h.place, 4, c.background, h.color);
    return shapes.take();
}

QList<shape> drawSection(const sectionDrawing &d)
{
    return sectionDrawer(d).draw();
}
