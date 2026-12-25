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

#include "objectmenu.h"

#include "colinicons.h"
#include "formmenu.h"
#include "loadvalue.h"
#include "loadsetmenu.h"
#include "shortcutsettings.h"
#include "unitsettings.h"
#include "wgv_lib.h"
#include "xmlwriter.h"

static QString tr(const char *text)
{
    return QCoreApplication::translate("objectMenu", text);
}

// the last entries of all menus
static void addCommands(QMenu *menu, const std::function<void()> &copy, const std::function<void()> &cut,
                        const std::function<void()> &remove)
{
    menu->addSeparator();
    menu->addAction(colinIcons::instance().icon(Colin::Copy), tr("copy"), menu, copy);
    menu->addAction(colinIcons::instance().icon(Colin::Cut), tr("cut"), menu, cut);
    menu->addSeparator();
    menu->addAction(tr("delete"), menu, remove);
}

// a submenu with a stiffness for each name, 0 for no spring
static void addSprings(formMenu *menu, const QStringList &names, const std::function<double(int)> &get,
                       const std::function<void(int, double)> &set, const std::function<bool(int)> &isLocked)
{
    formMenu *springs = new formMenu(tr("springs"), menu);
    for(int j = 0; j < names.size(); j++)
    {
        const double factor = unitSettings::instance().springFactor(j);
        const auto spring = [=]()
        { return get(j) != 0 ? get(j) * factor : qQNaN(); };
        const auto setSpring = [=](double c)
        { set(j, qIsNaN(c) ? 0 : c / factor); };
        const auto noSpring = [=]()
        { return isLocked(j) ? tr("locked") : tr("free"); };
        springs->form()->addNumber(names[j], unitSettings::instance().springUnit(j), spring, setSpring, noSpring, true);
    }
    QObject::connect(springs->form(), SIGNAL(changed()), menu->form(), SLOT(refresh()));
    menu->addMenu(springs);
}

void objectMenu::openNode(wgv_tw *tw, const int &node, const QPoint &pos, QWidget *parent)
{
    const colinIcons &icons = colinIcons::instance();
    const int i = node;
    formMenu *menu = new formMenu(parent);
    menuForm *form = menu->form();

    const auto x = [=]()
    { return tw->node(i).x(); };
    const auto z = [=]()
    { return tw->node(i).z(); };
    const auto setX = [=](double x)
    { tw->setX(i, x); };
    const auto setZ = [=](double z)
    { tw->setZ(i, z); };

    const auto bearing = [=]()
    { return tw->node(i).hasbearing() ? tw->node(i).bearing() : wgv_bearing(); };
    const auto support = [=]()
    { return int(bearing().simpleform()); };
    const auto setSupport = [=](int value)
    {
        wgv_bearing b = bearing(); // keep the springs and the angle
        for(int j = 0; j < 3; j++)
        {
            const bool on = value & (wgv_bearing::X << j);
            if(on != b.fixed(j))
                b.setFixed(j, on);
        }
        tw->setBearing(i, b);
    };

    // the angle belongs to the support, without one there is nothing to rotate
    const auto angle = [=]()
    { return tw->node(i).hasbearing() ? -tw->node(i).angle() * ANGLEPREFIX : qQNaN(); };
    const auto setAngle = [=](double angle)
    { tw->setAngle(i, -angle / ANGLEPREFIX); };
    const auto noAngle = []()
    { return tr("no support"); };

    form->addTitle(icons.icon(Colin::drawNode), tr("node #%1").arg(i));
    form->addNumber("x", "m", x, setX);
    form->addNumber("z", "m", z, setZ);
    form->addButtons(tr("support"), menuForm::Switches,
                     {{wgv_bearing::X, icons.icon(Colin::drawBearingH)},
                      {wgv_bearing::Z, icons.icon(Colin::drawBearingV)},
                      {wgv_bearing::Phi, icons.icon(Colin::drawBearingM)}},
                     support, setSupport);
    form->addNumber(QChar(0x03B1), QChar(0x00B0), angle, setAngle, noAngle);

    const auto spring = [=](int j)
    { return bearing().c(j); };
    const auto setSpring = [=](int j, double c)
    {
        wgv_bearing b = bearing();
        b.setC(j, c);
        tw->setBearing(i, b);
    };
    const auto isLocked = [=](int j)
    { return bearing().fixed(j); };
    addSprings(menu, {"x", "z", QChar(0x03C6)}, spring, setSpring, isLocked);

    const auto copy = [=]()
    {
        tw->deselectAll();
        tw->selectNode(i, true);
        XmlWriter::toClipboard([=](XmlWriter &w)
                               { w.writeSelection(*tw, tw->node(i).toQPointF()); });
    };
    const auto cut = [=]()
    {
        copy();
        tw->deleteSelection();
    };
    addCommands(menu, copy, cut, [=]()
                { tw->removeNode(i); });
    menu->open(pos);
}

void objectMenu::openBeam(wgv_tw *tw, const int &beam, const QPoint &pos, QWidget *parent)
{
    const colinIcons &icons = colinIcons::instance();
    const int i = beam;
    formMenu *menu = new formMenu(parent);
    menuForm *form = menu->form();
    form->addTitle(icons.icon(Colin::drawBeam), tr("beam #%1").arg(i));

    const auto profile = [=]()
    { return tw->beam(i).ProfileI(); };
    const auto material = [=]()
    { return tw->beam(i).MatI(); };
    const auto setProfile = [=](int p)
    { tw->setProfile(i, p); };
    const auto setMaterial = [=](int m)
    { tw->setMat(i, m); };
    form->addList(tr("cross section"), LIB.profileNames(), profile, setProfile);
    form->addList(tr("material"), LIB.matNames(), material, setMaterial);

    // 0 to 2 are N, Q and M on the left, 3 to 5 on the right
    for(int left = 0; left < 6; left += 3)
    {
        const auto hinges = [=]()
        {
            int value = 0;
            for(int j = 0; j < 3; j++)
                if(tw->beam(i).joint(left + j))
                    value |= 1 << j;
            return value;
        };
        const auto setHinges = [=](int value)
        {
            for(int j = 0; j < 3; j++)
            {
                const bool on = value & (1 << j);
                if(on != tw->beam(i).joint(left + j))
                    tw->setJoint(i, left + j, on);
            }
        };
        form->addButtons(left == 0 ? tr("hinges left") : tr("hinges right"), menuForm::Switches,
                         {{1, icons.icon(Colin::drawJointN)},
                          {2, icons.icon(Colin::drawJointQ)},
                          {4, icons.icon(Colin::drawJointM)}},
                         hinges, setHinges);
    }

    // a spring is a hinge with a stiffness, without a number the hinge is free
    const QString phi(QChar(0x03C6));
    const auto spring = [=](int j)
    { return tw->beam(i).spring(j); };
    const auto setSpring = [=](int j, double c)
    { tw->setSpring(i, j, c); };
    const auto isLocked = [=](int j)
    { return !tw->beam(i).joint(j); };
    addSprings(menu, {tr("u left"), tr("w left"), tr("%1 left").arg(phi), tr("u right"), tr("w right"), tr("%1 right").arg(phi)},
               spring, setSpring, isLocked);

    const auto copy = [=]()
    {
        tw->deselectAll();
        tw->selectBeam(i, true);
        XmlWriter::toClipboard([=](XmlWriter &w)
                               { w.writeSelection(*tw, tw->beam(i).leftNode().toQPointF()); });
    };
    const auto cut = [=]()
    {
        copy();
        tw->deleteSelection();
    };
    addCommands(menu, copy, cut, [=]()
                { tw->removeBeam(i); });
    menu->open(pos);
}

void objectMenu::openLoad(wgv_tw *tw, const int &load, const QPoint &pos, QWidget *parent)
{
    const colinIcons &icons = colinIcons::instance();
    const int i = load;
    formMenu *menu = new formMenu(parent);
    menuForm *form = menu->form();

    const auto typ = [=]()
    { return int(tw->load(i).typ()); };
    const auto setTyp = [=](int t)
    { tw->setLoadTyp(i, wgv_load::form(t)); };

    const wgv_load &l = tw->load(i);
    QString title = tr("load #%1");
    if(l.typ() == wgv_load::moment)
        title = tr("moment #%1");
    else if(l.isDouble())
        title = l.has(wgv_load::Phi) ? tr("double moment #%1") : tr("double force #%1");
    else if(l.isDisplacement())
        title = l.has(wgv_load::Phi) ? tr("forced rotation #%1") : tr("forced displacement #%1");
    else if(l.isTemperature())
        title = tr("temperature #%1");
    form->addTitle(icons.icon(l.typ()), title.arg(i));

    for(const wgv_load::component c : {wgv_load::X, wgv_load::Z, wgv_load::Phi})
    {
        // both temperatures have a field, because the type can be switched here
        if(!l.has(c) && !(l.isTemperature() && c != wgv_load::Phi))
            continue;
        const loadValue v(l, c);
        const auto value = [=]()
        { return tw->load(i).has(c) ? tw->load(i).value(c) * v.factor : qQNaN(); };
        const auto setValue = [=](double x)
        { tw->setLoadValue(i, c, x / v.factor); };
        form->addNumber(v.name, v.unit, value, setValue);
    }

    if(l.isDistributed())
        form->addButtons(tr("form"), menuForm::PickOne,
                         {{int(wgv_load::increasingLinearLoad), icons.icon(Colin::drawILoad)},
                          {int(wgv_load::uniformlyDistibutedLoad), icons.icon(Colin::drawULoad)},
                          {int(wgv_load::decreasingLinearLoad), icons.icon(Colin::drawDLoad)}},
                         typ, setTyp);
    else if(l.isDouble())
        form->addButtons(tr("end of beam"), menuForm::PickOne,
                         {{int(l.has(wgv_load::Phi) ? wgv_load::doubleMomentLeft : wgv_load::doubleLoadLeft), icons.icon(Colin::drawJoint)},
                          {int(l.has(wgv_load::Phi) ? wgv_load::doubleMomentRight : wgv_load::doubleLoadRight), icons.icon(Colin::RightJoint)}},
                         typ, setTyp);
    else if(l.isTemperature())
        form->addButtons(tr("type"), menuForm::PickOne,
                         {{int(wgv_load::tempChange), icons.icon(wgv_load::tempChange)},
                          {int(wgv_load::tempDiffrence), icons.icon(wgv_load::tempDiffrence)}},
                         typ, setTyp);

    loadSetMenu *sets = new loadSetMenu(menu);
    sets->set(i);
    sets->setIcon(loadSetMenu::setsIcon(false));
    menu->addMenu(sets);

    const auto copy = [=]()
    {
        XmlWriter::toClipboard([=](XmlWriter &w)
                               { w.writeLoad(*tw, i); });
    };
    const auto remove = [=]()
    { tw->removeLoad(i); };
    const auto cut = [=]()
    {
        copy();
        remove();
    };
    addCommands(menu, copy, cut, remove);
    menu->open(pos);
}

void objectMenu::openEmpty(const QPoint &pos, QWidget *parent)
{
    const shortcutSettings &scS = shortcutSettings::instance();
    QMenu *menu = new QMenu(parent);
    QObject::connect(menu, SIGNAL(aboutToHide()),
                                  menu, SLOT(deleteLater()));
    menu->addAction(scS.action("paste"));
    menu->addAction(scS.action("selectall"));
    menu->addSeparator();
    menu->addAction(scS.action("zoomall"));
    menu->addAction(scS.action("calculate"));
    menu->popup(pos);
}
