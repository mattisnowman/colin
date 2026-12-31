// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "structpainter.h"

#include "colinicons.h"
#include "drawing.h"
#include "notebook.h"

#include <QGuiApplication>
#include <QtMath>
#include <QPalette>

// all sizes in pixels
const double beamWidth = 3;
const double lineWidth = 1.5; // symbols, loads and diagrams
const double thinWidth = 1;

const double nodeRad = 4;
const double hotSpotRad = 4;
const double headLength = 11; // of an arrow
const double dofLength = 50;  // of the arrow of a degree of freedom
const double blockWidth = 11; // of the arrow of a load
const double blockHead = 10.5;

const int roundness = 30;

QPen structPainter::roundPen(const QColor &color, const double &width)
{
    return QPen(color, width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
}

// a part of a circle with a head at its end, the angles are in degrees and counter-clockwise
void structPainter::drawArcArrow(QPainter *p, const QPointF &center, const double &rad, const double &start, const double &span, const double &head)
{
    p->drawArc(QRectF(center.x() - rad, center.y() - rad, 2 * rad, 2 * rad),
               qRound(start * 16), qRound(span * 16));
    const double end = (start + span) * M_PI / 180;
    const QPointF d = QPointF(-sin(end), -cos(end)) * (span > 0 ? 1 : -1);
    drawing::drawHead(p, center + QPointF(cos(end), -sin(end)) * rad + d * head, d, head);
}

// the line of a spring
static QPolygonF zigzag(const QPointF &from, const QPointF &to, const double &width, const int &peaks)
{
    const QPointF d = (to - from) / peaks;
    const QPointF side = QPointF(-d.y(), d.x()) * width / QLineF(QPointF(), d).length();
    QPolygonF line({from});
    for(int i = 0; i < peaks; i++)
        line.append(from + d * (i + 0.5) + (i % 2 ? side : -side));
    line.append(to);
    return line;
}

// the corners start and end in the distance size, one that is there twice stays sharp
static QPolygonF rounded(const QPolygonF &line, const double &size)
{
    const int pieces = qCeil(sqrt(2 * size)); // more would not be visible
    QPolygonF points;
    points.append(line.first());
    // Qt fills shapes with long sloped edges very slowly
    const auto lineTo = [&](const QPointF &po)
    {
        const QLineF edge(points.last(), po);
        const int parts = qCeil(edge.length() / 50);
        for(int i = 1; i < parts; i++)
            points.append(edge.pointAt(double(i) / parts));
        points.append(po);
    };
    for(int i = 1; i < line.size() - 1; i++)
    {
        const QPointF corner = line[i];
        const auto towards = [&](const QPointF &po)
        { return corner + (po - corner) * qMin(0.5, size / qMax(0.01, QLineF(corner, po).length())); };
        const QPointF start = towards(line[i - 1]), end = towards(line[i + 1]);
        lineTo(start);
        for(int j = 1; j <= pieces; j++)
        {
            const double t = double(j) / pieces;
            points.append(start * (1 - t) * (1 - t) + corner * 2 * t * (1 - t) + end * t * t);
        }
    }
    lineTo(line.last());
    return points;
}

// a wide arrow like in the icon, from (0, 0) to (length, 0). The tail can have a notch for the tip of an arrow
static QPolygonF blockArrow(const double &length, const bool &hasNotch = false)
{
    const double head = qMin(blockHead, length * 0.6),
                 side = blockWidth / 2,
                 wing = side * (1 + 0.9 * head / blockHead),
                 neck = length - head,
                 notch = hasNotch ? side * head / wing : 0;
    return rounded(QPolygonF({{notch, 0}, {0, side}, {neck, side}, {neck, side}, {neck, wing}, {length, 0}, {neck, -wing}, {neck, -side}, {neck, -side}, {0, -side}, {notch, 0}}), 2);
}

// the same along a part of a circle, see drawArcArrow(). The notch shows that it should be longer
static QPolygonF blockArcArrow(const QPointF &center, const double &rad, const double &start, const double &span)
{
    const QPolygonF arrow = blockArrow(fabs(span) * M_PI / 180 * rad + blockHead, fabs(span) >= structPainter::fullArc);
    QPolygonF bent;
    for(int i = 1; i < arrow.size(); i++)
    {
        const QLineF edge(arrow[i - 1], arrow[i]);
        const int parts = qCeil(edge.length() / 4);
        for(int j = 0; j < parts; j++)
        {
            const QPointF po = edge.pointAt(double(j) / parts);
            const double angle = start * M_PI / 180 + (span > 0 ? 1 : -1) * po.x() / rad;
            bent.append(center + QPointF(cos(angle), -sin(angle)) * (rad + po.y()));
        }
    }
    return bent;
}

// degrees of the arc of a moment, which is as long as the arrow of a force would be
static double arcAngle(const double &length)
{
    return qBound(-structPainter::fullArc, length / structPainter::momentRad * 180 / M_PI, structPainter::fullArc);
}

QList<QPolygonF> structPainter::blockArrows(const Load &l, const QLineF &line, const double &scale)
{
    const double angle = arcAngle(l.M() * scale);
    if(!l.isOnBeam())
        return {blockArcArrow(line.p1(), momentRad, 90 - angle / 2, angle)};

    const QPointF end = l.isLeft() ? line.p1() : line.p2();
    QTransform t = QTransform().translate(end.x(), end.y()).rotate(-line.angle()).translate(l.isLeft() ? 5 : -5, 0);
    if(l.has(Load::Phi))
    {
        const double gap = 12;
        return {t.map(blockArcArrow(QPointF(-momentRad - gap, 0), momentRad, -angle / 2, angle)),
                t.map(blockArcArrow(QPointF(momentRad + gap, 0), momentRad, 180 + angle / 2, -angle))};
    }
    // the second one is the first one turned around
    const QLineF P(QPointF(), QPointF(l.Px(), l.Pz()) * scale);
    t.rotate(-P.angle());
    const QPolygonF arrow = blockArrow(P.length()).translated(-P.length() / 2, 13);
    return {t.map(arrow), t.rotate(180).map(arrow)};
}

structPainter::structPainter(QPainter *painter, const QTransform &view, const Structure &structure) :
    trm(view), p(painter), tw(structure),
    scaleM(tw.scaleM()), scaleP(tw.scaleP()), scaleU(tw.scaleU())
{
}

QColor structPainter::color(Colin::Color c) const
{
    return viewPortSettings::instance().color(c);
}

QColor structPainter::loadColor(const Load &l) const
{
    return l.set() >= 0 ? tw.loadSet(l.set()).color() : color(Colin::C_Load1);
}

bool structPainter::setHalo(const bool &selected, const double &width)
{
    p->setPen(haloPen(color(Colin::C_Selection), width));
    p->setBrush(Qt::NoBrush);
    return selected;
}

// with space for the symbols and labels around it
bool structPainter::isVisible(const QRectF &r) const
{
    return p->transform().mapRect(r.normalized()).adjusted(-120, -120, 120, 120).intersects(p->window());
}

void structPainter::drawStruct(const Colin::Elements &toDraw_, const Result *highlighted_)
{
    toDraw = toDraw_;

    // every active combination is drawn, all over each other
    results = tw.activeResults();
    drawResults = !results.isEmpty();
    highlighted = results.removeOne(highlighted_) ? highlighted_ : nullptr;
    if(highlighted)
        results.append(highlighted); // on top of the others

    p->setRenderHint(QPainter::Antialiasing, viewPortSettings::instance().antialiasing());

    // loads
    tw.calculateShapes();
    if(toDraw.testFlag(Colin::nload))
    {
        const double opacity = p->opacity();
        for(int i = 0; i < tw.load_n(); i++)
        {
            // loads that don't act in the shown combination are faded
            p->setOpacity(tw.actsInActiveCombination(tw.load(i)) ? opacity : opacity * 0.3);

            const Load &l = tw.load(i);
            if(l.isDistributed())
                drawStLoad(l);
            else if(!l.isOnBeam())
                drawNodeLoad(l, trm.map(tw.node(l.at()).toQPointF()));
            else if(l.isTemperature())
                drawTemp(l, trm.map(tw.beam(l.at()).toQLineF()));
            else if(l.isDouble())
                drawDoubleLoad(l, trm.map(tw.beam(l.at()).toQLineF()));
        }
        p->setOpacity(opacity);
    }

    // the diagrams are below all their values and the beams
    if(drawResults)
    {
        const QList<diagram> diagrams = diagramsOf(tw, toDraw);
        for(int i = 0; i < tw.beam_n(); i++)
            for(const diagram &d : diagrams)
                drawDiagram(i, d);
        for(int i = 0; i < tw.beam_n(); i++)
            for(const diagram &d : diagrams)
                drawValues(i, d);
    }

    // beams
    for(int i = 0; i < tw.beam_n(); i++)
        drawBeam(tw.beam(i), i);
    if(toDraw.testFlag(Colin::u))
    {
        for(int i = 0; i < tw.beam_n(); i++)
            drawDeformed(tw.beam(i), i);
    }

    // nodes
    for(int i = 0; i < tw.node_n(); i++)
        drawNode(tw.node(i), i);
}

void structPainter::drawMoved(const Dof &d)
{
    p->setPen(roundPen(drawing::axisColor(d.direction % 3), lineWidth));
    p->setBrush(Qt::NoBrush);
    for(int i = 0; i < tw.beam_n(); i++)
    {
        const Beam &b = tw.beam(i);
        const bool left = b.leftNodeI() == d.node;
        if(d.beam != i && !left && b.rightNodeI() != d.node)
            continue;

        double v[6]; // of the ends of the beam
        for(int j = 0; j < 6; j++)
            v[j] = d.beam == i ? j == d.direction : tw.steps().beams[i].A[j][(left ? 0 : 3) + d.direction];

        // a displacement is as long as its arrow, a rotation is 1 rad
        const double l = b.l() * trm.m11();
        QPolygonF line;
        for(int j = 0; j <= roundness; j++)
        {
            const double x = double(j) / roundness, y = 1 - x;
            const double u = v[0] * y + v[3] * x,
                         w = v[1] * y * y * (1 + 2 * x) + v[4] * x * x * (1 + 2 * y),
                         turned = -v[2] * x * y * y + v[5] * x * x * y;
            line.append({x * l + u * dofLength, w * dofLength + turned * l});
        }
        p->save();
        toBeam(b);
        p->drawPolyline(line);
        p->restore();
    }
}

// degrees of freedom are arrows in their positive direction
void structPainter::drawMarks(const calculationMarks &marks)
{
    setHalo(true, 5 * beamWidth);
    for(const int &i : marks.beams)
        p->drawLine(trm.map(tw.beam(i).toQLineF()));
    const QList<Dof> dofs = marks.dofs();
    QSet<int> nodes; // each one only once, the halo is transparent
    for(const Dof &d : dofs)
        if(d.beam < 0)
            nodes.insert(d.node);
    for(const int &i : nodes)
        p->drawEllipse(trm.map(tw.node(i).toQPointF()), 2 * nodeRad, 2 * nodeRad);

    if(marks.stiffness)
        for(const Dof &d : marks.displacements)
            drawMoved(d);

    for(const Dof &d : dofs)
    {
        p->setPen(roundPen(marks.unstable ? QColor(240, 140, 0) : drawing::axisColor(d.direction % 3), beamWidth));
        QStringList names;
        if(marks.forces.contains(d))
            names << notebook::symbol(d.symbol(true), d.index(true));
        if(marks.displacements.contains(d))
            names << notebook::symbol(d.symbol(), d.index());
        const QString name = names.join(", ");
        const double gap = 8;
        p->save();
        if(d.beam < 0)
        {
            const Node &n = tw.node(d.node);
            p->translate(trm.map(n.toQPointF()));
            p->rotate(n.hasSupport() ? n.angle() * 180 / M_PI : 0);
        }
        else
        {
            const Beam &b = tw.beam(d.beam);
            const bool left = d.direction < 3;
            p->translate(trm.map((left ? b.leftNode() : b.rightNode()).toQPointF()));
            p->rotate(b.angle() * 180 / M_PI);
            p->translate(left ? 2 * gap : -2 * gap, 0); // on its side of the hinge
        }
        if(d.direction % 3 == 2)
        {
            drawArcArrow(p, QPointF(0, 0), dofLength / 2, -60, 120, headLength);
            drawLabel(QPointF(dofLength / 2 + 4, 0), QPointF(1, 0), name);
        }
        else
        {
            const QPointF axis = d.direction % 3 == 0 ? QPointF(1, 0) : QPointF(0, 1);
            drawing::drawArrow(p, axis * gap, axis * dofLength, headLength);
            drawLabel(axis * (dofLength + 4), axis, name);
        }
        p->restore();
    }
}

// Upright text in the color of the pen. side tells where it is as seen from po:
// -1, 0 or 1 in both directions. A number of a node or a beam has a frame,
// everything else belongs to the calculation and is HTML.
void structPainter::drawLabel(const QPointF &po, const QPointF &side, const QString &text, const double &frameRad)
{
    p->save();
    QRectF box(QPointF(), notebook::size(text, p->font()));
    box.adjust(-3, 0, 3, 0);
    if(box.width() < box.height())
        box.setWidth(box.height());

    // the edge of the box touches po
    const double angle = atan2(p->transform().m12(), p->transform().m11()) * 180 / M_PI;
    const QPointF d = QTransform().rotate(angle).map(side) / 2;
    const double max = 2 * qMax(fabs(d.x()), fabs(d.y()));
    box.moveCenter(QPointF(d.x() * box.width(), d.y() * box.height()) / max);

    p->translate(po);
    p->rotate(-angle);
    const QPen pen = p->pen();
    p->setPen(frameRad > 0 ? QPen(faded(pen.color(), 110), thinWidth) : Qt::NoPen);
    p->setBrush(faded(color(Colin::C_Background), 210));
    p->drawRoundedRect(box, frameRad, frameRad);
    p->setPen(pen);
    notebook::draw(p, box, text);
    p->restore();
}

// a disc with a gap around it
void structPainter::drawDot(const QPointF &po, const double &rad, const QColor &c)
{
    p->setPen(Qt::NoPen);
    p->setBrush(color(Colin::C_Background));
    p->drawEllipse(po, rad + lineWidth, rad + lineWidth);
    p->setBrush(c);
    p->drawEllipse(po, rad, rad);
}

// the handle of a load in the color of the pen
void structPainter::drawHotSpot(const QPointF &po)
{
    p->setBrush(color(Colin::C_Load2));
    p->drawEllipse(po, hotSpotRad, hotSpotRad);
}

void structPainter::drawNode(const Node &n, const int &i)
{
    const QPointF po = trm.map(n.toQPointF());
    const bool isMoved = drawResults && toDraw.testFlag(Colin::u);
    if(!isMoved && !n.hasSupport() && !isVisible(QRectF(po, po))) // the reactions can be long
        return;
    if(n.hasSupport())
        drawSupport(n.support(), po, isMoved);

    if(setHalo(n.isSelected()))
        p->drawEllipse(po, nodeRad, nodeRad);
    const QColor c = color(isMoved ? Colin::C_NodeRef : Colin::C_Node);
    drawDot(po, nodeRad, c);
    p->setPen(c);
    // not on a support
    if(toDraw.testFlag(Colin::numbers))
        drawLabel(po + (n.hasSupport() ? QPointF(22, 0) : QPointF(6, 6)), QPointF(1, 1), QString::number(i), 8);

    if(isMoved)
    {
        foreach(const Result *res, results)
        {
            const QPointF moved = po + QPointF(res->nodes.at(i).u, res->nodes.at(i).w) * trm.m11() * scaleU;
            if(n.hasSupport())
                drawSupport(n.support(), moved, isPale(res));
            drawDot(moved, nodeRad, color(isPale(res) ? Colin::C_NodeRef : Colin::C_Node));
        }
    }

    if(drawResults && toDraw.testFlag(Colin::support) && n.hasSupport())
        drawReactions(i, po);
}

// One arrow for all active combinations, or two if they have opposite directions
void structPainter::drawReactions(const int &node, const QPointF &po)
{
    p->setPen(roundPen(color(Colin::C_Reaction), lineWidth));

    const struct
    {
        QString index;
        double NodeResult::*value;
        QPointF axis; // null for the moment
        Unit unit;
    } reactions[] = {{"x", &NodeResult::ax, QPointF(1, 0), unitSettings::instance().force()},
                     {"z", &NodeResult::az, QPointF(0, 1), unitSettings::instance().force()},
                     {QChar(0x03C6), &NodeResult::am, QPointF(), unitSettings::instance().moment()}};
    for(const auto &r : reactions)
    {
        const auto [min, max] = range(results, [&](const Result &result)
                                      { return result.nodes.at(node).*r.value; });
        const auto text = [&](const QString &which, const double &value)
        { return notebook::symbol("A", r.index + which) + " = " + notebook::typeset(r.unit.text(value)); };
        const bool same = r.unit.number(min) == r.unit.number(max),
                   opposite = min < 0 && max > 0 && !r.unit.isZero(min) && !r.unit.isZero(max);
        for(const double &value : {qMin(min, 0.), qMax(max, 0.)})
        {
            if(r.unit.isZero(value))
                continue;
            QPointF end, side;
            if(r.axis.isNull())
            {
                const double angle = arcAngle(value * scaleM * trm.m11());
                drawArcArrow(p, po, momentRad, -90 - angle / 2, angle, headLength);
                side = QPointF(value > 0 ? 1 : -1, 1); // at the head
                end = po + side * momentRad * M_SQRT1_2;
            }
            else
            {
                side = value > 0 ? -r.axis : r.axis;
                const QPointF tip = po + side * 30; // the support is in between
                const double length = fabs(value) * scaleP * trm.m11();
                drawing::drawArrow(p, tip + side * length, tip, headLength);
                end = tip + side * (qMax(length, headLength) + 4);
            }
            if(same)
                drawLabel(end, side, text("", value));
            else if(opposite)
                drawLabel(end, side, value > 0 ? text(",max", max) : text(",min", min));
            else
                drawLabel(end, side, text(",min", min) + "<br>" + text(",max", max));
        }
    }
}

void structPainter::drawSupport(const Support &b, const QPointF &po, bool refconf)
{
    QColor c = color(refconf ? Colin::C_SupportRef : Colin::C_Support);
    if(b.isSelected() && !refconf)
        c = color(Colin::C_Selection);
    p->setPen(roundPen(c, lineWidth));
    p->setBrush(Qt::NoBrush);
    drawSupport(p, b, po);
}

void structPainter::drawSupport(QPainter *p, const Support &b, const QPointF &po)
{
    p->save();
    p->translate(po);
    p->rotate(b.angle() * 180 / M_PI);

    switch(b.simpleform())
    {
    case Support::X:
        drawHBear(p, QPointF(0, 0));
        break;
    case Support::Z:
        drawVBear(p, QPointF(0, 0));
        break;
    case Support::Phi:
        drawMBear(p, QPointF(0, 0));
        break;
    case Support::XZ:
        drawHVBear(p, QPointF(0, 0));
        break;
    case Support::XPhi:
        drawHMBear(p, QPointF(0, 0));
        break;
    case Support::ZPhi:
        drawVMBear(p, QPointF(0, 0));
        break;
    case Support::XZPhi:
        drawHVMBear(p, QPointF(0, 0));
        break;
    }

    if(b.form().testFlag(Support::fx))
    {
        drawHSpring(p, QPointF(0, 0));
    }
    if(b.form().testFlag(Support::fz))
    {
        drawVSpring(p, QPointF(0, 0));
    }
    if(b.form().testFlag(Support::fphi))
    {
        drawMSpring(p, QPointF(0, 0));
    }

    p->restore();
}

// one color on each side of the beam
static QLinearGradient bothColors(const QColor &positive, const QColor &negative)
{
    QLinearGradient grad(0, 0.5, 0, -0.5);
    grad.setColorAt(0, positive);
    grad.setColorAt(1, negative);
    return grad;
}

void structPainter::drawLines(const int &i, const diagram &d, const QList<const Result *> &lines, const int &lineAlpha, const int &areaAlpha)
{
    const double l = tw.beam(i).l();
    const QColor cp = color(d.positive), cm = color(d.negative);

    // the areas are filled together, otherwise the color gets darker where they overlap
    QPainterPath area;
    area.setFillRule(Qt::WindingFill);
    for(const Result *r : lines)
    {
        QPainterPath line;
        line.moveTo(0, 0);
        double x = 0;
        for(int j = 0; j <= roundness; j++)
        {
            line.lineTo(QPointF(x, (r->beams.at(i).get()->*d.value)(x)*d.scale) * trm.m11());
            x += l / roundness;
        }
        line.lineTo(l * trm.m11(), 0);
        area.addPath(line);
    }
    if(!isVisible(area.boundingRect()))
        return;
    p->setPen(QPen(bothColors(faded(cp, lineAlpha), faded(cm, lineAlpha)), lineWidth, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p->setBrush(bothColors(faded(cp, areaAlpha), faded(cm, areaAlpha)));
    p->drawPath(area);
}

void structPainter::drawDiagram(const int &i, const diagram &d)
{
    p->save();
    toBeam(tw.beam(i));
    if(highlighted)
    {
        drawLines(i, d, results.first(results.size() - 1), 70, 15);
        drawLines(i, d, {highlighted}, 255, 100);
    }
    else
        drawLines(i, d, results, 255, 50);
    p->restore();
}

// at the ends and at the extremes
void structPainter::drawValues(const int &i, const diagram &d)
{
    const QList<const Result *> withValues = highlighted ? QList{highlighted} : results;
    const double l = tw.beam(i).l();
    p->save();
    toBeam(tw.beam(i));
    const auto valueAt = [&](const int &k, const double &x)
    { return (withValues.at(k)->beams.at(i).get()->*d.value)(x); };
    for(int k = 0; k < withValues.size(); k++)
    {
        QList<double> toW;
        toW << 0;
        for(const double &x : (*withValues.at(k)->beams.at(i)).*d.extremes)
            toW << (qFuzzyIsNull(x) ? 0 : x);
        toW << l;

        QList<double> done;
        foreach(const double &x, toW)
        {
            const double value = valueAt(k, x);
            if(!(x >= 0 && x <= l) || done.contains(x) || d.unit.isZero(value))
                continue;
            done.append(x);

            // only the outermost line gets the value
            bool hidden = false;
            for(int j = 0; j < withValues.size() && !hidden; j++)
            {
                const double other = valueAt(j, x);
                if(fabs(other - value) <= 1e-9 * fabs(value))
                    hidden = (j < k);
                else
                    hidden = (value > 0 ? other > value : other < value);
            }
            if(hidden)
                continue;

            // the values at the ends are above their own beam, not above the next one
            const QPointF side(x == 0 ? 1 : (x == l ? -1 : 0), value > 0 ? 1 : -1);
            const QPointF po = QPointF(x, value * d.scale) * trm.m11();
            const QColor c = color(value > 0 ? d.positive : d.negative);
            drawDot(po, 2, c);
            p->setPen(c);
            drawLabel(po + QPointF(0, 4 * side.y()), side, notebook::typeset(d.unit.number(value)));
        }
    }
    p->restore();
}

// from here on x is along the beam and 0 at its left node
void structPainter::toBeam(const Beam &s)
{
    p->translate(trm.map(s.leftNode().toQPointF()));
    p->rotate(s.angle() * 180.0 / M_PI);
}

void structPainter::drawDeformed(const Beam &s, const int &i)
{
    const double dx = s.l() / roundness;
    p->save();
    toBeam(s);
    foreach(const Result *res, results)
    {
        const QColor c = color(isPale(res) ? Colin::C_BeamRef : Colin::C_Beam);
        const BeamResult &b = *res->beams.at(i);
        const auto moved = [&](const double &x)
        { return (QPointF(x, 0) + QPointF(b.u(x), b.w(x)) * scaleU) * trm.m11(); };

        // the line is between the joints, it is longer than the undeformed beam
        const QLineF left(moved(0), moved(dx)),
            right(moved(s.l()), moved(s.l() - dx));
        const double xl = drawJoints(s, Beam::Nl, left, c) * dx / left.length(),
                     xr = drawJoints(s, Beam::Nr, right, c) * dx / right.length();
        if(xl + xr >= s.l()) // no room between the joints
            continue;
        QPolygonF line;
        for(int j = 0; j <= roundness; j++)
            line.append(moved(xl + (s.l() - xl - xr) * j / roundness));
        p->setPen(QPen(c, beamWidth, Qt::SolidLine, Qt::FlatCap, Qt::BevelJoin));
        if(isVisible(line.boundingRect()))
            p->drawPolyline(line);
    }
    p->restore();
}

// The joints at one end of a beam, first is Nl or Nr. The line is from this end into the beam.
// Returns how much space the joints need.
double structPainter::drawJoints(const Beam &s, const int &first, const QLineF &line, const QColor &c)
{
    const int N = first, Q = first + 1, M = first + 2;
    if(!toDraw.testFlag(Colin::joint) || (!s.joint(N) && !s.joint(Q) && !s.joint(M)))
        return 0;

    p->save();
    p->setPen(roundPen(c, lineWidth));
    p->setBrush(color(Colin::C_Background));
    p->translate(line.p1());
    p->rotate(-line.angle());
    if(first == Beam::Nr) // the right end is a mirrored left end
        p->scale(1, -1);

    double x = nodeRad + lineWidth; // next to the node
    if(s.joint(M))
    {
        const double rad = 5;
        p->drawEllipse(QPointF(x + rad, 0), rad, rad);
        if(s.spring(M))
            p->drawArc(QRectF(x - 4, -rad - 4, 2 * rad + 8, 2 * rad + 8), 0, 180 * 16);
        x += 2 * rad;
    }
    if(s.spring(Q))
    {
        const double w = 12, h = 10;
        p->drawPolyline(QPolygonF({{x, 0}, {x, h}, {x + w / 2, h}}));
        p->drawPolyline(zigzag(QPointF(x + w / 2, h), QPointF(x + w / 2, -h), w / 2 - 2, 4));
        p->drawPolyline(QPolygonF({{x + w / 2, -h}, {x + w, -h}, {x + w, 0}}));
        x += w;
    }
    else if(s.joint(Q))
    {
        const double w = 5, h = 8;
        p->drawLine(QPointF(x, -h), QPointF(x, h));
        p->drawLine(QPointF(x + w, -h), QPointF(x + w, h));
        x += w;
    }
    if(s.spring(N))
    {
        const double w = 16;
        p->drawPolyline(zigzag(QPointF(x, 0), QPointF(x + w, 0), 6, 4));
        x += w;
    }
    else if(s.joint(N))
    {
        // the beam slides in a sleeve
        const double w = 12, h = 5;
        p->drawPolyline(QPolygonF({{x + w, -h}, {x, -h}, {x, h}, {x + w, h}}));
        x += 4;
    }
    p->restore();
    return x;
}

void structPainter::drawBeam(const Beam &s, const int &i)
{
    if(!isVisible(trm.mapRect(QRectF(s.leftNode().toQPointF(), s.rightNode().toQPointF()))))
        return;
    const bool isRef = drawResults && toDraw.testFlag(Colin::u); // the deformed beam is the important one
    const QColor c = color(isRef ? Colin::C_BeamRef : Colin::C_Beam);

    const double len = s.l() * trm.m11();
    p->save();
    toBeam(s);

    const QLineF line(0, 0, len, 0);
    if(setHalo(s.isSelected()))
        p->drawLine(line);
    const double xl = drawJoints(s, Beam::Nl, line, c),
                 xr = drawJoints(s, Beam::Nr, QLineF(line.p2(), line.p1()), c);

    p->setPen(QPen(c, isRef ? lineWidth : beamWidth, Qt::SolidLine, Qt::FlatCap));
    if(xl + xr < len)
        p->drawLine(QPointF(xl, 0), QPointF(len - xr, 0));

    if(len > 80)
    {
        // the side where a positive moment pulls
        p->setPen(QPen(c, thinWidth, Qt::DashLine));
        p->drawLine(QPointF(len * 0.2, 5.5), QPointF(len * 0.8, 5.5));
        if(toDraw.testFlag(Colin::numbers))
            drawLabel(QPointF(len / 2, 9), QPointF(0, 1), QString::number(i), 3);
    }

    p->restore();
}

// wide arrows side by side like in the icon, each one covers the edge of the next one.
// Their axes are the beam and the load, only the heads are straight as long as there is room
void structPainter::drawStLoad(const Load &l)
{
    QPolygonF shape = trm.map(l.shape());
    if(!isVisible(shape.boundingRect()))
        return;
    const QPointF d(sin(l.angle()), cos(l.angle())), normal(d.y(), -d.x());
    const double along = QPointF::dotProduct(shape[3] - shape[0], d),
                 across = fabs(QPointF::dotProduct(shape[3] - shape[0], normal));

    // a load along its beam has no room side by side, its arrows follow each other
    const bool inLine = across <= fabs(along) * 0.1;
    double first = QLineF(shape[0], shape[1]).length(), last = QLineF(shape[3], shape[2]).length();
    const bool sloped = fabs(along) > across * 0.1;
    // the load points to the next arrow, or the next one is bigger
    if(sloped ? along < 0 : first > last)
    {
        std::reverse(shape.begin(), shape.end());
        std::swap(first, last);
    }
    const auto length = [&](const double &xi)
    { return first * (1 - xi) + last * xi; };

    const double max = qMax(first, last);
    if(qMin(max, across + fabs(along)) < 0.1) // too small for arrows
        return drawHotSpot(trm.map(l.hotSpot()));
    const int count = qBound(5., inLine ? fabs(along) / (max + 20) : across / qMax(max / 3, 15.), 100.);
    const QPointF base = shape[3] - shape[0],
                  side = inLine ? normal * 5 : base / count / 2; // from the middle of an arrow to the edge of its body
    const double width = 2 * fabs(QPointF::dotProduct(side, normal)),
                 maxHead = width * 0.8,
                 round = width * 0.16;

    QPainterPath area;
    QList<QPolygonF> lines;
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
        const auto body = [&](const double &x, const double &y)
        { return tip + bodySide * x - d * y; };
        const auto atHead = [&](const double &x)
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
        lines.append(rounded(line, round));
        edge = QLineF(tip, rightWing);

        if(inLine)
            area.addPolygon(lines.last());
        else if(i == 0)
            outline << tip + (leftWing - tip) / wing << leftWing << leftNeck << leftNeck << shape[1];
        if(!inLine && i == count - 1)
            outline << shape[2] << rightNeck << rightNeck << rightWing << tip + (rightWing - tip) / wing << shape[3];
    }
    if(!inLine)
        area.addPolygon(rounded(outline, round));

    if(setHalo(l.isSelected()))
        p->drawPath(area);
    for(int i = 1; i < count && !inLine; i++) // the edge at the beam has no halo, see also rounded()
        area.lineTo(shape[3] - base * i / count);
    const QColor c = loadColor(l);
    p->fillPath(area, faded(c, 45));
    p->setPen(QPen(c, lineWidth, Qt::SolidLine, Qt::FlatCap, Qt::MiterJoin));
    for(const QPolygonF &line : lines)
        if(isVisible(line.boundingRect()))
            p->drawPolyline(line);

    drawHotSpot(trm.map(l.hotSpot()));
}

// arrows in the color of the load
void structPainter::drawBlocks(const Load &l, const QList<QPolygonF> &arrows)
{
    if(!isVisible(arrows.first().boundingRect()))
        return;
    if(setHalo(l.isSelected()))
        for(const QPolygonF &arrow : arrows)
            p->drawPolygon(arrow);
    const QColor c = loadColor(l);
    p->setPen(QPen(c, lineWidth, Qt::SolidLine, Qt::FlatCap, Qt::MiterJoin)); // its corners are already round
    p->setBrush(faded(c, 45));
    for(const QPolygonF &arrow : arrows)
        p->drawPolygon(arrow);
}

void structPainter::drawNodeLoad(const Load &l, const QPointF &po)
{
    if(l.typ() == Load::nodeLoad)
        drawLoad(l, po);
    else if(l.typ() == Load::moment)
        drawBlocks(l, blockArrows(l, QLineF(po, po), scaleM * trm.m11()));
    else
        drawDisplacement(l, po);
}

// a thin arrow to where the node goes
void structPainter::drawDisplacement(const Load &l, const QPointF &po)
{
    const QPointF tip = po + QPointF(l.Px(), l.Pz()) * scaleU * trm.m11();
    const double length = QLineF(po, tip).length(),
                 angle = arcAngle(l.M() * rotationScale(scaleU));
    const auto draw = [&](const double &head)
    {
        if(l.has(Load::Phi))
            drawArcArrow(p, po, momentRad, 90 - angle / 2, angle, head);
        else if(length > hotSpotRad)
            drawing::drawArrow(p, po, tip - (tip - po) * hotSpotRad / length, qMin(head, length - hotSpotRad));
    };
    if(setHalo(l.isSelected()))
        draw(0);
    p->setPen(roundPen(loadColor(l), lineWidth));
    draw(headLength);
    if(!l.has(Load::Phi))
        drawHotSpot(tip);
}

void structPainter::drawLoad(const Load &l, const QPointF &po)
{
    const QLineF P(po - QPointF(l.Px(), l.Pz()) * scaleP * trm.m11(), po);
    const double gap = nodeRad + 3; // the node does not cover the head

    const QTransform t = QTransform().translate(P.x1(), P.y1()).rotate(-P.angle());
    drawBlocks(l, {t.map(blockArrow(qMax(P.length() - gap, P.length() / 2)))});
    drawHotSpot(P.p1());
}

void structPainter::drawTemp(const Load &l, const QLineF &line)
{
    if(!isVisible(QRectF(line.p1(), line.p2())))
        return;
    const QColor hot(224, 72, 62), cold(59, 130, 246);
    const double w = 16;

    QLinearGradient grad(0, w, 0, -w);
    grad.setColorAt(0, Qt::transparent);
    grad.setColorAt(1, Qt::transparent);
    if(l.typ() == Load::tempChange)
        grad.setColorAt(0.5, faded(l.Px() > 0 ? hot : cold, 130));
    else // tempDiffrence
    {
        grad.setColorAt(0.49999, faded(hot, 130));
        grad.setColorAt(0.50001, faded(cold, 130));
    }

    p->save();
    p->translate(line.p1());
    p->rotate(-line.angle());
    p->fillRect(QRectF(0, -w, line.length(), 2 * w), grad);
    p->restore();

    if(line.length() > 100) // only if the beam is long enough
        drawThermometer(p, QRect((line.p1() / 2 + line.p2() / 2).toPoint() - QPoint(20, 100), QSize(40, 100)),
                        (l.typ() == Load::tempChange) ? l.Px() : l.Pz(), color(Colin::C_Beam), l.isSelected());
}

void structPainter::drawDoubleLoad(const Load &l, const QLineF &line)
{
    Q_ASSERT(l.isDouble());
    drawBlocks(l, blockArrows(l, line, (l.has(Load::Phi) ? scaleM : scaleP) * trm.m11()));
}

void structPainter::drawThermometer(QPainter *p, const QRect &boundingRect, const double &value, const QColor &ink, const bool &hasFocus, double *max, double *min)
{
    const double rad = 25;
    const double w = 24;
    const double h = 130;

    // without limits it is filled to 3/4 above 0 and to 1/4 below it
    const double range = value == 0 ? 1 : fabs(value);
    const double dMax = max ? *max : range * (value > 0 ? 1.5 : 0.5);
    const double dMin = min ? *min : range * (value > 0 ? -0.5 : -1.5);

    const auto height = [&](const double &d)
    { return rad + (d - dMin) * (h - rad - w / 2) / (dMax - dMin); };

    // a tube with a bulb at its end
    const auto thermo = [](const double &rad, const double &w, const double &h)
    {
        const double neck = asin(w / 2 / rad) * 180 / M_PI;
        QPainterPath path(QPointF(w / 2, -sqrt(rad * rad - w * w / 4)));
        path.arcTo(QRectF(-rad, -rad, 2 * rad, 2 * rad), 90 - neck, 2 * neck - 360);
        path.arcTo(QRectF(-w / 2, -h, w, w), 180, -180);
        path.closeSubpath();
        return path;
    };

    p->save();
    p->resetTransform();
    const double scale = qMin(boundingRect.width() / (2 * rad + 12), boundingRect.height() / (h + rad + 12));
    p->translate(boundingRect.x() + boundingRect.width() / 2,
                 boundingRect.y());
    p->scale(scale, scale);
    p->translate(0, h + 6);

    const viewPortSettings &vS = viewPortSettings::instance();
    p->setPen(QPen(hasFocus ? vS.color(Colin::C_Selection) : ink, lineWidth / scale));
    p->setBrush(vS.color(Colin::C_Background));
    p->drawPath(thermo(rad, w, h));
    p->fillPath(thermo(rad - 5, w - 10, height(value)), value > 0 ? QColor(224, 72, 62) : QColor(59, 130, 246));

    if(max != 0)
        *max = (p->transform().map(QPointF(0, -h))).y();
    if(min != 0)
        *min = (p->transform().map(QPointF(0, -rad))).y();

    QFont bigger = p->font();
    bigger.setPointSizeF(bigger.pointSizeF() / scale);
    p->setFont(bigger);
    p->setPen(QPen(ink, thinWidth / scale));

    const auto mark = [&](const double &d)
    {
        // not next to the text, there it looks like a minus
        p->drawLine(QPointF(-w / 2, -height(d)), QPointF(-w / 2 + 5, -height(d)));
        p->drawText(QRectF(w / 2 + 3, -height(d), 0, 0), Qt::AlignVCenter | Qt::AlignLeft | Qt::TextDontClip, unitSettings::instance().shortText(d));
    };
    if(min != 0)
        mark(dMin);
    if(max != 0)
        mark(dMax);
    if(max != 0 && min != 0 && dMin < 0 && dMax > 0)
        mark(0);
    mark(value);

    p->restore();
}

void structPainter::drawHSpring(QPainter *p, const QPointF &po)
{
    const double length = 40, end = 8;
    const QPointF wall = po - QPointF(length, 0);
    p->drawLine(po, po - QPointF(end, 0));
    p->drawPolyline(zigzag(po - QPointF(end, 0), wall + QPointF(end, 0), 7, 6));
    p->drawLine(wall + QPointF(end, 0), wall);
    drawHBear(p, wall);
}

void structPainter::drawMSpring(QPainter *p, const QPointF &po)
{
    // a spiral from the node to the ground, between the beams and the other springs
    const double rad = 20, turns = 1.875;
    QPolygonF spiral;
    for(int i = 0; i <= 60; i++)
    {
        const double xi = i / 60.;
        const double angle = 2 * M_PI * turns * xi;
        spiral.append(po + QPointF(cos(angle), sin(angle)) * rad * xi);
    }
    p->drawPolyline(spiral);
    p->save();
    p->translate(spiral.last());
    p->rotate(-135);
    drawGround(p, QPointF(0, 0));
    p->restore();
}

void structPainter::drawMBear(QPainter *p, const QPointF &po)
{
    p->drawPolyline(QPolygonF({po + QPointF(14, 0), po + QPointF(-10, 0), po + QPointF(-10, 20)}));
    p->save();
    p->translate(po + QPointF(-14, 10));
    p->rotate(90);
    drawGround(p, QPointF(0, 0));
    p->restore();
}

void structPainter::drawHVMBear(QPainter *p, const QPointF &po, bool space)
{
    if(space)
        p->drawLine(po + QPointF(-14, 0), po + QPointF(14, 0));
    drawGround(p, po + QPointF(0, space ? 4 : 0));
}

void structPainter::drawHVBear(QPainter *p, const QPointF &po, bool space)
{
    const double h = 15;
    p->drawPolygon(QPolygonF({po, po + QPointF(-10, h), po + QPointF(10, h)}));
    drawGround(p, po + QPointF(0, h + (space ? 4 : 0)));
}

void structPainter::drawGround(QPainter *p, const QPointF &po)
{
    const double w = 20;
    QPainterPath ground(QPointF(-w, 0)); // rounded off at the bottom
    ground.lineTo(w, 0);
    ground.cubicTo(15, 6, 5, 8, 0, 10);
    ground.cubicTo(-5, 12, -15, 4, -w, 0);

    p->save();
    p->translate(po);
    p->drawLine(QPointF(-w, 0), QPointF(w, 0));
    p->setClipPath(ground, Qt::IntersectClip);
    for(double x = -w; x <= w; x += 5)
        p->drawLine(QPointF(x, 0), QPointF(x - 12, 12));
    p->restore();
}
