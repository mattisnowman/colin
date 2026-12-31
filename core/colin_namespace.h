// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef COLIN_NAMESPACE_H
#define COLIN_NAMESPACE_H

#include <QObject>

namespace Colin
{
    Q_NAMESPACE

    enum class Element
    {
        voidView = 0x0,
        u = 0x1,
        N = 0x2,
        Q = 0x4,
        M = 0x8,

        numbers = 0x10, // of the nodes and beams
        beam = 0x20,
        support = 0x40,
        joint = 0x80,
        nload = 0x100
    };
    using enum Element;

    enum class Color
    {
        C_Node = 0,
        C_Beam = 1,
        C_Support = 2,
        C_Load1 = 3,
        C_Load2 = 4,
        C_Reaction = 5,
        C_Background = 6,
        C_Selection = 7,
        C_NodeRef = 8,
        C_BeamRef = 9,
        C_SupportRef = 10,
        C_Grid = 11,
        C_Np = 12,
        C_Qp = 13,
        C_Mp = 14,
        C_Nm = 15,
        C_Qm = 16,
        C_Mm = 17
    };
    using enum Color;

    // the results that can be shown, with the color and the letter of their diagram
    struct resultInfo
    {
        Element element;
        Color color;
        const char *name;
    };
    inline const resultInfo results[] = {{u, C_Beam, "u"}, {N, C_Np, "N"}, {Q, C_Qp, "Q"}, {M, C_Mp, "M"}};

    Q_DECLARE_FLAGS(Elements, Element)

    enum class Action
    {
        DrawMove = 0x0,
        DrawSelect = 0x1,

        DrawNode = 0x2,

        DrawBeam = 0x3,

        DrawNLoad = 0x4,
        DrawMoment = 0x5,
        DrawULoad = 0x6,
        DrawILoad = 0x7,
        DrawDLoad = 0x8,
        DrawTemp = 0x9,
        DrawDoubleLoad = 0xA,
        DrawDoubleMoment = 0xB,
        DrawDisplacement = 0xC,
        DrawRotation = 0xD,

        DrawSupport = 0x20,

        DrawSupportH = 0x20 + 0x40,
        DrawSupportV = 0x20 + 0x80,
        DrawSupportM = 0x20 + 0x100,

        DrawSupportHV = 0x20 + 0x40 + 0x80,
        DrawSupportHM = 0x20 + 0x40 + 0x100,
        DrawSupportVM = 0x20 + 0x80 + 0x100,

        DrawSupportHVM = 0x20 + 0x40 + 0x80 + 0x100,

        DrawJoint = 0x200,
        DrawJointN = 0x200 + 0x400,
        DrawJointQ = 0x200 + 0x800,
        DrawJointM = 0x200 + 0x1000,

        DrawZoom = 0x2000,
        DrawZoomIn = 0x2000 + 0x4000,
        DrawZoomOut = 0x2000 + 0x8000,
        DrawZoomAll = 0x2000 + 0x10000,
        DrawZoomRect = 0x2000 + 0x20000,

    };
    Q_ENUM_NS(Action)
    using enum Action;

    Q_DECLARE_FLAGS(Actions, Action)

    enum class clipboardAction
    {
        noRequest,
        copybasePointRequest,
        cutbasePointRequest,
        pasteRequest,
        pasteLoadRequestBeam,
        pasteLoadRequestNode
    };
    using enum clipboardAction;

}; // namespace Colin

Q_DECLARE_OPERATORS_FOR_FLAGS(Colin::Elements)
Q_DECLARE_OPERATORS_FOR_FLAGS(Colin::Actions)

namespace Colin
{

    inline bool testForNLoad(const Action &a)
    {
        if(a == DrawNLoad ||
           a == DrawMoment ||
           a == DrawDisplacement ||
           a == DrawRotation)
            return true;
        else
            return false;
    };

    inline bool testForBLoad(const Action &a)
    {
        if(a == DrawULoad ||
           a == DrawDLoad ||
           a == DrawILoad)
            return true;
        else
            return false;
    };

    inline bool testForDoubleLoad(const Action &a) { return a == DrawDoubleLoad || a == DrawDoubleMoment; }
    inline bool testForLoad(const Action &a) { return testForNLoad(a) || testForBLoad(a) || testForDoubleLoad(a); }

}; // namespace Colin

#endif // COLIN_NAMESPACE_H
