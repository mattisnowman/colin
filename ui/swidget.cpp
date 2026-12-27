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

#include "swidget.h"

#include <QPushButton>
#include <QSettings>

#include "colinicons.h"
#include "colorsettingswidget.h"
#include "settingsform.h"
#include "shortcutsettings.h"
#include "shortcutsettingswidget.h"
#include "unitsettings.h"
#include "viewportsettings.h"

static void addUnits(settingsForm *form)
{
    unitSettings &uS = unitSettings::instance();
    form->addList(QObject::tr("material constants"),
                  {{"N/m\u00b2", unitSettings::N_m2}, {"kN/m\u00b2", unitSettings::kN_m2}, {"kN/cm\u00b2", unitSettings::kN_cm2}, {"N/cm\u00b2", unitSettings::N_cm2}},
                  uS.EU(), [&uS](int u)
                  { uS.setEUnit(unitSettings::EUnits(u)); });
    form->addList(QObject::tr("cross sections"),
                  {{"m", unitSettings::m}, {"cm", unitSettings::cm}, {"mm", unitSettings::mm}},
                  uS.IU(), [&uS](int u)
                  { uS.setCrossSectionUnit(unitSettings::crossSectionUnits(u)); });
    form->addList(QObject::tr("forces and moments"),
                  {{"N, N/m & Nm", unitSettings::Nm}, {"N, N/m & Ncm", unitSettings::Ncm}, {"kN, kN/m & kNm", unitSettings::kNm}, {"kN, kN/m & kNcm", unitSettings::kNcm}},
                  uS.PU(), [&uS](int u)
                  { uS.setPMUnit(unitSettings::PMUnits(u)); });
    QList<QPair<QString, int>> digits;
    for(int i = 2; i <= 8; i++)
        digits.append({QString::number(i), i});
    form->addList(QObject::tr("precision"), digits, uS.precision(), [&uS](int p)
                  { uS.setPrecision(p); });
}

static void addLook(settingsForm *form)
{
    appearance &a = appearance::instance();
    viewPortSettings &vS = viewPortSettings::instance();
    form->addList(QObject::tr("light or dark"),
                  {{QObject::tr("like the system"), appearance::System}, {QObject::tr("light"), appearance::Light}, {QObject::tr("dark"), appearance::Dark}},
                  a.scheme(), [&a](int s)
                  { a.setScheme(appearance::Scheme(s)); })
        ->setEnabled(appearance::canSwitch());
    form->addList(QObject::tr("antialiasing"),
                  {{QObject::tr("on (slow)"), true}, {QObject::tr("off (fast)"), false}},
                  vS.antialiasing(), [&vS](int on)
                  { vS.setAntiAliasing(on); });
}

static void addCalculationPage(settingsForm *form)
{
    viewPortSettings &vS = viewPortSettings::instance();
    form->addList(QObject::tr("font"),
                  {{QObject::tr("like in a book"), true}, {QObject::tr("like the program"), false}},
                  vS.serif(), [&vS](int on)
                  { vS.setSerif(on); });
    QList<QPair<QString, int>> sizes;
    for(int percent : {80, 90, 100, 110, 125, 150, 200})
        sizes.append({QString("%1 %").arg(percent), percent});
    form->addList(QObject::tr("font size"), sizes, vS.textSize(), [&vS](int percent)
                  { vS.setTextSize(percent); });
    form->addList(QObject::tr("spacing"),
                  {{QObject::tr("narrow"), 4}, {QObject::tr("normal"), 8}, {QObject::tr("wide"), 14}},
                  vS.spacing(), [&vS](int s)
                  { vS.setSpacing(s); });
}

// a key and the mouse wheel
static QWidget *wheelWith(const QString &key, QWidget *parent)
{
    const int size = colinIcons::iconSize().height();
    QWidget *both = new QWidget(parent);
    QLabel *keyLabel = new QLabel(both);
    colinIcons::showPixmap(keyLabel, [=]()
                           { return colinIcons::key(key).scaledToHeight(size, Qt::SmoothTransformation); });
    QLabel *wheelLabel = new QLabel(both);
    colinIcons::showPixmap(wheelLabel, [=]()
                           { return colinIcons::pixmap("mouse_wheel", !appearance::isDark(), size); });

    QHBoxLayout *row = new QHBoxLayout(both);
    row->setContentsMargins(0, 0, 0, 0);
    row->addWidget(keyLabel);
    row->addWidget(new QLabel("+", both));
    row->addWidget(wheelLabel);
    return both;
}

static void addMouseWheel(settingsForm *form)
{
    viewPortSettings &vS = viewPortSettings::instance();
    const QList<QPair<QString, int>> zooms = {{QObject::tr("zoom deformation"), int(Colin::u)}, {QObject::tr("zoom force"), int(Colin::N)}, {QObject::tr("zoom moment"), int(Colin::M)}};
    form->addList(wheelWith(QObject::tr("Ctrl", "mouse wheel modifier | Control"), form), zooms, vS.wheelMod(Qt::ControlModifier), [&vS](int e)
                  { vS.setCtrlMod(Colin::Elements(e)); });
    form->addList(wheelWith(QObject::tr("Shift", "mouse wheel modifier | Shift"), form), zooms, vS.wheelMod(Qt::ShiftModifier), [&vS](int e)
                  { vS.setShiftMod(Colin::Elements(e)); });
    form->addList(wheelWith(QObject::tr("Alt", "mouse wheel modifier | Alt"), form), zooms, vS.wheelMod(Qt::AltModifier), [&vS](int e)
                  { vS.setAltMod(Colin::Elements(e)); });
}

sWidget::sWidget(QWidget *parent) :
    page(parent)
{
    settings = NULL;
    QPushButton *restoreB = new QPushButton(tr("restore settings"), this);
    connect(restoreB, &QPushButton::clicked, this, &sWidget::restore);

    layout = new QVBoxLayout(widget());
    layout->addWidget(restoreB, 0, Qt::AlignLeft);
    layout->addStretch(1);
    showSettings();
}

// again after a change from outside, the widgets read the settings when they are made
void sWidget::showSettings()
{
    delete settings;
    settingsForm *form = new settingsForm(this);
    settings = form;
    layout->insertWidget(0, form, 0, Qt::AlignLeft); // as wide as it needs

    form->addTitle(tr("Units"));
    addUnits(form);

    form->addTitle(tr("Appearance"));
    addLook(form);

    form->addTitle(tr("Calculation page"));
    addCalculationPage(form);

    form->addTitle(tr("Colors"));
    form->addText(tr("Click on a color to change it. The light and the dark mode have their own colors."));
    form->addWide(new colorSettingsWidget(form));

    form->addTitle(tr("Mouse wheel"));
    addMouseWheel(form);

    form->addTitle(tr("Shortcuts"));
    form->addText(tr("Click on an action and press the new keys. Esc keeps the old shortcut, Backspace removes it.\n"
                     "The context menu restores it."));
    form->addWide(new shortcutSettingsWidget(form));
}

void sWidget::restore()
{
    QSettings saved("clazzes.org", "Colin");
    for(const char *group : {"appearance", "colors", "colorsDark", "elements", "modifier", "drawing", "notebook", "EH"})
        saved.remove(group);
    appearance::instance().loadSettings();
    unitSettings::instance().loadSettings();
    viewPortSettings::instance().loadSettings();
    shortcutSettings::instance().restoreAll();

    showSettings();
}
