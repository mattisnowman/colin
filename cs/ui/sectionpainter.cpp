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

#include "sectionpainter.h"

#include <QTextDocument>
#include <QtMath>
#include <algorithm>
#include <cmath>

#include "coverage.h"
#include "gridlines.h"
#include "report.h"

// all sizes in pixels
static const double lineWidth = 1.5;
static const double handleRadius = 4;
static const int resultsWidth = 170;

static QColor faded(QColor color, int alpha)
{
    color.setAlpha(alpha);
    return color;
}

void drawArrow(QPainter *p, const QPointF &from, const QPointF &to)
{
    const double head = 11;
    const QPointF d = (to - from) / length(to - from);
    const QPointF base = to - d * head, side = QPointF(-d.y(), d.x()) * head * 0.35;
    p->drawLine(from, base);
    p->setPen(QPen(p->pen().color(), lineWidth));
    p->setBrush(p->pen().color());
    p->drawPolygon(QPolygonF({to, base + side, base - side}));
}

// In the color of the pen, po is the centre
static void drawLabel(QPainter *p, const QPointF &po, const QString &text, const colors &c, double frameRadius)
{
    QRectF box = p->boundingRect(QRectF(), Qt::AlignCenter, text).adjusted(-3, 0, 3, 0);
    box.setWidth(qMax(box.width(), box.height()));
    box.moveCenter(po);
    const QPen pen = p->pen();
    p->setPen(frameRadius > 0 ? QPen(faded(pen.color(), 110), 1) : Qt::NoPen);
    p->setBrush(faded(c.background, 210));
    p->drawRoundedRect(box, frameRadius, frameRadius);
    p->setPen(pen);
    p->drawText(box, Qt::AlignCenter, text);
}

// Not always the centre, it is the same for parts inside of each other
static QPointF numberPosition(const part &q, const piece &shape, const QTransform &t)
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

void drawHandle(QPainter *p, const QPointF &po, const colors &c)
{
    p->setBrush(c.background);
    p->drawEllipse(po, handleRadius, handleRadius);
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

// Where the number of areas is not the number of holes: areas go around once forwards, holes backwards
static QPainterPath material(const section &s, const QTransform &t)
{
    QPainterPath all;
    all.setFillRule(Qt::WindingFill);
    for(const part &q : s.parts)
    {
        const QPainterPath path = t.map(q.path());
        const QPolygonF outline = path.toFillPolygon();
        double turn = 0;
        for(int i = 1; i < outline.size(); i++)
            turn += outline[i - 1].x() * outline[i].y() - outline[i].x() * outline[i - 1].y();
        all.addPath((turn > 0) == q.isHole() ? path.toReversed() : path);
    }
    return all;
}

// the smaller ones cover it
static void drawArea(QPainter *p, const QTransform &t, const part &q, const QList<part> &smaller,
                     const QColor &fill, const QColor &outline, bool triangles)
{
    const QPainterPath path = t.map(q.path());
    p->save();
    p->setClipPath(path, Qt::IntersectClip);
    for(const part &other : smaller)
        if(other.bounds().intersects(q.bounds()))
        {
            QPainterPath outside = t.map(other.path());
            outside.addRect(path.boundingRect() | outside.boundingRect());
            p->setClipPath(outside, Qt::IntersectClip);
        }

    p->fillPath(path, fill);
    p->setBrush(Qt::NoBrush);
    if(triangles && q.type() == part::Polygon)
    {
        p->setPen(QPen(outline, 1, Qt::DashLine));
        for(const piece &triangle : q.pieces())
            p->drawPolygon(t.map(QPolygonF(triangle.points)));
    }
    p->setPen(QPen(outline, 2 * lineWidth, Qt::SolidLine, Qt::FlatCap, Qt::MiterJoin)); // only the half inside is seen
    p->drawPath(path);
    p->restore();
}

static void drawNumbers(QPainter *p, const QTransform &t, const part &q, const QString &number, const colors &c, bool triangles)
{
    const QList<piece> pieces = q.pieces();
    if(triangles && q.type() == part::Polygon)
        for(int k = 0; k < pieces.size(); k++)
            drawLabel(p, numberPosition(q, pieces[k], t), number + "." + QString::number(k + 1), c, 3);
    else // the centre of a polygon can be outside of it
        drawLabel(p, numberPosition(q, *std::max_element(pieces.begin(), pieces.end(), [](const piece &a, const piece &b)
                                                         { return a.values.A < b.values.A; }),
                                    t),
                  number, c, 3);
}

static void drawCentre(QPainter *p, const QTransform &t, const section &s, const colors &c)
{
    const areaValues v = s.values();
    if(!(v.A > 0))
        return;
    const QPointF S = t.map(v.c);
    const QRectF bounds = t.mapRect(s.bounds());
    const double l = qMax(bounds.width(), bounds.height()) / 2 + 35;
    const auto drawAxis = [&](const QPointF &d, const QString &name, const QPen &pen)
    {
        p->setPen(pen);
        drawArrow(p, S - l * d, S + l * d);
        drawLabel(p, S + (l + 10) * d, name, c, 0);
    };
    if(isRotated(v))
    {
        const double a = qDegreesToRadians(principal(v).angle);
        const QPen pen(c.reference, 1, Qt::DashLine);
        drawAxis(QPointF(std::cos(a), -std::sin(a)), "1", pen); // y goes down on the screen
        drawAxis(QPointF(-std::sin(a), -std::cos(a)), "2", pen);
    }
    drawAxis(QPointF(1, 0), "x", QPen(gridLines::axisColor(0), 1));
    drawAxis(QPointF(0, -1), "y", QPen(gridLines::axisColor(1), 1));

    p->setPen(QPen(c.background, lineWidth));
    p->setBrush(c.ink);
    p->drawEllipse(S, 5, 5);
    p->setPen(c.ink);
    drawLabel(p, S + QPointF(13, -12), "S", c, 0);
}

void drawSection(QPainter *p, const QTransform &t, const section &s, const colors &c, const QList<int> &selection, bool triangles)
{
    p->setRenderHint(QPainter::Antialiasing);
    const auto lineColor = [&](const image &m)
    { return m.primes > 0 ? faded(c.reference, 130) : selection.contains(m.original) ? c.selection
                                                  : m.shape.isHole()                 ? c.ink
                                                                                     : c.area(m.original); };
    const QList<image> images = s.images();
    QList<image> areas;
    for(const image &m : images)
        if(!m.shape.isHole())
            areas.append(m);
    std::sort(areas.begin(), areas.end(), [](const image &a, const image &b)
              { return a.shape.area() < b.shape.area(); });
    p->save();
    p->setClipPath(material(s.whole(), t));
    QList<part> smaller;
    for(const image &m : areas)
    {
        drawArea(p, t, m.shape, smaller, m.primes > 0 ? faded(c.reference, 25) : faded(c.area(m.original), 70), lineColor(m), triangles && m.primes == 0);
        smaller.append(m.shape);
    }
    p->restore();
    for(const image &m : images)
        if(m.shape.isHole())
        {
            p->setPen(QPen(lineColor(m), lineWidth));
            p->setBrush(Qt::NoBrush);
            p->drawPath(t.map(m.shape.path()));
        }

    p->setPen(Qt::NoPen);
    p->setBrush(QBrush(c.mistake, Qt::DiagCrossPattern));
    for(const mistake &m : findMistakes(s))
        p->drawPolygon(t.map(m.outline));

    const QRectF view = p->window();
    p->setPen(QPen(c.reference, 1, Qt::DashDotLine));
    if(s.symmetricX)
        p->drawLine(QPointF(view.left(), t.dy()), QPointF(view.right(), t.dy()));
    if(s.symmetricY)
        p->drawLine(QPointF(t.dx(), view.top()), QPointF(t.dx(), view.bottom()));

    drawCentre(p, t, s, c);
    for(const image &m : images)
    {
        if(m.primes > 0)
            continue;
        p->setPen(QPen(lineColor(m), lineWidth));
        for(const QPointF &h : handlePositions(m.shape, t))
            drawHandle(p, h, c);
        p->setPen(lineColor(m));
        drawNumbers(p, t, m.shape, m.number(), c, triangles);
    }
}

void drawResults(QPainter *p, const QSize &size, const section &s, const unit &u, const colors &c)
{
    const QStringList mistakes = describeMistakes(s);
    QFont font = p->font();
    font.setPixelSize(12); // to fit into the width, the browser has a larger font
    QTextDocument text;
    text.setDefaultFont(font);
    text.setDefaultStyleSheet("body { color: " + c.ink.name() + "; } p { color: " + c.mistake.name() + "; }");
    text.setHtml("<body>" + mainResults(s, u) + (mistakes.isEmpty() ? "" : "<p>" + mistakes.join("<br>") + "</p>") + "</body>");
    text.setTextWidth(resultsWidth);
    p->save();
    p->translate(size.width() - resultsWidth - 5, 5);
    p->setPen(Qt::NoPen);
    p->setBrush(faded(c.background, 210));
    p->drawRoundedRect(QRectF(QPointF(), text.size()), 4, 4);
    text.drawContents(p);
    p->restore();
}

QTransform fit(const QRectF &rect, const QSize &widget)
{
    const QSize size(widget.width() - (widget.width() > 3 * resultsWidth ? resultsWidth : 0), widget.height());
    const double margin = qMin(70., qMin(size.width(), size.height()) / 5.); // for the axes
    const double zoom = qMin(qMax(size.width() - 2 * margin, 50.) / rect.width(),
                             qMax(size.height() - 2 * margin, 50.) / rect.height());
    return QTransform(zoom, 0, 0, -zoom,
                      size.width() / 2. - zoom * rect.center().x(),
                      size.height() / 2. + zoom * rect.center().y());
}
