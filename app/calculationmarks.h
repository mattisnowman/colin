// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CALCULATIONMARKS_H
#define CALCULATIONMARKS_H

#include "structure.h"

/* A part of the calculation, to be shown in the structure */
struct calculationMarks
{
    QList<Dof> displacements = {};
    QList<Dof> forces = {}; // on the diagonal of K the same as the displacements
    QList<int> beams = {};
    bool unstable = false;  // nothing holds the displacements
    bool stiffness = false; // the displacements are 1, all others are 0

    QList<Dof> dofs() const // each one only once
    {
        QList<Dof> all;
        for(const Dof &d : displacements + forces)
            if(!all.contains(d))
                all.append(d);
        return all;
    }
};

#endif // CALCULATIONMARKS_H
