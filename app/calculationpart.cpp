// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "calculationpart.h"

// scrolls to the marked elements if they are new and the user is not just pointing at others
void calculationPart::setMatrix(const matrix &m_)
{
    m = m_;
    if(atMouse_.x() >= m.columns.size() || atMouse_.y() >= m.rows.size())
        setAtMouse(nowhere);
    emit matrixChanged();

    int first = 0;
    while(first < m.rows.size() && !m.rows.at(first).marked)
        first++;
    if(first == firstMarked)
        return;
    firstMarked = first;
    if(first < m.rows.size() && atMouse_ == nowhere)
        emit scrollWanted(QPoint(m.vectors ? 0 : first, first), true);
}

calculationMarks calculationPart::marksOf(const QPoint &cell) const
{
    calculationMarks marks;
    if(m.dof)
    {
        if(const Dof *d = m.dof(cell.y(), cell.x()))
            marks.displacements.append(*d);
    }
    else
    {
        for(const matrix::line &line : {m.rows.at(cell.y()), m.columns.at(cell.x())})
            (line.force ? marks.forces : marks.displacements) += line.dofs;
    }
    marks.stiffness = m.stiffness;
    if(m.beams)
        marks.beams = m.beams(cell.y(), cell.x());
    return marks;
}
