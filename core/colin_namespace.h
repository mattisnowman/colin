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

#ifndef COLIN_NAMESPACE_H
#define COLIN_NAMESPACE_H

#include <QIcon>
#include <QObject>

namespace Colin
{
    enum class Element
    {
        voidView = 0x0,
        u = 0x1,
        N = 0x2,
        Q = 0x4,
        M = 0x8,

        node = 0x10,
        beam = 0x20,
        support = 0x40,
        joint = 0x80,
        nload = 0x100,
        temp = 0x400,
        thI = 0x1000, // reserved for other theories, not used yet
        thIQ = 0x2000,
        thII = 0x4000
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

    inline QString colorToString(Colin::Color c)
    {
        switch(c)
        {
        case Colin::C_Node:
            return QObject::tr("nodes");
        case Colin::C_Beam:
            return QObject::tr("beams");
        case Colin::C_Support:
            return QObject::tr("supports");
        case Colin::C_Load1:
            return QObject::tr("loads");
        case Colin::C_Load2:
            return QObject::tr("handles of the loads");
        case Colin::C_Reaction:
            return QObject::tr("reactions");
        case Colin::C_Background:
            return QObject::tr("background");
        case Colin::C_Selection:
            return QObject::tr("selection");
        case Colin::C_NodeRef:
            return QObject::tr("nodes (reference configuration)");
        case Colin::C_BeamRef:
            return QObject::tr("beams (reference configuration)");
        case Colin::C_SupportRef:
            return QObject::tr("supports (reference configuration)");
        case Colin::C_Grid:
            return QObject::tr("grid");
        case Colin::C_Np:
            return QObject::tr("normal force") + " (+)";
        case Colin::C_Qp:
            return QObject::tr("shear force") + " (+)";
        case Colin::C_Mp:
            return QObject::tr("moment") + " (+)";
        case Colin::C_Nm:
            return QObject::tr("normal force") + " (-)";
        case Colin::C_Qm:
            return QObject::tr("shear force") + " (-)";
        case Colin::C_Mm:
            return QObject::tr("moment") + " (-)";
        default:
            return "";
        }
    }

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
        drawMove = 0x0,
        drawSelec = 0x1,

        drawNode = 0x2,

        drawBeam = 0x3,

        drawNLoad = 0x4,
        drawMoment = 0x5,
        drawULoad = 0x6,
        drawILoad = 0x7,
        drawDLoad = 0x8,
        drawTemp = 0x9,
        drawDoubleLoad = 0xA,
        drawDoubleMoment = 0xB,
        drawDisplacement = 0xC,
        drawRotation = 0xD,

        drawSupport = 0x20,

        drawSupportH = 0x20 + 0x40,
        drawSupportV = 0x20 + 0x80,
        drawSupportM = 0x20 + 0x100,

        drawSupportHV = 0x20 + 0x40 + 0x80,
        drawSupportHM = 0x20 + 0x40 + 0x100,
        drawSupportVM = 0x20 + 0x80 + 0x100,

        drawSupportHVM = 0x20 + 0x40 + 0x80 + 0x100,

        drawJoint = 0x200,
        drawJointN = 0x200 + 0x400,
        drawJointQ = 0x200 + 0x800,
        drawJointM = 0x200 + 0x1000,

        drawZoom = 0x2000,
        drawZoomIn = 0x2000 + 0x4000,
        drawZoomOut = 0x2000 + 0x8000,
        drawZoomAll = 0x2000 + 0x10000,
        drawZoomRect = 0x2000 + 0x20000,

    };
    using enum Action;

    Q_DECLARE_FLAGS(Actions, Action)

    enum class otherAction
    {
        Open = 0x40011,
        Save = 0x40012,
        Close = 0x40013,
        Settings = 0x40014,
        Grid = 0x40015,
        Snap = 0x40016,
        Undo = 0x40017,
        Redo = 0x40018,
        New = 0x40019,
        Copy = 0x4001A,
        Cut = 0x4001B,
        Paste = 0x4001C,
        Calculate = 0x4001D,
        Window = 0x4001E,
        Windows = 0x4001F,
        Spring = 0x40020,
        RightJoint = 0x40021,
        Material = 0x40022,
        CrossSection = 0x40023,
        Delete = 0x40024,
        Ok = 0x40025,
        ScaleForces = 0x40026,
        Link = 0x40027,
        SideBar = 0x40028,
        AutoCalculate = 0x40029
    };
    using enum otherAction;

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
        if(a == drawNLoad ||
           a == drawMoment ||
           a == drawDisplacement ||
           a == drawRotation)
            return true;
        else
            return false;
    };

    inline bool testForBLoad(const Action &a)
    {
        if(a == drawULoad ||
           a == drawDLoad ||
           a == drawILoad)
            return true;
        else
            return false;
    };

    inline bool testForDoubleLoad(const Action &a) { return a == drawDoubleLoad || a == drawDoubleMoment; }
    inline bool testForLoad(const Action &a) { return testForNLoad(a) || testForBLoad(a) || testForDoubleLoad(a); }

}; // namespace Colin

#endif // COLIN_NAMESPACE_H
