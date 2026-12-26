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

#include "calculationpaper.h"

#include <QPainter>
#include <QtMath>
#include <cmath>

#include "gridlines.h"
#include "sectionpainter.h"

// the same as in Colin
QFont calculationPaper::font(double size)
{
    QFont f;
    f.setFamilies({"STIX Two Text", "STIX", "Cambria", "Times New Roman", "DejaVu Serif"});
    f.setStyleHint(QFont::Serif);
    f.setPointSizeF(size);
    return f;
}

QString calculationPaper::styleSheet(const colors &c, const QFont &font)
{
    return QString("a { text-decoration: none; color: %1; } .arrow { color: %2; } p { line-height: 105%; margin: 6px 0px; }"
                   "h2 { font-size: %3pt; margin-top: 26px; margin-bottom: 6px; } h3 { font-size: %4pt; margin-top: 14px; margin-bottom: 4px; }")
        .arg(c.ink.name(), gridLines::axisColor(1).name())
        .arg(font.pointSizeF() * 1.4)
        .arg(font.pointSizeF());
}

namespace
{
    class sketch
    {
    public:
        sketch(QPainter *p, const part &shape, const piece &q, const colors &c);
        void draw();

    private:
        void name(const QPointF &po, const QString &text); // po is the centre, in pixels
        void size(const QPointF &from, const QPointF &to, const QString &text);
        void ray(const QPointF &from, const QPointF &to, const QString &text, const QPen &pen);
        void arc(const QPointF &centre, double r, double from, double to, const QString &text);

        QPainter *p;
        const part &shape;
        const piece &q;
        const colors &c;
        QTransform t; // from the section to pixels
    };
} // namespace

sketch::sketch(QPainter *p, const part &shape, const piece &q, const colors &c) :
    p(p), shape(shape), q(q), c(c)
{
    const QRectF bounds = shape.bounds();
    const double margin = 30, zoom = qMin((sketchSize.width() - 2 * margin) / bounds.width(), (sketchSize.height() - 2 * margin) / bounds.height());
    // on the left, y goes up
    t = QTransform(zoom, 0, 0, -zoom, margin - zoom * bounds.left(), sketchSize.height() / 2. + zoom * bounds.center().y());
}

void sketch::name(const QPointF &po, const QString &text)
{
    QRectF box(0, 0, 40, 24);
    box.moveCenter(po);
    p->drawText(box, Qt::AlignCenter, text);
}

// beside the line, on its left
void sketch::size(const QPointF &from, const QPointF &to, const QString &text)
{
    const QPointF d = (to - from) / length(to - from), side(d.y(), -d.x()), tick = (d + side) * 4;
    p->setPen(c.ink);
    const QPointF a = from + 10 * side, b = to + 10 * side;
    p->drawLine(a, b);
    p->drawLine(a - tick, a + tick);
    p->drawLine(b - tick, b + tick);
    name((a + b) / 2 + 11 * side, text);
}

void sketch::ray(const QPointF &from, const QPointF &to, const QString &text, const QPen &pen)
{
    p->setPen(pen);
    drawArrow(p, from, to);
    name(to + 9 * (to - from) / length(to - from), text);
}

void sketch::arc(const QPointF &centre, double r, double from, double to, const QString &text)
{
    p->setPen(c.ink);
    p->setBrush(Qt::NoBrush);
    p->drawArc(QRectF(centre - QPointF(r, r), QSizeF(2 * r, 2 * r)), qRound(16 * from), qRound(16 * (to - from)));
    const QPointF d = polar(r + 10, (from + to) / 2);
    name(centre + QPointF(d.x(), -d.y()), text);
}

void sketch::draw()
{
    QColor fill = c.area(0);
    fill.setAlpha(shape.type() == part::Polygon ? 25 : 70);
    p->setPen(QPen(c.ink, shape.type() == part::Polygon ? 0.7 : 1.5));
    p->setBrush(fill);
    p->drawPath(t.map(shape.path()));

    const QPointF first = t.map(shape.points()[0]), centre = t.map(q.values.c);
    switch(shape.type())
    {
    case part::Rectangle:
    {
        const rectangleSteps r(shape);
        const QPointF corner = t.map(r.corner), u = t.map(r.corner + r.b * r.u), v = t.map(r.corner + r.h * r.v);
        size(u, corner, "b");
        size(corner, v, "h");
        for(int i = 0; i < 2; i++)
        {
            const QPointF d = shape.points()[i] - q.values.c; // beside the lines of b and h
            const QPointF side = std::copysign(14, QPointF::dotProduct(d, r.u)) * r.u + std::copysign(14, QPointF::dotProduct(d, r.v)) * r.v;
            name(t.map(shape.points()[i]) + QPointF(side.x(), -side.y()), QString::number(i + 1));
        }
        if(shape.rotation() != 0)
        {
            p->setPen(QPen(c.ink, 1, Qt::DashLine));
            p->drawLine(corner, corner + QPointF(60, 0));
            arc(corner, 45, 0, shape.rotation(), "φ");
        }
        break;
    }
    case part::Circle:
        ray(first, first + QPointF(t.m11() * length(shape.points()[1] - shape.points()[0]), 0), "r", QPen(c.ink, 1));
        name(first + QPointF(-12, 0), "M");
        break;
    case part::Sector:
    {
        const sectorSteps r(shape);
        const double from = r.phi - qRadiansToDegrees(r.alpha);
        size(t.map(shape.points()[1]), first, "r");
        if(!isQuarterCircle(shape))
        {
            ray(first, t.map(shape.points()[0] + polar(1.12 * r.r, r.phi)), "u", QPen(c.reference, 1, Qt::DashLine));
            arc(first, 0.4 * r.r * t.m11(), from, r.phi, "α");
        }
        p->setPen(c.ink);
        name(first - (centre - first) / length(centre - first) * 16, "M");
        break;
    }
    case part::Polygon:
        fill.setAlpha(110);
        p->setPen(QPen(c.ink, 1.5));
        p->setBrush(fill);
        p->drawPolygon(t.map(QPolygonF(q.points)));
        for(int i = 0; i < 3; i++)
        {
            const QPointF corner = t.map(q.points[i]);
            name(corner + 11 * (corner - centre) / length(corner - centre), QString::number(i + 1));
        }
        break;
    }
    if(shape.type() != part::Circle) // the radius is there
    {
        ray(centre, centre + QPointF(28, 0), "x", QPen(gridLines::axisColor(0), 1.5));
        ray(centre, centre - QPointF(0, 28), "y", QPen(gridLines::axisColor(1), 1.5));
    }
    p->setPen(Qt::NoPen);
    p->setBrush(c.ink);
    p->drawEllipse(centre, 2.5, 2.5);
}

void calculationPaper::addSketches(QTextDocument *text, const section &s, const colors &c, int shown)
{
    const int scale = 3; // more pixels than on the screen, for printing
    for(int i = 0; i < s.parts.size(); i++)
    {
        if(shown >= 0 && i != shown)
            continue;
        const QList<piece> pieces = s.parts[i].pieces();
        for(int k = 0; k < pieces.size(); k++)
        {
            QImage picture(sketchSize * scale, QImage::Format_ARGB32_Premultiplied);
            picture.fill(Qt::transparent);
            QPainter p(&picture);
            p.setRenderHint(QPainter::Antialiasing);
            p.scale(scale, scale);
            QFont f = font(11);
            f.setPixelSize(15);
            f.setItalic(true);
            p.setFont(f);
            sketch(&p, s.parts[i], pieces[k], c).draw();
            p.end();
            text->addResource(QTextDocument::ImageResource, QUrl(sketchName(i, k)), picture);
        }
    }
}
