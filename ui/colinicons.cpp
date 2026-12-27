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

#include "colinicons.h"

colinIcons *colinIcons::instance_ = NULL;

QIcon colinIcons::icon(const Colin::Action &a) const
{
    using namespace Colin;
    static const QMap<Colin::Action, QString> names = {
        {drawNode, "node"},
        {drawBeam, "beam"},
        {drawSupport, "bearingV"},
        {drawSupportH, "bearingH"},
        {drawSupportV, "bearingV"},
        {drawSupportM, "bearingM"},
        {drawSupportHV, "bearingHV"},
        {drawSupportHM, "bearingHM"},
        {drawSupportVM, "bearingVM"},
        {drawSupportHVM, "bearingHVM"},
        {drawJoint, "joint"},
        {drawJointN, "jointN"},
        {drawJointQ, "jointQ"},
        {drawJointM, "joint"},
        {drawNLoad, "load"},
        {drawMoment, "moment"},
        {drawULoad, "ustload"},
        {drawDLoad, "dstload"},
        {drawILoad, "istload"},
        {drawTemp, "temp"},
        {drawDoubleLoad, "doubleF"},
        {drawDoubleMoment, "doubleL"},
        {drawDisplacement, "displacement"},
        {drawRotation, "rotation"},
        {drawSelec, "select"},
        {drawMove, "move"},
        {drawZoom, "zoom"},
        {drawZoomIn, "zoom_in"},
        {drawZoomOut, "zoom_out"},
        {drawZoomAll, "zoom_all"},
        {drawZoomRect, "zoom_rect"}};
    return svgIcon(names.value(a, "placeholder"));
}

QIcon colinIcons::icon(const Colin::otherAction &a) const
{
    using namespace Colin;
    static const QMap<Colin::otherAction, QString> names = {
        {Open, "open"},
        {Save, "save"},
        {Close, "close"},
        {Settings, "settings"},
        {Grid, "grid"},
        {Snap, "magnet"},
        {Undo, "undo"},
        {Redo, "redo"},
        {New, "plus"},
        {Copy, "copy"},
        {Cut, "cut"},
        {Paste, "paste"},
        {Calculate, "calc"},
        {AutoCalculate, "autocalc"},
        {Window, "window"},
        {Windows, "windows"},
        {Link, "link"},
        {SideBar, "sidebar"},
        {Spring, "spring"},
        {RightJoint, "joint_r"},
        {Colin::Material, "mat"},
        {Colin::CrossSection, "prof"},
        {Ok, "ok"},
        {ScaleForces, "load_scale"}};
    return svgIcon(names.value(a, "placeholder"));
}

QIcon colinIcons::icon(const catcher::CatchCases &c) const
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
    return svgIcon(names.value(c.toInt(), "placeholder"));
}

QIcon colinIcons::icon(const Load::form &f) const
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
    return svgIcon(names.value(f, "placeholder"));
}

QIcon colinIcons::icon(const Support::supports &b) const
{
    Colin::Actions a = Colin::drawSupport;
    if((b & Support::X) == Support::X)
        a |= Colin::drawSupportH;
    if((b & Support::Z) == Support::Z)
        a |= Colin::drawSupportV;
    if((b & Support::Phi) == Support::Phi)
        a |= Colin::drawSupportM;
    return icon(Colin::Action(a.toInt()));
}

QIcon colinIcons::icon(const Colin::Color &c) const
{
    QPixmap pix(32, 32);
    pix.fill(viewPortSettings::instance().color(c));
    return QIcon(pix);
}
