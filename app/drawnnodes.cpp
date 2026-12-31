// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "drawnstructure.h"

#include <QtMath>

#include "loadshapes.h"
#include "notebook.h"
#include "unitsettings.h"

// supports

static void addLine(QPainterPath *path, const QList<QPointF> &points)
{
    path->addPolygon(points);
}

static QPainterPath ground(double y = 0)
{
    QPainterPath path;
    addLine(&path, {{-20, y}, {20, y}});
    for(const QPointF &p : {QPointF(-15, 2.2), QPointF(-10, 4.4), QPointF(-5, 6.4), QPointF(0, 8.2), QPointF(5, 9.8), QPointF(10, 10), QPointF(15, 7.4), QPointF(20, 2)})
        addLine(&path, {{p.x(), y}, {p.x() - p.y(), y + p.y()}});
    return path;
}

static QPainterPath spring() // downwards
{
    QPainterPath path = ground(59);
    addLine(&path, {{0, 0}, {0, 8}, {7, 10}, {-7, 14}, {7, 18}, {-7, 22}, {7, 26}, {-7, 30}, {0, 32}, {0, 40}, {-10, 55}, {10, 55}, {0, 40}});
    return path;
}

// Around the node. Where it is not fixed it slides along the ground
static QPainterPath symbol(const Support::supports &form)
{
    const bool x = form.testFlag(Support::X), z = form.testFlag(Support::Z), phi = form.testFlag(Support::Phi);
    const double gap = x && z ? 0 : 4;
    const QTransform toLeft = QTransform().rotate(90);
    QPainterPath path;
    if((x || z) && phi)
    {
        path = ground(gap);
        addLine(&path, {{-14, 0}, {14, 0}});
    }
    else if(x || z)
    {
        path = ground(15 + gap);
        addLine(&path, {{0, 0}, {-10, 15}, {10, 15}, {0, 0}});
    }
    else if(phi)
    {
        path = QTransform::fromTranslate(-14, 10).rotate(90).map(ground());
        addLine(&path, {{14, 0}, {-10, 0}, {-10, 20}});
    }
    if(x && !z)
        path = toLeft.map(path);

    if(form.testFlag(Support::fx))
        path.addPath(toLeft.map(spring()));
    if(form.testFlag(Support::fz))
        path.addPath(spring());
    if(form.testFlag(Support::fphi)) // a spiral between the beams and the other springs
    {
        QList<QPointF> spiral;
        for(int i = 0; i <= 60; i++)
            spiral.append(QPointF(cos(M_PI * i / 16), sin(M_PI * i / 16)) * i / 3);
        addLine(&path, spiral);
        path.addPath(QTransform::fromTranslate(spiral.last().x(), spiral.last().y()).rotate(-135).map(ground()));
    }
    return path;
}

static void addNode(shapeLayers *d, const Node &n, const QPointF &place, bool isReference)
{
    if(n.hasSupport())
    {
        const Support &support = n.support();
        const QColor c = color(isReference ? Colin::C_SupportRef : support.isSelected() ? Colin::C_Selection
                                                                                        : Colin::C_Support);
        const QTransform t = QTransform::fromTranslate(place.x(), place.y()).rotateRadians(support.angle());
        (*d)[isReference ? ReferenceSupports : Supports].addLine(t.map(symbol(support.form())), lineWidth, c);
    }
    shapeList *nodes = &(*d)[isReference ? ReferenceNodes : Nodes];
    nodes->addDot(place, nodeRadius + lineWidth, color(Colin::C_Background));
    nodes->addDot(place, nodeRadius, color(isReference ? Colin::C_NodeRef : Colin::C_Node));
}

// reactions

static void addReaction(shapeLayers *d, const shownStructure &s, const QPointF &node, int direction, double value, const QString &text)
{
    const QColor c = color(Colin::C_Reaction), background = color(Colin::C_Background);
    const int sign = value > 0 ? 1 : -1;
    const double length = fabs(value) * (direction == 2 ? s.tw.scaleM() : s.tw.scaleP()) * s.zoom(); // the arc of a moment is as long as the arrow of a force
    if(direction == 2)
    {
        const double angle = arcAngle(length) * sign;
        addArcArrow(&(*d)[Reactions], node, momentRadius, -90 - angle / 2, angle, lineWidth, c); // its middle is below the node
        const QPointF side(sign, 1);                                                             // at the head
        (*d)[Labels].addLabel(node + side * momentRadius * M_SQRT1_2, side, text, c, background);
        return;
    }
    const QPointF side = (direction == 0 ? QPointF(-1, 0) : QPointF(0, -1)) * sign; // where the arrow comes from
    const QPointF tip = node + side * 30;                                           // the support is in between
    const double whole = qMax(length, arrowHead);
    (*d)[Reactions].addArrow(tip + side * whole, tip, lineWidth, c);
    (*d)[Labels].addLabel(tip + side * (whole + 4), side, text, c, background);
}

// One arrow for all active combinations, or two if they have opposite directions
static void addReactions(shapeLayers *d, const shownStructure &s, int node)
{
    const unitSettings &units = unitSettings::instance();
    const struct
    {
        QString index;
        double NodeResult::*value;
        Unit unit;
    } reactions[] = {{"x", &NodeResult::ax, units.force()},
                     {"z", &NodeResult::az, units.force()},
                     {QChar(0x03C6), &NodeResult::am, units.moment()}};

    const QPointF place = s.toPixels.map(s.tw.node(node).toQPointF());
    for(int direction = 0; direction < 3; direction++)
    {
        const auto &r = reactions[direction];
        const auto [min, max] = range(s.results(), [&](const Result &result)
                                      { return result.nodes.at(node).*r.value; });
        const auto text = [&](const QString &which, const double &value)
        { return notebook::symbol("A", r.index + which) + " = " + notebook::typeset(r.unit.text(value)); };
        const bool same = r.unit.number(min) == r.unit.number(max),
                   opposite = min < 0 && max > 0 && !r.unit.isZero(min) && !r.unit.isZero(max);
        for(const double &value : {qMin(min, 0.), qMax(max, 0.)})
        {
            if(r.unit.isZero(value))
                continue;
            const QString label = same ? text("", value) : !opposite ? text(",min", min) + "<br>" + text(",max", max)
                                                       : value > 0   ? text(",max", max)
                                                                     : text(",min", min);
            addReaction(d, s, place, direction, value, label);
        }
    }
}

void addNodes(shapeLayers *d, const shownStructure &s)
{
    for(int i = 0; i < s.tw.node_n(); i++)
    {
        const Node &n = s.tw.node(i);
        const QPointF place = s.toPixels.map(n.toQPointF());
        addNode(d, n, place, s.isDeformed());
        if(n.isSelected())
            (*d)[NodeHalos].addDot(place, nodeRadius + 5, halo());
        if(s.elements.testFlag(Colin::numbers))
            (*d)[Labels].addLabel(place + (n.hasSupport() ? QPointF(22, 0) : QPointF(6, 6)), {1, 1}, QString::number(i),
                                  color(s.isDeformed() ? Colin::C_NodeRef : Colin::C_Node), color(Colin::C_Background), 8);
        if(s.isDeformed())
            for(const Result *result : s.results())
            {
                const NodeResult &r = result->nodes.at(i);
                addNode(d, n, place + QPointF(r.u, r.w) * s.tw.scaleU() * s.zoom(), s.isPale(result));
            }
        if(n.hasSupport() && s.elements.testFlag(Colin::support) && !s.results().isEmpty())
            addReactions(d, s, i);
    }
}
