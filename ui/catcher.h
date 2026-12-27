// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CATCHER_H
#define CATCHER_H

#include <QSettings>
#include <cmath>

#include "structure.h"
#include "grid.h"
#include "colin_namespace.h"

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
                        CatchedOrthoGlob +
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
                           CatchedCrossing +
                           CatchedOrthoGlob
    };
    Q_DECLARE_FLAGS(CatchCases, CatchCase);

    static catcher &instance()
    {
        static catcher *const instance = new catcher();
        return *instance;
    }

    void setCatchOn(const catcher::CatchCases &c) { isOn = c; }
    void inline setCatchOn(const bool on) { allOff = !on; }
    void setCatchRange(const int &r);

    const int &catchRange() const;

    const inline catcher::CatchCases &whatsOn() const { return isOn; }

    catcher::CatchCases CasesForAction(const Colin::Action &a) const;

    int doYourWork(const Structure &tw, QPointF *mouse, CatchCases *c,
                   const QTransform &t, int *adi = NULL, bool ignoreOff = false);

    double loadScale(const Structure &tw) const; // of the drawn or moved load. Negative for displacements, their arrows start at the node
    static double arcScale(const Structure &tw, bool isRotation, const double &zoom); // pixels of the arc for 1 Nm or 1 rad
    int orthoCatch(const Structure &tw, const double &scale, const QPointF &oldPos, QPointF *newPos, CatchCases *c);

    void readSettings();
    void saveSettings();

private:
    Q_DISABLE_COPY(catcher)
    catcher();
    int catchRange_;
    CatchCases isOn;
    bool allOff;
};
Q_DECLARE_OPERATORS_FOR_FLAGS(catcher::CatchCases);

#endif // CATCHER_H
