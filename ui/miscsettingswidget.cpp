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

#include "miscsettingswidget.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLabel>

#include "colinicons.h"
#include "unitsettings.h"
#include "viewportsettings.h"

miscSettingsWidget::miscSettingsWidget(QWidget *parent) :
    QWidget(parent)
{
    layout = new QGridLayout(this);
    viewPortSettings &vS = viewPortSettings::instance();
    unitSettings &uS = unitSettings::instance();

    addTitle(0, tr("mouse wheel"));
    const auto addModifier = [this](const int &row, const QString &key, const int &current, const std::function<void(int)> &set)
    {
        addPixmap(row, 0, []()
                  { return colinIcons::pixmap("mouse_wheel"); });
        addSign(row, 1, "+");
        addPixmap(row, 2, [=]()
                  { return colinIcons::instance().icon(key); });
        addSign(row, 3, "=");
        layout->addWidget(list({{tr("zoom deformation"), int(Colin::u)}, {tr("zoom force"), int(Colin::N)}, {tr("zoom moment"), int(Colin::M)}}, current, set), row, 4);
    };
    addModifier(1, tr("Ctrl", "mousewheel modificator | Control"), vS.wheelMod(Qt::ControlModifier), [&vS](int e)
                { vS.setCtrlMod(static_cast<Colin::Elements>(e)); });
    addModifier(2, tr("Shift", "mousewheel modificator | Shift"), vS.wheelMod(Qt::ShiftModifier), [&vS](int e)
                { vS.setShiftMod(static_cast<Colin::Elements>(e)); });
    addModifier(3, tr("Alt", "mousewheel modificator | Alt"), vS.wheelMod(Qt::AltModifier), [&vS](int e)
                { vS.setAltMod(static_cast<Colin::Elements>(e)); });

    addTitle(4, tr("units"));
    addRow(5, tr("material constants in"),
           list({{"N/m\u00b2", unitSettings::N_m2}, {"kN/m\u00b2", unitSettings::kN_m2}, {"kN/cm\u00b2", unitSettings::kN_cm2}, {"N/cm\u00b2", unitSettings::N_cm2}}, uS.EU(), [&uS](int u)
                { uS.setEEh(static_cast<unitSettings::EEH>(u)); }));
    addRow(6, tr("cross section in"),
           list({{"m", unitSettings::m}, {"cm", unitSettings::cm}, {"mm", unitSettings::mm}}, uS.IU(), [&uS](int u)
                { uS.setIEh(static_cast<unitSettings::ProfEH>(u)); }));
    addRow(7, tr("force/moment in"),
           list({{"N, N/m & Nm", unitSettings::Nm}, {"N, N/m & Ncm", unitSettings::Ncm}, {"kN, kN/m & kNm", unitSettings::kNm}, {"kN, kN/m & kNcm", unitSettings::kNcm}}, uS.PU(), [&uS](int u)
                { uS.setPEh(static_cast<unitSettings::PMEH>(u)); }));
    addRow(8, tr("precison"), number(2, 8, 0, uS.precison(), [&uS](double p)
                                     { uS.setPrecison(p); }));

    addTitle(9, tr("drawing"));
    addRow(10, tr("Antialiasing"), list({{tr("on (slow)"), true}, {tr("off (fast)"), false}}, vS.antialiasing(), [&vS](int on)
                                        { vS.setAntiAliasing(on); }));
    addRow(11, tr("result widget scale") + " [m\u2259pxl]", number(0, 1000, 2, vS.resultsWidgetScale(), [&vS](double s)
                                                                   { vS.setResultsWidgetScale(s); }));
    addRow(12, tr("scale moments") + " [m\u2259rad]", number(0, 1000, 2, vS.MtoRad(), [&vS](double r)
                                                             { vS.setMtoRad(r); }));

    for(int i = 0; i < 5; i++)
        layout->setRowMinimumHeight(i, 64);

    layout->setContentsMargins(100, 50, 10, 10);
}

void miscSettingsWidget::addTitle(const int &row, const QString &text)
{
    QLabel *title = new QLabel("[" + text + "]", this);
    QFont f = title->font();
    f.setPointSize(40);
    title->setFont(f);
    layout->addWidget(title, row, 0, 1, 4);
}

void miscSettingsWidget::addSign(const int &row, const int &column, const QString &text)
{
    QLabel *sign = new QLabel(text, this);
    QFont f = sign->font();
    f.setPointSize(16);
    sign->setFont(f);
    sign->setAlignment(Qt::AlignCenter);
    layout->addWidget(sign, row, column);
}

void miscSettingsWidget::addPixmap(const int &row, const int &column, const std::function<QPixmap()> &pixmap)
{
    QLabel *image = new QLabel(this);
    colinIcons::showPixmap(image, pixmap);
    layout->addWidget(image, row, column);
}

void miscSettingsWidget::addRow(const int &row, const QString &name, QWidget *field)
{
    QLabel *label = new QLabel(name, this);
    label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    layout->addWidget(label, row, 2);
    layout->addWidget(field, row, 3);
}

// set gets the number of the chosen entry
QWidget *miscSettingsWidget::list(const QList<QPair<QString, int>> &entries, const int &current, const std::function<void(int)> &set)
{
    QComboBox *box = new QComboBox(this);
    for(const QPair<QString, int> &e : entries)
        box->addItem(e.first, e.second);
    box->setCurrentIndex(box->findData(current));
    connect(box, &QComboBox::currentIndexChanged, this, [=](int i)
            { set(box->itemData(i).toInt()); });
    return box;
}

QWidget *miscSettingsWidget::number(const double &min, const double &max, const int &decimals, const double &current, const std::function<void(double)> &set)
{
    QDoubleSpinBox *box = new QDoubleSpinBox(this);
    box->setRange(min, max);
    box->setDecimals(decimals);
    box->setValue(current);
    connect(box, &QDoubleSpinBox::valueChanged, this, set);
    return box;
}
