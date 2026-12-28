// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "swidget.h"

#include <QSettings>

#include "colors.h"

static const int standardUnit = 1; // cm

sWidget::sWidget(QWidget *parent) :
    settingsPage(&colors::settings(), parent)
{
    unitIndex = qBound(0, QSettings().value("unit", standardUnit).toInt(), int(unit::all().size()) - 1);
    showSettings();
}

void sWidget::setUnit(int i)
{
    unitIndex = i;
    QSettings().setValue("unit", i);
    emit unitChanged();
}

void sWidget::fill(settingsForm *form)
{
    form->addTitle(tr("Units"));
    QList<QPair<QString, int>> units;
    for(int i = 0; i < unit::all().size(); i++)
        units.append({unit::all()[i].name, i});
    form->addList(tr("lengths"), units, unitIndex, [this](int i)
                  { setUnit(i); });
    addAppearance(form);
    addCalculationPage(form);
    addColors(form);
    addShortcuts(form);
}

void sWidget::restoreOthers()
{
    setUnit(standardUnit);
}
