// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "resultpixmap.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <QPainter>
#include <QPainterPath>
#include <QBitmap>
#include <QGuiApplication>
#include <QPalette>
#include <QtMath>

#include "drawing.h"
#include "notebook.h"
#include "viewportsettings.h"

const int border = 10;
const int gap = 6; // between the blocks of the table
const int drawingSize = 200;
const int beamDrawingHeight = 90; // the biggest moment arrow fits
const double penWidth = 1.5;
const double headLength = 9;
const QChar phi(0x03C6);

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
static bool hasForceArrow(const double &P)
{
    return !unitSettings::instance().force().isZero(P);
}
static bool hasMomentArrow(const double &M)
{
    return !unitSettings::instance().moment().isZero(M);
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

static QPen roundPen(const QColor &color)
{
    return QPen(color, penWidth, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
}

// an arrow from start to start + d, or the other way round if it is not forward
static void drawForce(QPainter *p, const QPointF &start, const QPointF &d, const bool &forward)
{
    drawing::drawArrow(p, forward ? start : start + d, forward ? start + d : start, headLength);
}

// an arc around a center, the middle is at this angle in degrees
static void drawMoment(QPainter *p, const arrowScale &s, const QPointF &center, const double &radius, const double &middle, const double &M)
{
    const double angle = s.angle(M), end = qDegreesToRadians(middle + angle / 2);
    p->drawArc(QRectF(center.x() - radius, center.y() - radius, 2 * radius, 2 * radius), qRound((middle - angle / 2) * 16), qRound(angle * 16));
    const QPointF d = QPointF(-sin(end), -cos(end)) * (angle > 0 ? 1 : -1);
    drawing::drawHead(p, center + QPointF(cos(end), -sin(end)) * radius + d * headLength, d, headLength);
}

// the forces at a cut, N and Q start at these positions on the x axis
static void drawForces(QPainter *p, const arrowScale &s, const double &N, const double &Q, const double &M,
                       const double &NStart, const double &QStart, const double &MCenter, const double &MRad)
{
    if(hasForceArrow(N))
    {
        p->setPen(roundPen(color(Colin::C_Np)));
        drawForce(p, QPointF(NStart, 0), QPointF(s.length(N), 0), N > 0);
    }
    if(hasForceArrow(Q))
    {
        const double length = s.length(Q);
        p->setPen(roundPen(color(Colin::C_Qp)));
        drawForce(p, QPointF(QStart, -length / 2), QPointF(0, length), Q > 0);
    }
    if(hasMomentArrow(M))
    {
        p->setPen(roundPen(color(Colin::C_Mp)));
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

// the values of a row, or the smallest and biggest ones of several combinations
static void addRows(resultBlock *block, const QList<const Result *> &results, const QString &name, const char &format, const auto &values)
{
    QStringList min, max;
    for(int i = 0; i < block->columns.size(); i++)
    {
        const auto [smallest, biggest] = range(results, [&](const Result &r)
                                               { return values(r)[i]; });
        const Unit &unit = block->columns.at(i).unit;
        min << notebook::typeset(unit.number(smallest, format));
        max << notebook::typeset(unit.number(biggest, format));
    }
    if(results.size() == 1)
        block->rows << resultBlock::row{name, min};
    else
        block->rows << resultBlock::row{(name + " min").trimmed(), min} << resultBlock::row{(name + " max").trimmed(), max};
}

static resultBlock forceBlock()
{
    const unitSettings &units = unitSettings::instance();
    return {{{notebook::symbol("N"), units.force(), color(Colin::C_Np)},
             {notebook::symbol("Q"), units.force(), color(Colin::C_Qp)},
             {notebook::symbol("M"), units.moment(), color(Colin::C_Mp)}},
            {}};
}

static void addForces(resultBlock *block, const QList<const Result *> &results, const QString &where, const int &beam, const double &x)
{
    addRows(block, results, where, 'f', [=](const Result &r) -> std::array<double, 3>
            {
                const BeamResult &b = *r.beams.at(beam);
                return {b.N(x), b.Q(x), b.M(x)}; });
}

static resultBlock reactionBlock(const QList<const Result *> &results, const int &node)
{
    const unitSettings &units = unitSettings::instance();
    const QColor c = color(Colin::C_Reaction);
    resultBlock block = {{{notebook::symbol("A", "x"), units.force(), c},
                          {notebook::symbol("A", "z"), units.force(), c},
                          {notebook::symbol("A", phi), units.moment(), c}},
                         {}};
    addRows(&block, results, "", 'f', [=](const Result &r) -> std::array<double, 3>
            {
                const NodeResult &n = r.nodes.at(node);
                return {n.ax, n.az, n.am}; });
    return block;
}

static resultBlock deformationBlock(const QList<const Result *> &results, const auto &values)
{
    const unitSettings &units = unitSettings::instance();
    resultBlock block = {{{notebook::symbol("u"), units.displacement(), {}},
                          {notebook::symbol("w"), units.displacement(), {}},
                          {notebook::symbol(phi), units.rotation(), {}}},
                         {}};
    addRows(&block, results, "", 'g', values);
    return block;
}

static QPixmap emptyPixmap(const double &pixelRatio, const QSize &size)
{
    QPixmap pixmap(size * pixelRatio);
    pixmap.setDevicePixelRatio(pixelRatio);
    pixmap.fill(Qt::transparent);
    return pixmap;
}

static void paintOn(QPixmap *pixmap, const auto &paint)
{
    QPainter p(pixmap);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QGuiApplication::palette().color(QPalette::WindowText));
    paint(&p);
}

// a drawing with its center at 0, 0
static QPixmap painted(const double &pixelRatio, const int &height, const auto &paint)
{
    QPixmap pixmap = emptyPixmap(pixelRatio, QSize(drawingSize, height));
    paintOn(&pixmap, [&](QPainter *p)
            {
                p->translate(drawingSize / 2, height / 2);
                paint(p); });
    return pixmap;
}

// the combinations to the left, the place to the right
static void writeHeading(QPainter *p, const QStringList &names, const QString &place, const int &width)
{
    const QRect line(0, 0, width, rowHeight());
    const int placeWidth = notebook::size(place, p->font()).width();
    notebook::draw(p, line.adjusted(width - placeWidth, 0, 0, 0), place);

    if(names.isEmpty())
        return;
    p->save();
    QFont bold = p->font();
    bold.setBold(true);
    p->setFont(bold);
    p->drawText(line, Qt::AlignLeft | Qt::AlignVCenter,
                p->fontMetrics().elidedText(names.join(", "), Qt::ElideRight, width - placeWidth - border));
    p->restore();
}

static void writeCell(QPainter *p, const int &column, const QString &html, const QColor &color)
{
    QRect cell(QPoint(), QSize(notebook::size(html, p->font()).width(), rowHeight()));
    cell.moveRight((column + 1) * columnWidth());
    p->setPen(color);
    notebook::draw(p, cell, html);
}

// the names of the rows are to the left of the columns
static void writeTable(QPainter *p, const QList<resultBlock> &table)
{
    const QColor ink = p->pen().color();
    for(const resultBlock &block : table)
    {
        for(int i = 0; i < block.columns.size(); i++)
        {
            const auto &[name, unit, color] = block.columns.at(i);
            writeCell(p, i, name + " [" + unit.name + "]", color.isValid() ? color : ink);
        }
        p->translate(0, rowHeight());
        for(const auto &[name, values] : block.rows)
        {
            p->setPen(faded(ink, 150));
            p->drawText(QRect(0, 0, 0, rowHeight()), Qt::AlignRight | Qt::AlignVCenter | Qt::TextDontClip, name);
            for(int i = 0; i < values.size(); i++)
                writeCell(p, i, values.at(i), values.at(i) == "0" ? faded(ink, 90) : ink);
            p->translate(0, rowHeight());
        }
        p->translate(0, gap);
    }
}

// the drawing and the table next to each other below the heading
static QPixmap compose(const double &pixelRatio, const QStringList &names, const QString &place, const QPixmap &drawing, const QList<resultBlock> &table)
{
    int nameWidth = 0, tableHeight = (table.size() - 1) * gap;
    for(const resultBlock &block : table)
    {
        tableHeight += (1 + block.rows.size()) * rowHeight();
        for(const resultBlock::row &row : block.rows)
            nameWidth = qMax(nameWidth, metrics().horizontalAdvance(row.name));
    }
    const int top = !names.isEmpty() || !place.isEmpty() ? rowHeight() + gap : 0;
    const int drawingHeight = qCeil(drawing.deviceIndependentSize().height());
    const int columns = qCeil(drawing.deviceIndependentSize().width()) + border + nameWidth;
    const int height = qMax(drawingHeight, tableHeight);
    const int width = columns + columnWidth() * 3;
    QPixmap pixmap = emptyPixmap(pixelRatio, QSize(width, top + height));
    paintOn(&pixmap, [&](QPainter *p)
            {
                writeHeading(p, names, place, width);
                p->drawPixmap(0, top + (height - drawingHeight) / 2, drawing);
                p->translate(columns, top + (height - tableHeight) / 2);
                writeTable(p, table); });
    return pixmap;
}

// the beams at a node and their directions
static QMap<int, double> beamsAt(const Structure *tw, const int &node)
{
    QMap<int, double> beams;
    for(int i = 0; i < tw->beam_n(); i++)
    {
        const Beam &b = tw->beam(i);
        if(b.leftNodeI() == node)
            beams.insert(i, validAngle(b.angle()));
        else if(b.rightNodeI() == node)
            beams.insert(i, validAngle(b.angle() + M_PI));
    }
    return beams;
}

// where a beam ends at this node
static double endAt(const Structure *tw, const int &beam, const int &node)
{
    return tw->beam(beam).leftNodeI() == node ? 0 : tw->beam(beam).l();
}

static void paintNode(QPainter *p, const Structure *tw, const int &node, const QMap<int, double> &beams)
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

    const QPen pen = roundPen(p->pen().color());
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
    for(const Result *r : tw->activeResults())
    {
        foreach(int nr, beams.keys())
        {
            const BeamResult &b = *r->beams.at(nr);
            const double x = endAt(tw, nr, node);
            s.addForce(b.N(x));
            s.addForce(b.Q(x));
            s.addMoment(b.M(x));
        }
        const NodeResult &n = r->nodes.at(node);
        s.addForce(n.ax);
        s.addForce(n.az);
        s.addMoment(n.am);
    }
    for(int i = 0; i < tw->load_n(); i++)
    {
        const Load &l = tw->load(i);
        if(l.at() != node || l.isOnBeam())
            continue;
        if(l.typ() == Load::nodeLoad)
            s.addForce(std::hypot(l.Px(), l.Pz()));
        else if(l.typ() == Load::moment)
            s.addMoment(l.M());
    }

    double MRad = 68; // bigger for each beam, so that the moments do not overlap
    foreach(int nr, beams.keys())
    {
        const bool isLeft = tw->beam(nr).leftNodeI() == node;
        const double x = endAt(tw, nr, node);
        p->save();
        p->rotate(beams.value(nr) * 180 / M_PI);
        for(const Result *r : tw->activeResults())
        {
            const BeamResult &b = *r->beams.at(nr);
            drawForces(p, s, b.N(x), b.Q(x), b.M(x) * (isLeft ? 1 : -1), NStart, QStart, 0, MRad);
        }
        p->restore();
        MRad += qMin(6., 24. / beams.count()); // many beams have to fit into the drawing
    }

    // loads
    p->setPen(roundPen(color(Colin::C_Load1)));
    for(int i = 0; i < tw->load_n(); i++)
    {
        const Load &l = tw->load(i);
        if(l.at() != node || l.isOnBeam() || (l.Px() == 0 && l.Pz() == 0 && l.M() == 0))
            continue;
        if(l.typ() == Load::nodeLoad)
        {
            const QLineF P(0, 0, l.Px(), l.Pz());
            const QPointF direction = P.unitVector().p2();
            drawForce(p, -direction * RStart, -direction * s.length(P.length()), false);
        }
        else if(l.typ() == Load::moment)
            drawMoment(p, s, QPointF(), MExStart, 90, l.M());
    }

    p->setPen(roundPen(color(Colin::C_Reaction)));
    for(const Result *r : tw->activeResults()) // 0 without a support
    {
        const double Ax = r->nodes.at(node).ax, Az = r->nodes.at(node).az, Am = r->nodes.at(node).am;
        if(hasForceArrow(Ax))
            drawForce(p, QPointF(-RStart, 0), QPointF(-s.length(Ax), 0), Ax < 0);
        if(hasForceArrow(Az))
            drawForce(p, QPointF(0, RStart), QPointF(0, s.length(Az)), Az > 0);
        if(hasMomentArrow(Am))
            drawMoment(p, s, QPointF(), RpStart, -90, Am);
    }
}

static void paintBeam(QPainter *p, const Structure *tw, const QList<const Result *> &results, const int &beam, const double &x)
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
    for(const Result *r : results)
    {
        const BeamResult &b = *r->beams.at(beam);
        const double l = tw->beam(beam).l();
        s.addForce(b.maxAbs(&BeamResult::N, b.extremesN, l));
        s.addForce(b.maxAbs(&BeamResult::Q, b.extremesQ, l));
        s.addMoment(b.maxAbs(&BeamResult::M, b.extremesM, l));
    }

    // both sides of the cut
    const QPen pen = roundPen(p->pen().color());
    for(int i = 0; i < 2; i++)
    {
        p->save();
        p->rotate(180 * i);
        p->translate(-dx, 0);
        p->setPen(pen);
        p->setBrush(Qt::NoBrush);
        p->drawPath(cut);
        for(const Result *r : results)
        {
            const BeamResult &b = *r->beams.at(beam);
            drawForces(p, s, b.N(x), b.Q(x), b.M(x) * (i == 0 ? 1 : -1), NStart, QStart, MStart, MRad);
        }
        p->restore();
    }
}

QList<resultBlock> nodeTable(const Structure *tw, const int &node)
{
    const QList<const Result *> results = tw->activeResults();
    resultBlock forces = forceBlock();
    for(const int &nr : beamsAt(tw, node).keys())
        addForces(&forces, results, beamEnd(tw->beam(nr).leftNodeI() == node, nr), nr, endAt(tw, nr, node));
    QList<resultBlock> table = {forces};
    if(tw->node(node).hasSupport())
        table << reactionBlock(results, node);
    table << deformationBlock(results, [=](const Result &r) -> std::array<double, 3>
                              {
                                  const NodeResult &n = r.nodes.at(node);
                                  return {n.u, n.w, n.phi}; });
    return table;
}

QList<resultBlock> beamTable(const QList<const Result *> &results, const int &beam, const double &x)
{
    resultBlock forces = forceBlock();
    addForces(&forces, results, "", beam, x);
    return {forces, deformationBlock(results, [=](const Result &r) -> std::array<double, 3>
                                     {
                                         const BeamResult &b = *r.beams.at(beam);
                                         return {b.u(x), b.w(x), b.phi(x)}; })};
}

QPixmap nodeResults(const double &pixelRatio, const Structure *tw, const int &node)
{
    QPixmap picture = painted(pixelRatio, drawingSize, [&](QPainter *p)
                              { paintNode(p, tw, node, beamsAt(tw, node)); });
    // without the empty space around it
    picture = picture.copy(QRegion(picture.mask()).boundingRect());
    return compose(pixelRatio, tw->combinationNames(tw->activeResults()), "", picture, nodeTable(tw, node));
}

QPixmap beamResults(const double &pixelRatio, const Structure *tw, const QList<const Result *> &results, const int &beam, const double &x)
{
    const QPixmap picture = painted(pixelRatio, beamDrawingHeight, [&](QPainter *p)
                                    { paintBeam(p, tw, results, beam, x); });
    const QString place = notebook::symbol("x") + QString(" = %1 m").arg(x, 0, 'f', unitSettings::instance().precision());
    return compose(pixelRatio, tw->combinationNames(results), place, picture, beamTable(results, beam, x));
}
