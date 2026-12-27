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

#ifndef CATCHER_H
#define CATCHER_H

#include <QSettings>
#include <cmath>

#include "structure.h"
#include "grid.h"
#include "colin_namespace.h"
#include "filelist.h"

class catcher
{
public:
    enum CatchCase
    {
        CatchedNothing = 0x0,

        CatchedNode = 0x2, // prio 0, tested first in doYourWork()

        CatchedGrid = 0x4, // prio 6

        CatchedCrossing = 0x8, // prio 1
        CatchedMiddle = 0x10,  // prio 4
        CatchedBeam = 0x20,    // prio 5
        CatchedBeamEnd = 0x40, // prio 3, only for joints

        CatchedOrthoGlob = 0x80, // prio 9

        CatchedOrthoLokal = 0x100, // prio 10

        CatchedLoad = 0x200, // prio 8

        CatchedLoadHotSpot = 0x400, // prio 2, handle to edit a load with the mouse

        CatchedTemp = 0x800, // prio 7

        CatchStdMove = CatchedNode +
                       CatchedBeam +
                       CatchedLoad +
                       CatchedLoadHotSpot +
                       CatchedTemp,

        CatchStdNode = CatchedNode +
                       CatchedGrid +
                       CatchedCrossing +
                       CatchedMiddle +
                       CatchedBeam,

        CatchStdSupport = CatchedNode,

        CatchStdBeam = CatchedNode +
                       CatchedGrid +
                       CatchedCrossing +
                       CatchedMiddle +
                       CatchedBeam +
                       CatchedOrthoGlob +
                       CatchedOrthoLokal,

        CatchStdJoint = CatchedBeamEnd +
                        CatchedMiddle +
                        CatchedBeam,

        CatchStdDLoad = CatchedBeamEnd +
                        CatchedOrthoLokal +
                        CatchedGrid,

        CatchStdSLoad = CatchedBeam +
                        CatchedOrthoGlob +
                        CatchedOrthoLokal +
                        CatchedGrid,

        CatchStdSelect = CatchedBeam +
                         CatchedNode +
                         CatchedLoad +
                         CatchedTemp,

        CatchStdLoad = CatchedNode +
                       CatchedBeam +
                       CatchedMiddle +
                       CatchedOrthoGlob +
                       CatchedOrthoLokal +
                       CatchedGrid,

        CatchPreSettings = CatchedNode +
                           CatchedGrid +
                           CatchedBeam +
                           CatchedCrossing
    };
    Q_DECLARE_FLAGS(CatchCases, CatchCase);

    static catcher &instance()
    {
        if(!instance_)
            instance_ = new catcher();
        return *instance_;
    }

    void setCatchOn(const catcher::CatchCases &c) { isOn = c; }
    void inline setCatchOn(const bool on) { allOff = !on; }
    void setCatchRange(const int &r);

    const int &catchRange() const;

    const inline catcher::CatchCases &whatsOn() const { return isOn; }

    catcher::CatchCases CasesForAction(const Colin::Action &a) const;

    int doYourWork(QPointF *mouse, CatchCases *c,
                   const QTransform &t, int *adi = NULL, bool ignoreOff = false);

    bool isLineLoad() const;
    double loadScale() const; // negative for displacements, their arrows start at the node
    int orthoCatch(const QTransform &t, const QPointF &oldPos, QPointF *newPos, CatchCases *c);

    void readSettings();
    void saveSettings();

private:
    Q_DISABLE_COPY(catcher)
    catcher();
    int catchRange_;
    CatchCases isOn;
    bool allOff;
    static catcher *instance_;
};
Q_DECLARE_OPERATORS_FOR_FLAGS(catcher::CatchCases);

#endif // CATCHER_H
