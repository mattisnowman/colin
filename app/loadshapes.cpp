// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "loadshapes.h"

#include <QLineF>
#include <QtMath>

const double blockWidth = 11; // of the arrow of a load in pixels
const double blockHead = 10.5;

void addParabola(QPainterPath *path, const QPointF &middle, const QPointF &end)
{
    path->quadTo(middle * 2 - (path->currentPosition() + end) / 2, end);
}

double arcAngle(double length)
{
    return qBound(-fullArc, qRadiansToDegrees(length / momentRadius), fullArc);
}

// The corners start and end in the distance size, one that is there twice stays sharp.
// place bends the lines, then they are cut into pieces that are not longer than longest
static QPainterPath rounded(const QPolygonF &line, double size, const auto &place, double longest)
{
    QPointF at = line.first();
    QPainterPath path(place(at));
    const auto lineTo = [&](const QPointF &to)
    {
        const int parts = qCeil(QLineF(at, to).length() / longest);
        if(parts <= 1)
            path.lineTo(place(to));
        for(int i = 1; i <= parts && parts > 1; i++)
            addParabola(&path, place(at + (to - at) * (i - 0.5) / parts), place(at + (to - at) * i / parts));
        at = to;
    };
    for(int i = 1; i < line.size() - 1; i++)
    {
        const QPointF corner = line[i];
        if(corner == line[i + 1])
        {
            lineTo(corner);
            i++;
            continue;
        }
        const auto towards = [&](const QPointF &p)
        {
            const double length = QLineF(corner, p).length();
            return length > 0 ? corner + (p - corner) * qMin(0.5, size / length) : corner;
        };
        lineTo(towards(line[i - 1]));
        const QPointF end = towards(line[i + 1]);
        addParabola(&path, place((at + end) / 4 + corner / 2), place(end));
        at = end;
    }
    lineTo(line.last());
    return path;
}

static QPainterPath rounded(const QPolygonF &line, double size)
{
    return rounded(line, size, [](const QPointF &p)
                   { return p; }, qInf());
}

// from (0, 0) to (length, 0). The tail can have a notch for the tip of an arrow
static QPolygonF blockArrow(double length, bool hasNotch = false)
{
    const double head = qMin(blockHead, length * 0.6),
                 side = blockWidth / 2,
                 wing = side * (1 + 0.9 * head / blockHead),
                 neck = length - head,
                 notch = hasNotch ? side * head / wing : 0;
    return {{notch, 0}, {0, side}, {neck, side}, {neck, side}, {neck, wing}, {length, 0}, {neck, -wing}, {neck, -side}, {neck, -side}, {0, -side}, {notch, 0}};
}

// The same along a part of a circle around the origin, the angles are in degrees and
// counter-clockwise. The notch shows that it should be longer
static QPainterPath blockArcArrow(double start, double span)
{
    const auto bent = [&](const QPointF &p)
    {
        const double angle = qDegreesToRadians(start) + (span > 0 ? 1 : -1) * p.x() / momentRadius;
        return QPointF(cos(angle), -sin(angle)) * (momentRadius + p.y());
    };
    return rounded(blockArrow(qDegreesToRadians(fabs(span)) * momentRadius + blockHead, fabs(span) >= fullArc), 2, bent, 10);
}

QPainterPath blockArrows(const Load &l, double angle, double scale)
{
    const QLineF P(QPointF(), QPointF(l.Px(), l.Pz()) * scale);
    if(l.typ() == Load::nodeLoad)
    {
        const double gap = 7, length = qMax(P.length() - gap, P.length() / 2); // the node does not cover the head
        return QTransform::fromTranslate(-P.dx(), -P.dy()).rotate(-P.angle()).map(rounded(blockArrow(length), 2));
    }
    const double arc = arcAngle(l.M() * scale);
    if(!l.isOnBeam())
        return blockArcArrow(90 - arc / 2, arc);

    QTransform t = QTransform().rotate(angle).translate(l.isLeft() ? 5 : -5, 0);
    QPainterPath arrows;
    if(l.has(Load::Phi))
    {
        const double gap = 12;
        arrows = blockArcArrow(-arc / 2, arc).translated(-momentRadius - gap, 0);
        arrows.addPath(blockArcArrow(180 + arc / 2, -arc).translated(momentRadius + gap, 0));
        return t.map(arrows);
    }
    // the second one is the first one turned around
    arrows = rounded(blockArrow(P.length()), 2).translated(-P.length() / 2, 13);
    arrows.addPath(QTransform().rotate(180).map(arrows));
    return t.rotate(-P.angle()).map(arrows);
}

// The axes of the arrows are the beam and the load, only the heads are straight as long as there is room
lineLoadShape::lineLoadShape(QPolygonF shape)
{
    double first = QLineF(shape[0], shape[1]).length(), last = QLineF(shape[3], shape[2]).length();
    const double max = qMax(first, last);
    if(max == 0)
        return;
    const QPointF beam = shape[3] - shape[0],
                  d = (first > last ? shape[0] - shape[1] : shape[3] - shape[2]) / max, normal(d.y(), -d.x());
    const double along = QPointF::dotProduct(beam, d), across = fabs(QPointF::dotProduct(beam, normal));

    // a load along its beam has no room side by side, its arrows follow each other
    const bool inLine = across <= fabs(along) * 0.1;
    const bool sloped = fabs(along) > across * 0.1;
    // the load points to the next arrow, or the next one is bigger
    if(sloped ? along < 0 : first > last)
    {
        std::reverse(shape.begin(), shape.end());
        std::swap(first, last);
    }
    const auto length = [&](double xi)
    { return first * (1 - xi) + last * xi; };

    const int count = qBound(5., inLine ? fabs(along) / (max * 1.4) : across / (max / 3), 15.); // more are too thin on a flat load
    const QPointF base = shape[3] - shape[0],
                  side = inLine ? normal * fabs(along) / count * 0.15 : base / count / 2; // from the middle of an arrow to the edge of its body
    const double width = 2 * fabs(QPointF::dotProduct(side, normal)),
                 maxHead = width * 0.8,
                 round = width * 0.16;

    QPolygonF outline({shape[0]});
    QLineF edge; // of the head before
    for(int i = 0; i < count; i++)
    {
        const double xi = (i + 0.5) / count,
                     head = qMin(maxHead, qMin(length(xi - 0.5 / count), length(xi + 0.5 / count)) * 0.6),
                     size = head / maxHead,
                     wing = 1 + 0.8 * size,                                        // the edge of the head, 1 is the one of the body
            inFront = i == 0 ? length(xi) : qMin(length(xi), fabs(along) / count), // up to the arrow before
            left = inLine ? inFront : qMax(head, length(xi - 0.5 / count)),
                     right = inLine ? inFront : qMax(head, length(xi + 0.5 / count));
        const QPointF tip = shape[0] + base * xi,
                      bodySide = inLine ? side * size : side,
                      headSide = bodySide - d * qBound(-0.4 * head, QPointF::dotProduct(bodySide, d), 0.4 * head);
        const auto body = [&](double x, double y)
        { return tip + bodySide * x - d * y; };
        const auto atHead = [&](double x)
        { return tip + headSide * x - d * head; };

        const QPointF leftNeck = atHead(-1), leftWing = atHead(-wing), rightNeck = atHead(1), rightWing = atHead(wing);
        QPolygonF line({body(-1, left) * 0.5 + leftNeck * 0.5, body(-1, left), body(1, right), rightNeck, rightNeck, rightWing, tip});
        if(i == 0 || inLine)
            line << leftWing << leftNeck << leftNeck << line.first();
        else
        {
            line.first() = body(-1, qMax(head, left - round)); // the rest is covered by the arrow before
            QPointF covered = tip;
            QLineF(tip, leftWing).intersects(edge, &covered);
            line << covered;
        }
        lines.addPath(rounded(line, round));
        edge = QLineF(tip, rightWing);

        if(i == 0)
            outline << tip + (leftWing - tip) / wing << leftWing << leftNeck << leftNeck << shape[1];
        if(i == count - 1)
            outline << shape[2] << rightNeck << rightNeck << rightWing << tip + (rightWing - tip) / wing << shape[3] << shape[0];
    }
    area = inLine ? lines : rounded(outline, round);
}
