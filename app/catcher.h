// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CATCHER_H
#define CATCHER_H

#include <QtQmlIntegration/qqmlintegration.h>
#include <cmath>

#include "startedobject.h"
#include "structure.h"
#include "colin_namespace.h"

class catcher
{
    Q_GADGET
public:
    enum CatchCase
    {
        CatchedNothing = 0x0,

        CatchedNode = 0x2,

        CatchedGrid = 0x4,

        CatchedCrossing = 0x8,
        CatchedMiddle = 0x10,
        CatchedBeam = 0x20,
        CatchedBeamEnd = 0x40, // only for joints

        CatchedOrthoGlob = 0x80,

        CatchedOrthoLokal = 0x100,

        CatchedLoad = 0x200,

        CatchedLoadHotSpot = 0x400, // handle to edit a load with the mouse

        CatchedTemp = 0x800,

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
    Q_ENUM(CatchCase)
    Q_DECLARE_FLAGS(CatchCases, CatchCase);

    // what is near the mouse
    struct Catch
    {
        CatchCase what = CatchedNothing;
        QPointF at;           // pixels, the mouse is moved there
        int object = -1;      // the node, beam or load
        int secondBeam = -1;  // of a crossing
        bool isRight = false; // the end of the beam
    };

    static catcher &instance()
    {
        static catcher *const instance = new catcher();
        return *instance;
    }

    void set(CatchCases on, int range) // pixels
    {
        isOn = on;
        catchRange_ = range;
    }
    int catchRange() const { return catchRange_; }

    catcher::CatchCases CasesForAction(const Colin::Action &a) const;

    // ignoreOff: also what the user has switched off
    Catch catchAt(const Structure &tw, const startedObject &started, const Colin::Action &tool, const QPointF &mouse, CatchCases cases, const QTransform &t, bool ignoreOff = false) const;

    static double loadScale(const Structure &tw, const startedObject &started, const Colin::Action &tool); // of the drawn or moved load. Negative for displacements, their arrows start at the node
    static double arcScale(const Structure &tw, bool isRotation, const double &zoom);                      // pixels of the arc for 1 Nm or 1 rad

private:
    Q_DISABLE_COPY(catcher)
    catcher() {}

    int catchRange_ = 0;
    CatchCases isOn;
};
Q_DECLARE_OPERATORS_FOR_FLAGS(catcher::CatchCases);

namespace catcherForQml // its enum
{
    Q_NAMESPACE
    QML_FOREIGN_NAMESPACE(catcher)
    QML_NAMED_ELEMENT(Snap)
} // namespace catcherForQml

#endif // CATCHER_H
