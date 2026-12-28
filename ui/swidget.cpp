// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "swidget.h"

#include <QSettings>

#include "colinicons.h"
#include "unitsettings.h"
#include "viewportsettings.h"

static void addUnits(settingsForm *form)
{
    unitSettings &uS = unitSettings::instance();
    form->addTitle(QObject::tr("Units"));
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

// a key and the mouse wheel
static QWidget *wheelWith(const QString &key, QWidget *parent)
{
    const int size = colinIcons::iconSize().height();
    QWidget *both = new QWidget(parent);
    QLabel *keyLabel = new QLabel(both);
    QLabel *wheelLabel = new QLabel(both);
    const auto showPixmaps = [=]()
    {
        keyLabel->setPixmap(colinIcons::key(key).scaledToHeight(size, Qt::SmoothTransformation));
        wheelLabel->setPixmap(colinIcons::pixmap("mouse_wheel", !appearance::isDark(), size));
    };
    showPixmaps();
    QObject::connect(&appearance::instance(), &appearance::changed, both, showPixmaps);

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
    form->addTitle(QObject::tr("Mouse wheel"));
    const QList<QPair<QString, int>> zooms = {
        {QObject::tr("zoom deformation"), int(Colin::u)},
        {QObject::tr("zoom forces"), int(Colin::N)},
        {QObject::tr("zoom moments"), int(Colin::M)},
        {QObject::tr("zoom forces and moments"), int(Colin::N | Colin::M)},
    };
    form->addList(wheelWith(QObject::tr("Ctrl", "mouse wheel modifier | Control"), form), zooms, vS.wheelMod(Qt::ControlModifier), [&vS](int e)
                  { vS.setCtrlMod(Colin::Elements(e)); });
    form->addList(wheelWith(QObject::tr("Shift", "mouse wheel modifier | Shift"), form), zooms, vS.wheelMod(Qt::ShiftModifier), [&vS](int e)
                  { vS.setShiftMod(Colin::Elements(e)); });
}

sWidget::sWidget(QWidget *parent) :
    settingsPage(&viewPortSettings::instance().colors(), parent)
{
    showSettings();
}

void sWidget::fill(settingsForm *form)
{
    viewPortSettings &vS = viewPortSettings::instance();
    addUnits(form);
    addAppearance(form);
    form->addList(tr("antialiasing"),
                  {{tr("on (slow)"), true}, {tr("off (fast)"), false}},
                  vS.antialiasing(), [&vS](int on)
                  { vS.setAntiAliasing(on); });
    addCalculationPage(form);
    addColors(form);
    addMouseWheel(form);
    addShortcuts(form);
}

void sWidget::restoreOthers()
{
    QSettings saved("clazzes.org", "Colin");
    for(const char *group : {"elements", "modifier", "drawing", "EH"})
        saved.remove(group);
    unitSettings::instance().loadSettings();
    viewPortSettings::instance().loadSettings();
}
