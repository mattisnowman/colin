/***********************************************************
 * Colin
 *
 * Copyright (C) 2011 Matthias Rauter (matthias@rauter.it)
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

#include "resultpixmap.h"

#include <algorithm>
#include <functional>
#include <QPainter>
#include <QWidget>

#include "structpainter.h"
#include "unitsettings.h"
#include "viewportsettings.h"

const int border = 10;
const int drawingSize = 200; // with a table to the right
const double penWidth = 1.5;
const double headLength = 9;
const QChar phi(0x03C6), degree(0x00B0);

static double validAngle(double angle)
{
    if(angle > 2 * M_PI)
    {
        angle -= 2 * M_PI;
    }
    else if(angle < 0)
    {
        angle += 2 * M_PI;
    }
    return angle;
}

static QColor color(const Colin::Color &c)
{
    return viewPortSettings::instance().color(c);
}

// only a value that is not written as 0 gets an arrow
static bool hasArrow(const double &value)
{
    return unitSettings::instance().text(value) != "0";
}

// the length of the arrow of a force, it always fits into the drawing
static double arrowLength(const wgv_tw *tw, const double &P)
{
    return qBound(12., 48 * tw->scaleResults() * fabs(P) / tw->pMax(), 48.);
}

// an arrow from start to start + d, or the other way round if it is not forward
static void drawForce(QPainter *p, const QPointF &start, const QPointF &d, const bool &forward)
{
    structPainter::drawArrow(p, forward ? start : start + d, forward ? start + d : start, headLength);
}

// an arc around a center, the middle is at this angle in degrees
static void drawMoment(QPainter *p, const wgv_tw *tw, const QPointF &center, const double &radius, const double &middle, const double &M)
{
    const double angle = qBound(-150., 150 * tw->scaleResults() * M / tw->mMax(), 150.);
    structPainter::drawArcArrow(p, center, radius, middle - angle / 2, angle, headLength);
}

// the forces at a cut, N and Q start at these positions on the x axis
static void drawForces(QPainter *p, const wgv_tw *tw, const double &N, const double &Q, const double &M,
                       const double &NStart, const double &QStart, const double &MCenter, const double &MRad)
{
    if(hasArrow(N * PPREFIX))
    {
        p->setPen(structPainter::roundPen(color(Colin::C_Np), penWidth));
        drawForce(p, QPointF(NStart, 0), QPointF(arrowLength(tw, N), 0), N > 0);
    }
    if(hasArrow(Q * PPREFIX))
    {
        const double length = arrowLength(tw, Q);
        p->setPen(structPainter::roundPen(color(Colin::C_Qp), penWidth));
        drawForce(p, QPointF(QStart, -length / 2), QPointF(0, length), Q > 0);
    }
    if(hasArrow(M * MPREFIX))
    {
        p->setPen(structPainter::roundPen(color(Colin::C_Mp), penWidth));
        drawMoment(p, tw, QPointF(MCenter, 0), MRad, 0, M);
    }
}

static int columnWidth(const QFontMetrics &fm)
{
    return fm.horizontalAdvance("-00000.000") + 8;
}

// a row of the table with its name and three cells, the next one is written below
static void writeRow(QPainter *p, const QStringList &cells, const QList<QColor> &colors)
{
    const int w = columnWidth(p->fontMetrics()), h = p->fontMetrics().height();
    p->drawText(QRect(0, 0, w / 3, h), Qt::AlignLeft | Qt::AlignVCenter, cells.first());
    p->save();
    for(int i = 0; i < 3; i++)
    {
        p->setPen(colors.at(i));
        p->drawText(QRect(w / 3 + i * w, 0, w, h), Qt::AlignRight | Qt::AlignVCenter, cells.at(i + 1));
    }
    p->restore();
    p->translate(0, h);
}

static QList<QColor> forceColors()
{
    return {color(Colin::C_Np), color(Colin::C_Qp), color(Colin::C_Mp)};
}

static void writeForceNames(QPainter *p)
{
    const unitSettings &units = unitSettings::instance();
    writeRow(p, {"", "N [" + units.Peh() + "]", "Q [" + units.Peh() + "]", "M [" + units.Meh() + "]"}, forceColors());
}

static void writeForces(QPainter *p, const QString &where, const double &N, const double &Q, const double &M)
{
    const unitSettings &units = unitSettings::instance();
    writeRow(p, {where, units.text(N * PPREFIX), units.text(Q * PPREFIX), units.text(M * MPREFIX)}, forceColors());
}

static void writeReactions(QPainter *p, const wgv_bearing &b)
{
    const unitSettings &units = unitSettings::instance();
    const QList<QColor> colors(3, color(Colin::C_Reaction));
    p->translate(0, border);
    writeRow(p, {"", "Ax [" + units.Peh() + "]", "Az [" + units.Peh() + "]", QString("A") + phi + " [" + units.Meh() + "]"}, colors);
    writeRow(p, {"", units.text(b.a_x() * PPREFIX), units.text(b.a_z() * PPREFIX), units.text(b.a_m() * MPREFIX)}, colors);
}

static void writeDeformation(QPainter *p, const double &u, const double &w, const double &angle)
{
    const unitSettings &units = unitSettings::instance();
    const QList<QColor> colors(3, p->pen().color());
    p->translate(0, border);
    writeRow(p, {"", "u [m]", "w [m]", QString(phi) + " [" + degree + "]"}, colors);
    writeRow(p, {"", units.text(u, 'e'), units.text(w, 'e'), units.text(angle * ANGLEPREFIX, 'e')}, colors);
}

static QPixmap draw(const QWidget *w, const wgv_tw *tw, const int &height, const std::function<void(QPainter *)> &paint)
{
    const QSize size(drawingSize + columnWidth(w->fontMetrics()) * 10 / 3, height);
    QPixmap pixmap(size * w->devicePixelRatio());
    pixmap.setDevicePixelRatio(w->devicePixelRatio());
    pixmap.fill(Qt::transparent);

    QPainter p(&pixmap);
    p.setRenderHint(QPainter::Antialiasing);
    p.setFont(w->font());
    p.setPen(w->palette().color(QPalette::WindowText));
    // the values belong to the first active combination
    if(tw->cls_n() > 0)
        p.drawText(QRect(QPoint(), size), Qt::AlignLeft | Qt::AlignTop, tw->cls(tw->activeCLS()).name());
    paint(&p);
    return pixmap;
}

// the beams at a node and their directions
static QMap<int, double> beamsAt(const wgv_tw *tw, const int &node)
{
    QMap<int, double> beams;
    for(int i = 0; i < tw->beam_n(); i++)
    {
        const wgv_beam &b = tw->beam(i);
        if(b.leftNodeI() == node)
            beams.insert(i, validAngle(b.angle()));
        else if(b.rightNodeI() == node)
            beams.insert(i, validAngle(b.angle() + M_PI));
    }
    return beams;
}

static void paintNode(QPainter *p, const wgv_tw *tw, const int &node, const QMap<int, double> &beams)
{
    QList<double> beamangles = beams.values();
    std::sort(beamangles.begin(), beamangles.end());
    QList<double> clipangles;
    if(!beamangles.isEmpty())
    {
        clipangles.append((beamangles.last() + beamangles.first() - 2 * M_PI) / 2);
        for(int i = 1; i < beamangles.count(); i++)
        {
            clipangles.append((beamangles.at(i - 1) + beamangles.at(i)) / 2);
        }
    }

    // drawing

    const double iRad = 7.5; // the "inner" radius of the node
    const double aRad = 10;  // the "outer" radius of the node
    const double length = 25;
    const double pc = 2;
    const double radc = 8;
    const double d = 5;
    const double dys = d / 2 + radc;
    const double dxs = sqrt(pow(aRad + radc, 2) - pow(dys, 2));
    const double sa = atan2(dys, dxs);
    const double NStart = 40;
    const double QStart = 58;
    const double MStart = 70;
    const double MExStart = 25;
    const double RStart = 15;
    const double RpStart = 20;

    const QPen pen = structPainter::roundPen(p->pen().color(), penWidth);
    p->save();
    p->translate(drawingSize / 2, drawingSize / 2);
    p->setPen(pen);

    QPainterPath beam;

    beam.moveTo(QPointF(dxs, d / 2));
    beam.arcTo(QRectF(dxs - radc, dys - radc, 2 * radc, 2 * radc), 90, 90 - sa * 180 / M_PI);
    beam.arcTo(QRectF(-aRad, -aRad, 2 * aRad, 2 * aRad), -sa * 180 / M_PI, -360 + 2 * sa * 180 / M_PI);
    beam.arcTo(QRectF(dxs - radc, -dys + radc - 2 * radc, 2 * radc, 2 * radc), -180 + sa * 180 / M_PI, 90 - sa * 180 / M_PI);
    beam.lineTo(QPointF(aRad + length, -d / 2));
    beam.cubicTo(QPointF(aRad + length + pc, -d / 4), QPointF(aRad + length - pc, d / 6),
                 QPointF(aRad + length, d / 2));
    beam.closeSubpath();

    for(int i = 0; i < clipangles.count(); i++)
    {
        if(clipangles.count() > 1)
        {
            QPainterPath clipPath;
            clipPath.moveTo(0, 0);
            clipPath.lineTo(100 * cos(clipangles.at(i)), 100 * sin(clipangles.at(i)));
            clipPath.lineTo(100 * cos(beamangles.at(i)), 100 * sin((beamangles.at(i))));
            if(i == beamangles.count() - 1)
                clipPath.lineTo(100 * cos(clipangles.at(0)), 100 * sin((clipangles.at(0))));
            else
                clipPath.lineTo(100 * cos(clipangles.at(i + 1)), 100 * sin((clipangles.at(i + 1))));
            clipPath.closeSubpath();
            p->setClipPath(clipPath);
        }

        QTransform t;
        t.rotate(beamangles.at(i) * 180 / M_PI);
        p->drawPath(t.map(beam));
    }

    p->setClipping(false);
    p->setPen(Qt::NoPen);
    p->setBrush(pen.color());
    p->drawEllipse(QPointF(), iRad, iRad);

    // the forces at this end of the beam
    const auto isLeft = [=](int beam)
    { return tw->beam(beam).leftNodeI() == node; };
    const auto end = [=](int beam)
    { return isLeft(beam) ? 0 : tw->beam(beam).l(); };

    foreach(int nr, beams.keys())
    {
        const wgv_beam &b = tw->beam(nr);
        p->save();
        p->rotate(beams.value(nr) * 180 / M_PI);
        drawForces(p, tw, b.N(end(nr)), b.Q(end(nr)), b.M(end(nr)) * (isLeft(nr) ? 1 : -1), NStart, QStart, 0, MStart);
        p->restore();
    }

    // loads
    p->setPen(structPainter::roundPen(color(Colin::C_Load1), penWidth));
    for(int i = 0; i < tw->load_n(); i++)
    {
        const wgv_load &l = tw->load(i);
        if(l.at() != node || l.isOnBeam() || (l.Px() == 0 && l.Pz() == 0 && l.M() == 0))
            continue;
        if(l.typ() == wgv_load::nodeLoad)
        {
            const QLineF P(0, 0, l.Px(), l.Pz());
            const QPointF direction = P.unitVector().p2();
            drawForce(p, -direction * RStart, -direction * arrowLength(tw, P.length()), false);
        }
        else
            drawMoment(p, tw, QPointF(), MExStart, 90, l.M());
    }

    const wgv_node &n = tw->node(node);
    if(n.hasbearing())
    {
        const double Ax = n.bearing().a_x(), Az = n.bearing().a_z(), Am = n.bearing().a_m();
        p->setPen(structPainter::roundPen(color(Colin::C_Reaction), penWidth));
        if(hasArrow(Ax * PPREFIX))
            drawForce(p, QPointF(-RStart, 0), QPointF(-arrowLength(tw, Ax), 0), Ax < 0);
        if(hasArrow(Az * PPREFIX))
            drawForce(p, QPointF(0, RStart), QPointF(0, arrowLength(tw, Az)), Az > 0);
        if(hasArrow(Am * MPREFIX))
            drawMoment(p, tw, QPointF(), RpStart, -90, Am);
    }
    p->restore();

    p->translate(drawingSize, 0);
    writeForceNames(p);
    foreach(int nr, beams.keys())
    {
        const wgv_beam &b = tw->beam(nr);
        writeForces(p, (isLeft(nr) ? "l" : "r") + QString::number(nr), b.N(end(nr)), b.Q(end(nr)), b.M(end(nr)));
    }
    if(n.hasbearing())
        writeReactions(p, n.bearing());
    writeDeformation(p, n.u(), n.w(), n.phi());
}

static void paintBeam(QPainter *p, const wgv_tw *tw, const int &beam, const double &x)
{
    const double d = 6;
    const double pc = 4;
    const double length = 32;
    const double dx = 60; // the cut is wide open
    const double NStart = 5;
    const double QStart = 23;
    const double MStart = -20;
    const double MRad = 55;

    p->drawText(QPoint(0, p->fontMetrics().height() + p->fontMetrics().ascent()), QString("x = %1 m").arg(x, 0, 'f', PRECISON));
    QPainterPath cut(QPointF(-length, -d / 2));
    cut.lineTo(0, -d / 2);
    cut.cubicTo(pc, -d / 4, -pc, d / 6, 0, d / 2);
    cut.lineTo(-length, d / 2);
    cut.cubicTo(-length - pc, d / 6, -length + pc, -d / 4, -length, -d / 2);
    cut.closeSubpath();

    // both sides of the cut
    const wgv_beam &b = tw->beam(beam);
    const QPen pen = structPainter::roundPen(p->pen().color(), penWidth);
    p->save();
    p->translate(drawingSize / 2, drawingSize / 2);
    for(int i = 0; i < 2; i++)
    {
        p->save();
        p->rotate(180 * i);
        p->translate(-dx, 0);
        p->setPen(pen);
        p->setBrush(Qt::NoBrush);
        p->drawPath(cut);
        drawForces(p, tw, b.N(x), b.Q(x), b.M(x) * (i == 0 ? 1 : -1), NStart, QStart, MStart, MRad);
        p->restore();
    }
    p->restore();

    p->translate(drawingSize, 0);
    writeForceNames(p);
    writeForces(p, "", b.N(x), b.Q(x), b.M(x));
    writeDeformation(p, b.u(x), b.w(x), b.phi(x));
}

QPixmap nodeResults(const QWidget *w, const wgv_tw *tw, const int &node)
{
    const QMap<int, double> beams = beamsAt(tw, node);
    // a row for each beam and up to five others with two gaps
    const int tableHeight = (beams.count() + 5) * w->fontMetrics().height() + 2 * border;
    return draw(w, tw, qMax(drawingSize, tableHeight), [&](QPainter *p)
                { paintNode(p, tw, node, beams); });
}

QPixmap beamResults(const QWidget *w, const wgv_tw *tw, const int &beam, const double &x)
{
    return draw(w, tw, drawingSize, [&](QPainter *p)
                { paintBeam(p, tw, beam, x); });
}
