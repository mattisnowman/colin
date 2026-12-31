// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "colinicons.h"

QString colinIcons::icon(const Colin::Action &a)
{
    using namespace Colin;
    static const QMap<Colin::Action, QString> names = {
        {DrawNode, "node"},
        {DrawBeam, "beam"},
        {DrawSupport, "bearingV"},
        {DrawSupportH, "bearingH"},
        {DrawSupportV, "bearingV"},
        {DrawSupportM, "bearingM"},
        {DrawSupportHV, "bearingHV"},
        {DrawSupportHM, "bearingHM"},
        {DrawSupportVM, "bearingVM"},
        {DrawSupportHVM, "bearingHVM"},
        {DrawJoint, "joint"},
        {DrawJointN, "jointN"},
        {DrawJointQ, "jointQ"},
        {DrawJointM, "joint"},
        {DrawNLoad, "load"},
        {DrawMoment, "moment"},
        {DrawULoad, "ustload"},
        {DrawDLoad, "dstload"},
        {DrawILoad, "istload"},
        {DrawTemp, "temp"},
        {DrawDoubleLoad, "doubleF"},
        {DrawDoubleMoment, "doubleL"},
        {DrawDisplacement, "displacement"},
        {DrawRotation, "rotation"},
        {DrawSelect, "select"},
        {DrawMove, "move"},
        {DrawZoom, "zoom"},
        {DrawZoomIn, "zoom_in"},
        {DrawZoomOut, "zoom_out"},
        {DrawZoomAll, "zoom_all"},
        {DrawZoomRect, "zoom_rect"}};
    return names.value(a, "placeholder");
}

QString colinIcons::icon(const catcher::CatchCases &c)
{
    static const QMap<int, QString> names = {
        {catcher::CatchedNode, "node"},
        {catcher::CatchedBeam, "beam"},
        {catcher::CatchedGrid, "grid"},
        {catcher::CatchedCrossing, "crossing"},
        {catcher::CatchedMiddle, "middle"},
        {catcher::CatchedOrthoGlob, "ortho_g"},
        {catcher::CatchedOrthoLokal, "ortho_l"},
        {catcher::CatchedTemp, "temp"}};
    return names.value(c.toInt(), "placeholder");
}

QString colinIcons::icon(const Load::form &f)
{
    static const QMap<Load::form, QString> names = {
        {Load::decreasingLinearLoad, "dstload"},
        {Load::increasingLinearLoad, "istload"},
        {Load::tempChange, "tempChange"},
        {Load::tempDiffrence, "tempDiff"},
        {Load::uniformlyDistibutedLoad, "ustload"},
        {Load::nodeLoad, "load"},
        {Load::moment, "moment"},
        {Load::doubleLoadLeft, "doubleF"},
        {Load::doubleLoadRight, "doubleF"},
        {Load::doubleMomentLeft, "doubleL"},
        {Load::doubleMomentRight, "doubleL"},
        {Load::forcedDisplacement, "displacement"},
        {Load::forcedRotation, "rotation"}};
    return names.value(f, "placeholder");
}

QString colinIcons::icon(const Support::supports &b)
{
    Colin::Actions a = Colin::DrawSupport;
    if((b & Support::X) == Support::X)
        a |= Colin::DrawSupportH;
    if((b & Support::Z) == Support::Z)
        a |= Colin::DrawSupportV;
    if((b & Support::Phi) == Support::Phi)
        a |= Colin::DrawSupportM;
    return icon(Colin::Action(a.toInt()));
}

QString colinIcons::setsIcon(bool combination, bool add)
{
    if(combination)
        return add ? "cls_plus" : "cls";
    return add ? "bls_plus" : "bls";
}
