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
#include "library.h"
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

void objectMenu::openNode(Structure *tw, const int &node, const QPoint &pos, QWidget *parent)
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

    const auto support = [=]()
    { return tw->node(i).hasSupport() ? tw->node(i).support() : Support(); };
    const auto locked = [=]()
    { return int(support().simpleform()); };
    const auto setLocked = [=](int value)
    {
        Support b = support(); // keep the springs and the angle
        for(int j = 0; j < 3; j++)
        {
            const bool on = value & (Support::X << j);
            if(on != b.fixed(j))
                b.setFixed(j, on);
        }
        tw->setSupport(i, b);
    };

    // the angle belongs to the support, without one there is nothing to rotate
    const auto angle = [=]()
    { return tw->node(i).hasSupport() ? -tw->node(i).angle() * ANGLEPREFIX : qQNaN(); };
    const auto setAngle = [=](double angle)
    { tw->setAngle(i, -angle / ANGLEPREFIX); };
    const auto noAngle = []()
    { return tr("no support"); };

    form->addTitle(icons.icon(Colin::drawNode), tr("node #%1").arg(i));
    form->addNumber("x", "m", x, setX);
    form->addNumber("z", "m", z, setZ);
    form->addButtons(tr("support"), menuForm::Switches,
                     {{Support::X, icons.icon(Colin::drawSupportH)},
                      {Support::Z, icons.icon(Colin::drawSupportV)},
                      {Support::Phi, icons.icon(Colin::drawSupportM)}},
                     locked, setLocked);
    form->addNumber(QChar(0x03B1), QChar(0x00B0), angle, setAngle, noAngle);

    const auto spring = [=](int j)
    { return support().c(j); };
    const auto setSpring = [=](int j, double c)
    {
        Support b = support();
        b.setC(j, c);
        tw->setSupport(i, b);
    };
    const auto isLocked = [=](int j)
    { return support().fixed(j); };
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

void objectMenu::openBeam(Structure *tw, const int &beam, const QPoint &pos, QWidget *parent)
{
    const colinIcons &icons = colinIcons::instance();
    const int i = beam;
    formMenu *menu = new formMenu(parent);
    menuForm *form = menu->form();
    form->addTitle(icons.icon(Colin::drawBeam), tr("beam #%1").arg(i));

    const auto crossSection = [=]()
    { return tw->beam(i).crossSectionI(); };
    const auto material = [=]()
    { return tw->beam(i).materialI(); };
    const auto setCrossSection = [=](int p)
    { tw->setCrossSection(i, p); };
    const auto setMaterial = [=](int m)
    { tw->setMaterial(i, m); };
    form->addList(tr("cross section"), LIB.crossSectionNames(), crossSection, setCrossSection);
    form->addList(tr("material"), LIB.materialNames(), material, setMaterial);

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

void objectMenu::openLoad(Structure *tw, const int &load, const QPoint &pos, QWidget *parent)
{
    const colinIcons &icons = colinIcons::instance();
    const int i = load;
    formMenu *menu = new formMenu(parent);
    menuForm *form = menu->form();

    const auto typ = [=]()
    { return int(tw->load(i).typ()); };
    const auto setTyp = [=](int t)
    { tw->setLoadTyp(i, Load::form(t)); };

    const Load &l = tw->load(i);
    QString title = tr("load #%1");
    if(l.typ() == Load::moment)
        title = tr("moment #%1");
    else if(l.isDouble())
        title = l.has(Load::Phi) ? tr("double moment #%1") : tr("double force #%1");
    else if(l.isDisplacement())
        title = l.has(Load::Phi) ? tr("forced rotation #%1") : tr("forced displacement #%1");
    else if(l.isTemperature())
        title = tr("temperature #%1");
    form->addTitle(icons.icon(l.typ()), title.arg(i));

    for(const Load::component c : {Load::X, Load::Z, Load::Phi})
    {
        // both temperatures have a field, because the type can be switched here
        if(!l.has(c) && !(l.isTemperature() && c != Load::Phi))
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
                         {{int(Load::increasingLinearLoad), icons.icon(Colin::drawILoad)},
                          {int(Load::uniformlyDistibutedLoad), icons.icon(Colin::drawULoad)},
                          {int(Load::decreasingLinearLoad), icons.icon(Colin::drawDLoad)}},
                         typ, setTyp);
    else if(l.isDouble())
        form->addButtons(tr("end of beam"), menuForm::PickOne,
                         {{int(l.has(Load::Phi) ? Load::doubleMomentLeft : Load::doubleLoadLeft), icons.icon(Colin::drawJoint)},
                          {int(l.has(Load::Phi) ? Load::doubleMomentRight : Load::doubleLoadRight), icons.icon(Colin::RightJoint)}},
                         typ, setTyp);
    else if(l.isTemperature())
        form->addButtons(tr("type"), menuForm::PickOne,
                         {{int(Load::tempChange), icons.icon(Load::tempChange)},
                          {int(Load::tempDiffrence), icons.icon(Load::tempDiffrence)}},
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
