// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "drawing.h"

#include <cmath>

#include "abstractcolintooltip.h"

QColor faded(QColor color, int alpha)
{
    color.setAlpha(alpha);
    return color;
}

QColor paleColor(const QColor &color, const QColor &base)
{
    const auto mix = [](int a, int b)
    { return (a + 3 * b) / 4; };
    return QColor(mix(color.red(), base.red()), mix(color.green(), base.green()), mix(color.blue(), base.blue()));
}

QPen haloPen(const QColor &selection, double width)
{
    return QPen(faded(selection, 90), width, Qt::SolidLine, Qt::FlatCap, Qt::RoundJoin); // round ends of long lines are slow
}

QColor drawing::axisColor(int direction)
{
    static const QColor colors[] = {QColor(47, 158, 91), QColor(43, 111, 232), QColor(224, 72, 62)};
    return colors[direction];
}

static void drawLines(QPainter *p, const QPointF &origin, const QRect &rect, double distance, const QColor &color)
{
    p->setPen(color);
    for(double x = std::fmod(origin.x(), distance); x < rect.right(); x += distance)
        p->drawLine(QLineF(x, rect.top(), x, rect.bottom()));
    for(double y = std::fmod(origin.y(), distance); y < rect.bottom(); y += distance)
        p->drawLine(QLineF(rect.left(), y, rect.right(), y));
}

static int cellExponent(double zoom)
{
    const double smallest = 20; // pixels
    return int(std::ceil(std::log10(smallest / zoom)));
}

double drawing::cell(double zoom)
{
    return std::pow(10., cellExponent(zoom));
}

void drawing::drawGrid(QPainter *p, const QTransform &t, const QRect &rect, const QColor &background, const QColor &color)
{
    p->fillRect(rect, background);
    drawLines(p, QPointF(t.dx(), t.dy()), rect, cell(t.m11()) * t.m11(), color);
}

void drawing::drawAxes(QPainter *p, const QTransform &t, bool upwards)
{
    p->save();
    p->translate(t.dx(), t.dy());
    for(int direction = 0; direction < 2; direction++)
    {
        p->setPen(axisColor(direction));
        p->setBrush(axisColor(direction));
        p->drawLine(-10, 0, 40, 0);
        p->drawPolygon(QPolygon({QPoint(40, -3), QPoint(40, 3), QPoint(48, 0)}));
        p->rotate(upwards ? -90 : 90);
    }
    p->restore();
}

// 10^exponent meters
static QString lengthText(int exponent)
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

void drawing::drawScale(QPainter *p, double zoom, const QColor &ink)
{
    const int x = 10;
    const int w = qRound(cell(zoom) * zoom);
    const QPoint bracket[] = {QPoint(x, 12), QPoint(x, 18), QPoint(x + w, 18), QPoint(x + w, 12)};
    p->setRenderHint(QPainter::Antialiasing, false);
    p->setPen(QPen(ink, 2, Qt::SolidLine, Qt::FlatCap, Qt::MiterJoin));
    p->setBrush(Qt::NoBrush);
    p->drawPolyline(bracket, 4);
    p->drawText(QRect(x + w + 8, 5, 100, 20), Qt::AlignLeft | Qt::AlignVCenter | Qt::TextDontClip, lengthText(cellExponent(zoom)));
}

// in a box like the tooltips
static void drawCoordinate(QPainter *p, const QString &text, QPoint pos, bool above, const QPalette &palette)
{
    const QSize size = p->fontMetrics().size(Qt::TextSingleLine, text) + QSize(12, 4);
    if(above)
        pos.ry() -= size.height();
    const QRect box(pos, size);
    abstractColinToolTip::drawPanel(p, box, palette);
    p->setPen(palette.color(QPalette::WindowText));
    p->drawText(box, Qt::AlignCenter, text);
}

void drawing::drawCursor(QPainter *p, const QRect &rect, const QPointF &mouse, const QString &x, const QString &y, const QColor &ink, const QPalette &palette)
{
    p->setPen(ink);
    p->setBrush(Qt::NoBrush);
    p->setRenderHint(QPainter::Antialiasing, false);
    p->drawLine(0, mouse.y(), rect.width(), mouse.y());
    p->drawLine(mouse.x(), 0, mouse.x(), rect.height());
    p->drawRect(mouse.x() - 3, mouse.y() - 3, 6, 6);
    drawCoordinate(p, y, QPoint(4, mouse.y() - 4), true, palette);
    drawCoordinate(p, x, QPoint(mouse.x() + 4, 4), false, palette);
}

void drawing::drawArrow(QPainter *p, const QPointF &from, const QPointF &to, double head)
{
    if(from == to)
        return;
    const QPointF d = (to - from) / QLineF(from, to).length();
    p->drawLine(from, to - d * head);
    drawHead(p, to, d, head);
}

void drawing::drawHead(QPainter *p, const QPointF &tip, const QPointF &direction, double length)
{
    const QPointF base = tip - direction * length, side = QPointF(-direction.y(), direction.x()) * length * 0.35;
    QPen pen = p->pen();
    pen.setStyle(Qt::SolidLine); // also of a dashed line
    p->setPen(pen);
    p->setBrush(pen.color());
    p->drawPolygon(QPolygonF({tip, base + side, base - side}));
}

void drawing::drawLabelBox(QPainter *p, const QRectF &box, const QColor &background, double frameRadius)
{
    const QPen pen = p->pen();
    p->setPen(frameRadius > 0 ? QPen(faded(pen.color(), 110), 1) : Qt::NoPen);
    p->setBrush(faded(background, 210));
    p->drawRoundedRect(box, frameRadius, frameRadius);
    p->setPen(pen);
}

void drawing::drawPaper(QPainter *p, const QPoint &origin, const QRect &rect, const QColor &color)
{
    drawLines(p, origin, rect, 20, faded(color, 30));
}

void drawing::drawFrame(QPainter *p, const QPointF &from, const QPointF &to, const Qt::PenStyle &outline)
{
    QLinearGradient gradient(from, to);
    gradient.setColorAt(0, QColor(255, 138, 0, 100));
    gradient.setColorAt(1, QColor(120, 52, 75, 100));
    p->setPen(QPen(QColor(255, 138, 0), 1, outline));
    p->setBrush(gradient);
    p->drawRect(QRectF(from, to));
}
