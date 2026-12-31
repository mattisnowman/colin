// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "drawnstructure.h"

#include <QSet>
#include <QtMath>

#include "notebook.h"

const double dofLength = 50; // of the arrow of a degree of freedom

// The beams at a degree of freedom if only this displacement is 1. It is as long as its arrow, a rotation is 1 rad
static void addMovedBeams(shapeList *d, const shownStructure &s, const Dof &dof)
{
    for(int i = 0; i < s.tw.beam_n(); i++)
    {
        const Beam &b = s.tw.beam(i);
        const bool isLeft = b.leftNodeI() == dof.node;
        if(dof.beam != i && !isLeft && b.rightNodeI() != dof.node)
            continue;
        std::array<double, 6> v; // u, w and phi of its ends
        for(int j = 0; j < 6; j++)
            v[j] = dof.beam == i ? j == dof.direction : s.tw.steps().beams[i].A[j][(isLeft ? 0 : 3) + dof.direction];

        const QLineF line = s.toPixels.map(b.toQLineF());
        const double length = line.length();
        const QPointF left(v[0] * dofLength, v[1] * dofLength), right(length + v[3] * dofLength, v[4] * dofLength);
        const double third = (right.x() - left.x()) / 3;
        QPainterPath path(left);
        path.cubicTo(left + QPointF(third, -v[2] * length / 3), right + QPointF(-third, v[5] * length / 3), right);
        d->addLine(beamAxes(line).transform().map(path), lineWidth, drawing::axisColor(dof.direction % 3));
    }
}

// an arrow in its positive direction
static void addDof(shapeLayers *d, const shownStructure &s, const Dof &dof, const calculationMarks &marks)
{
    QStringList names;
    if(marks.forces.contains(dof))
        names << notebook::symbol(dof.symbol(true), dof.index(true));
    if(marks.displacements.contains(dof))
        names << notebook::symbol(dof.symbol(), dof.index());
    const QString name = names.join(", ");
    const int direction = dof.direction % 3;
    const QColor c = marks.unstable ? QColor(240, 140, 0) : drawing::axisColor(direction), background = color(Colin::C_Background);

    QPointF start;
    double angle = 0; // of the coordinate system, degrees
    if(dof.beam < 0)
    {
        const Node &n = s.tw.node(dof.node);
        start = s.toPixels.map(n.toQPointF());
        angle = n.hasSupport() ? qRadiansToDegrees(n.angle()) : 0;
    }
    else // on its side of a hinge
    {
        const Beam &b = s.tw.beam(dof.beam);
        const bool isLeft = dof.direction < 3;
        angle = qRadiansToDegrees(b.angle());
        start = s.toPixels.map((isLeft ? b.leftNode() : b.rightNode()).toQPointF()) + QLineF::fromPolar(isLeft ? 16 : -16, -angle).p2();
    }

    const beamAxes axes(QLineF::fromPolar(1, -angle));
    if(direction == 2)
    {
        addArcArrow(&(*d)[Marks], start, dofLength / 2, -60 - angle, 120, beamWidth, c);
        (*d)[Labels].addLabel(start + axes.along * (dofLength / 2 + 4), axes.along, name, c, background);
        return;
    }
    const QPointF way = direction == 0 ? axes.along : axes.across;
    (*d)[Marks].addArrow(start + way * 8, start + way * dofLength, beamWidth, c, arrowHead + beamWidth);
    (*d)[Labels].addLabel(start + way * (dofLength + 4), way, name, c, background);
}

void addMarks(shapeLayers *d, const shownStructure &s, const calculationMarks &marks)
{
    for(const int i : marks.beams)
    {
        const QLineF line = s.toPixels.map(s.tw.beam(i).toQLineF());
        (*d)[BeamHalos].addLine(straight(line.p1(), line.p2()), 5 * beamWidth, halo(), Qt::SolidLine, Qt::FlatCap);
    }
    QSet<int> nodes; // each one only once, the halo is transparent
    for(const Dof &dof : marks.dofs())
    {
        addDof(d, s, dof, marks);
        if(dof.beam < 0)
            nodes.insert(dof.node);
    }
    for(const int i : std::as_const(nodes))
        (*d)[BeamHalos].addDot(s.toPixels.map(s.tw.node(i).toQPointF()), 4 * nodeRadius, halo());
    if(marks.stiffness)
        for(const Dof &dof : marks.displacements)
            addMovedBeams(&(*d)[Marks], s, dof);
}
