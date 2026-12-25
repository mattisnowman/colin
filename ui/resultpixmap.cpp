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
#include <array>
#include <cmath>
#include <functional>
#include <QPainter>
#include <QWidget>

#include "notebook.h"
#include "structpainter.h"
#include "unitsettings.h"
#include "viewportsettings.h"

const int border = 10;
const int gap = 6; // between the blocks of the table
const int drawingSize = 200;
const int beamDrawingHeight = 90; // the biggest moment arrow fits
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

// The biggest force and the biggest moment of a drawing get the longest arrows.
class arrowScale
{
public:
    explicit arrowScale(const double &factor) :
        factor_(factor) {}

    void addForce(const double &P) { P_ = qMax(P_, fabs(P)); }
    void addMoment(const double &M) { M_ = qMax(M_, fabs(M)); }

    // even a small one is visible, a big one fits into the drawing
    double length(const double &P) const { return qBound(12., 48 * factor_ * fabs(P) / P_, 48.); }
    double angle(const double &M) const { return std::copysign(qBound(15., 60 * factor_ * fabs(M) / M_, 60.), M); }

private:
    double factor_;
    double P_ = 0;
    double M_ = 0;
};

// an arrow from start to start + d, or the other way round if it is not forward
static void drawForce(QPainter *p, const QPointF &start, const QPointF &d, const bool &forward)
{
    structPainter::drawArrow(p, forward ? start : start + d, forward ? start + d : start, headLength);
}

// an arc around a center, the middle is at this angle in degrees
static void drawMoment(QPainter *p, const arrowScale &s, const QPointF &center, const double &radius, const double &middle, const double &M)
{
    const double angle = s.angle(M);
    structPainter::drawArcArrow(p, center, radius, middle - angle / 2, angle, headLength);
}

// the forces at a cut, N and Q start at these positions on the x axis
static void drawForces(QPainter *p, const arrowScale &s, const double &N, const double &Q, const double &M,
                       const double &NStart, const double &QStart, const double &MCenter, const double &MRad)
{
    if(hasArrow(N * PPREFIX))
    {
        p->setPen(structPainter::roundPen(color(Colin::C_Np), penWidth));
        drawForce(p, QPointF(NStart, 0), QPointF(s.length(N), 0), N > 0);
    }
    if(hasArrow(Q * PPREFIX))
    {
        const double length = s.length(Q);
        p->setPen(structPainter::roundPen(color(Colin::C_Qp), penWidth));
        drawForce(p, QPointF(QStart, -length / 2), QPointF(0, length), Q > 0);
    }
    if(hasArrow(M * MPREFIX))
    {
        p->setPen(structPainter::roundPen(color(Colin::C_Mp), penWidth));
        drawMoment(p, s, QPointF(MCenter, 0), MRad, 0, M);
    }
}

static QFontMetrics metrics()
{
    return QFontMetrics(QFont());
}

static int rowHeight()
{
    return metrics().height();
}

static int columnWidth()
{
    return metrics().horizontalAdvance("−0.000·10⁻⁰") + border;
}

static QString beamEnd(const bool &left, const int &beam)
{
    return (left ? QObject::tr("beam %1, left") : QObject::tr("beam %1, right")).arg(beam);
}

static void writeCell(QPainter *p, const int &column, const QString &html)
{
    QRect cell(QPoint(), QSize(notebook::size(html, p->font()).width(), rowHeight()));
    cell.moveRight((column + 1) * columnWidth());
    notebook::draw(p, cell, html);
}

// the names of the three columns, the next row is written below
static void writeNames(QPainter *p, const QStringList &names, const QList<QColor> &colors)
{
    p->save();
    for(int i = 0; i < 3; i++)
    {
        p->setPen(colors.at(i));
        writeCell(p, i, names.at(i));
    }
    p->restore();
    p->translate(0, rowHeight());
}

// the name is to the left of the columns
static void writeRow(QPainter *p, const QString &name, const QStringList &values)
{
    const QColor ink = p->pen().color();
    p->setPen(structPainter::faded(ink, 150));
    p->drawText(QRect(0, 0, 0, rowHeight()), Qt::AlignRight | Qt::AlignVCenter | Qt::TextDontClip, name.trimmed());
    for(int i = 0; i < 3; i++)
    {
        p->setPen(values.at(i) == "0" ? structPainter::faded(ink, 90) : ink);
        writeCell(p, i, values.at(i));
    }
    p->setPen(ink);
    p->translate(0, rowHeight());
}

// how many rows writeValues() needs
static int valueRows(const wgv_tw *tw)
{
    return tw->activeResults().size() > 1 ? 2 : 1;
}

static int nameWidth(const wgv_tw *tw, const QString &name)
{
    return metrics().horizontalAdvance(valueRows(tw) == 1 ? name : (name + " max").trimmed());
}

// three values, or the smallest and biggest ones with several active combinations
static void writeValues(QPainter *p, const wgv_tw *tw, const QString &name, const char &format,
                        const std::function<std::array<double, 3>(const wgv_result &)> &values)
{
    QStringList min, max;
    for(int i = 0; i < 3; i++)
    {
        QList<double> all;
        for(const wgv_result *r : tw->activeResults())
            all << values(*r)[i];
        const auto range = std::minmax_element(all.cbegin(), all.cend());
        min << notebook::text(*range.first, format);
        max << notebook::text(*range.second, format);
    }
    if(valueRows(tw) == 1)
        writeRow(p, name, min);
    else
    {
        writeRow(p, name + " min", min);
        writeRow(p, name + " max", max);
    }
}

static void writeForceNames(QPainter *p)
{
    const unitSettings &units = unitSettings::instance();
    writeNames(p, {notebook::symbol("N") + " [" + units.Peh() + "]", notebook::symbol("Q") + " [" + units.Peh() + "]", notebook::symbol("M") + " [" + units.Meh() + "]"},
               {color(Colin::C_Np), color(Colin::C_Qp), color(Colin::C_Mp)});
}

static void writeForces(QPainter *p, const wgv_tw *tw, const QString &where, const int &beam, const double &x)
{
    writeValues(p, tw, where, 'f', [=](const wgv_result &r) -> std::array<double, 3>
                {
                    const wgv_beam_result &b = r.beams.at(beam);
                    return {b.N(x) * PPREFIX, b.Q(x) * PPREFIX, b.M(x) * MPREFIX}; });
}

static void writeReactions(QPainter *p, const wgv_tw *tw, const int &node)
{
    const unitSettings &units = unitSettings::instance();
    p->translate(0, gap);
    writeNames(p, {notebook::symbol("A", "x") + " [" + units.Peh() + "]", notebook::symbol("A", "z") + " [" + units.Peh() + "]", notebook::symbol("A", phi) + " [" + units.Meh() + "]"},
               QList<QColor>(3, color(Colin::C_Reaction)));
    writeValues(p, tw, "", 'f', [=](const wgv_result &r) -> std::array<double, 3>
                {
                    const wgv_node_result &n = r.nodes.at(node);
                    return {n.ax * PPREFIX, n.az * PPREFIX, n.am * MPREFIX}; });
}

// u, w and phi in rad
static void writeDeformation(QPainter *p, const wgv_tw *tw, const std::function<std::array<double, 3>(const wgv_result &)> &values)
{
    p->translate(0, gap);
    writeNames(p, {notebook::symbol("u") + " [m]", notebook::symbol("w") + " [m]", notebook::symbol(phi) + " [" + degree + "]"},
               QList<QColor>(3, p->pen().color()));
    writeValues(p, tw, "", 'g', [&](const wgv_result &r)
                {
                    std::array<double, 3> v = values(r);
                    v[2] *= ANGLEPREFIX;
                    return v; });
}

// an empty pixmap with the size in the units of the widget
static QPixmap emptyPixmap(const QWidget *w, const QSize &size)
{
    QPixmap pixmap(size * w->devicePixelRatio());
    pixmap.setDevicePixelRatio(w->devicePixelRatio());
    pixmap.fill(Qt::transparent);
    return pixmap;
}

static void paintOn(QPixmap *pixmap, const QWidget *w, const std::function<void(QPainter *)> &paint)
{
    QPainter p(pixmap);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(w->palette().color(QPalette::WindowText));
    paint(&p);
}

// a drawing with its center at 0, 0
static QPixmap drawing(const QWidget *w, const int &height, const std::function<void(QPainter *)> &paint)
{
    QPixmap pixmap = emptyPixmap(w, QSize(drawingSize, height));
    paintOn(&pixmap, w, [&](QPainter *p)
            {
                p->translate(drawingSize / 2, height / 2);
                paint(p); });
    return pixmap;
}

// the active combinations to the left, the place to the right
static void writeHeading(QPainter *p, const wgv_tw *tw, const QString &place, const int &width)
{
    const QRect line(0, 0, width, rowHeight());
    const int placeWidth = notebook::size(place, p->font()).width();
    notebook::draw(p, line.adjusted(width - placeWidth, 0, 0, 0), place);

    QStringList names;
    for(int i = 0; i < tw->cls_n(); i++)
        if(tw->isActiveCLS(i))
            names << tw->cls(i).name();
    if(names.isEmpty())
        return;
    const QString cls = QObject::tr("cls") + ": ";
    const int start = p->fontMetrics().horizontalAdvance(cls);
    const int end = width - placeWidth - border;
    p->drawText(line, Qt::AlignLeft | Qt::AlignVCenter, cls);
    p->save();
    QFont bold = p->font();
    bold.setBold(true);
    p->setFont(bold);
    p->drawText(line.adjusted(start, 0, 0, 0), Qt::AlignLeft | Qt::AlignVCenter,
                p->fontMetrics().elidedText(names.join(", "), Qt::ElideRight, end - start));
    p->restore();
}

// the drawing and the table next to each other below the heading
static QPixmap compose(const QWidget *w, const wgv_tw *tw, const QString &place, const QPixmap &drawing,
                       const int &nameWidth, const int &tableHeight, const std::function<void(QPainter *)> &paintTable)
{
    const int top = tw->cls_n() > 0 || !place.isEmpty() ? rowHeight() + gap : 0;
    const int drawingHeight = qCeil(drawing.deviceIndependentSize().height());
    const int columns = qCeil(drawing.deviceIndependentSize().width()) + border + nameWidth;
    const int height = qMax(drawingHeight, tableHeight);
    const int width = columns + columnWidth() * 3;
    QPixmap pixmap = emptyPixmap(w, QSize(width, top + height));
    paintOn(&pixmap, w, [&](QPainter *p)
            {
                writeHeading(p, tw, place, width);
                p->drawPixmap(0, top + (height - drawingHeight) / 2, drawing);
                p->translate(columns, top + (height - tableHeight) / 2);
                paintTable(p); });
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

// where a beam ends at this node
static double endAt(const wgv_tw *tw, const int &beam, const int &node)
{
    return tw->beam(beam).leftNodeI() == node ? 0 : tw->beam(beam).l();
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
    const double MExStart = 25;
    const double RStart = 15;
    const double RpStart = 20;

    const QPen pen = structPainter::roundPen(p->pen().color(), penWidth);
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

    // everything at this node is drawn with the same scale
    arrowScale s(tw->scaleResults());
    for(const wgv_result *r : tw->activeResults())
    {
        foreach(int nr, beams.keys())
        {
            const wgv_beam_result &b = r->beams.at(nr);
            const double x = endAt(tw, nr, node);
            s.addForce(b.N(x));
            s.addForce(b.Q(x));
            s.addMoment(b.M(x));
        }
        const wgv_node_result &n = r->nodes.at(node);
        s.addForce(n.ax);
        s.addForce(n.az);
        s.addMoment(n.am);
    }
    for(int i = 0; i < tw->load_n(); i++)
    {
        const wgv_load &l = tw->load(i);
        if(l.at() != node || l.isOnBeam())
            continue;
        if(l.typ() == wgv_load::nodeLoad)
            s.addForce(std::hypot(l.Px(), l.Pz()));
        else if(l.typ() == wgv_load::moment)
            s.addMoment(l.M());
    }

    double MRad = 68; // bigger for each beam, so that the moments do not overlap
    foreach(int nr, beams.keys())
    {
        const bool isLeft = tw->beam(nr).leftNodeI() == node;
        const double x = endAt(tw, nr, node);
        p->save();
        p->rotate(beams.value(nr) * 180 / M_PI);
        for(const wgv_result *r : tw->activeResults())
        {
            const wgv_beam_result &b = r->beams.at(nr);
            drawForces(p, s, b.N(x), b.Q(x), b.M(x) * (isLeft ? 1 : -1), NStart, QStart, 0, MRad);
        }
        p->restore();
        MRad += qMin(6., 24. / beams.count()); // many beams have to fit into the drawing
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
            drawForce(p, -direction * RStart, -direction * s.length(P.length()), false);
        }
        else if(l.typ() == wgv_load::moment)
            drawMoment(p, s, QPointF(), MExStart, 90, l.M());
    }

    p->setPen(structPainter::roundPen(color(Colin::C_Reaction), penWidth));
    for(const wgv_result *r : tw->activeResults()) // 0 without a support
    {
        const double Ax = r->nodes.at(node).ax, Az = r->nodes.at(node).az, Am = r->nodes.at(node).am;
        if(hasArrow(Ax * PPREFIX))
            drawForce(p, QPointF(-RStart, 0), QPointF(-s.length(Ax), 0), Ax < 0);
        if(hasArrow(Az * PPREFIX))
            drawForce(p, QPointF(0, RStart), QPointF(0, s.length(Az)), Az > 0);
        if(hasArrow(Am * MPREFIX))
            drawMoment(p, s, QPointF(), RpStart, -90, Am);
    }
}

static void writeNode(QPainter *p, const wgv_tw *tw, const int &node, const QList<int> &beams)
{
    writeForceNames(p);
    for(const int &nr : beams)
        writeForces(p, tw, beamEnd(tw->beam(nr).leftNodeI() == node, nr), nr, endAt(tw, nr, node));
    if(tw->node(node).hasbearing())
        writeReactions(p, tw, node);
    writeDeformation(p, tw, [=](const wgv_result &r) -> std::array<double, 3>
                     {
                         const wgv_node_result &n = r.nodes.at(node);
                         return {n.u, n.w, n.phi}; });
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

    QPainterPath cut(QPointF(-length, -d / 2));
    cut.lineTo(0, -d / 2);
    cut.cubicTo(pc, -d / 4, -pc, d / 6, 0, d / 2);
    cut.lineTo(-length, d / 2);
    cut.cubicTo(-length - pc, d / 6, -length + pc, -d / 4, -length, -d / 2);
    cut.closeSubpath();

    // the same scale along the whole beam
    arrowScale s(tw->scaleResults());
    for(const wgv_result *r : tw->activeResults())
    {
        const wgv_beam_result &b = r->beams.at(beam);
        const double l = tw->beam(beam).l();
        s.addForce(b.N.maxAbs(l));
        s.addForce(b.Q.maxAbs(l));
        s.addMoment(b.M.maxAbs(l));
    }

    // both sides of the cut
    const QPen pen = structPainter::roundPen(p->pen().color(), penWidth);
    for(int i = 0; i < 2; i++)
    {
        p->save();
        p->rotate(180 * i);
        p->translate(-dx, 0);
        p->setPen(pen);
        p->setBrush(Qt::NoBrush);
        p->drawPath(cut);
        for(const wgv_result *r : tw->activeResults())
        {
            const wgv_beam_result &b = r->beams.at(beam);
            drawForces(p, s, b.N(x), b.Q(x), b.M(x) * (i == 0 ? 1 : -1), NStart, QStart, MStart, MRad);
        }
        p->restore();
    }
}

static void writeBeam(QPainter *p, const wgv_tw *tw, const int &beam, const double &x)
{
    writeForceNames(p);
    writeForces(p, tw, "", beam, x);
    writeDeformation(p, tw, [=](const wgv_result &r) -> std::array<double, 3>
                     {
                         const wgv_beam_result &b = r.beams.at(beam);
                         return {b.u(x), b.w(x), b.phi(x)}; });
}

QPixmap nodeResults(const QWidget *w, const wgv_tw *tw, const int &node)
{
    const QMap<int, double> beams = beamsAt(tw, node);
    QPixmap picture = drawing(w, drawingSize, [&](QPainter *p)
                              { paintNode(p, tw, node, beams); });
    // without the empty space around it
    picture = picture.copy(QRegion(picture.mask()).boundingRect());

    int names = 0;
    for(const int &nr : beams.keys())
        names = qMax(names, nameWidth(tw, beamEnd(tw->beam(nr).leftNodeI() == node, nr)));

    // a line with names and the values for the forces, the deformation and maybe the reactions
    const int blocks = tw->node(node).hasbearing() ? 3 : 2;
    const int rows = blocks + (beams.count() + blocks - 1) * valueRows(tw);
    return compose(w, tw, "", picture, names, rows * rowHeight() + (blocks - 1) * gap, [&](QPainter *p)
                   { writeNode(p, tw, node, beams.keys()); });
}

QPixmap beamResults(const QWidget *w, const wgv_tw *tw, const int &beam, const double &x)
{
    const QPixmap picture = drawing(w, beamDrawingHeight, [&](QPainter *p)
                                    { paintBeam(p, tw, beam, x); });
    const int rows = 2 + 2 * valueRows(tw);
    return compose(w, tw, notebook::symbol("x") + QString(" = %1 m").arg(x, 0, 'f', PRECISON), picture, nameWidth(tw, ""), rows * rowHeight() + gap,
                   [&](QPainter *p)
                   { writeBeam(p, tw, beam, x); });
}
