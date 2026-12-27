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

#include "toolpanel.h"

#include <QHBoxLayout>
#include <QLabel>

toolPanel::toolPanel(const Mode &m, QWidget *parent) :
    dropDown(parent),
    mode(m),
    slider(0)
{
    group = new QButtonGroup(this);
    group->setExclusive(mode == PickOne);

    connect(group, SIGNAL(idClicked(int)),
                          this, SLOT(click()));
}

void toolPanel::addTool(const int &id, const QIcon &icon, const QString &name)
{
    panelButton *b = new panelButton(icon, name, this);
    b->setCheckable(true);
    b->setGrayIfOff(mode == Switches);
    group->addButton(b, id);
    box->addWidget(b);
}

void toolPanel::addSlider(const QString &name, const QString &unit, const int &min, const int &max, const int &value)
{
    slider = new QSlider(Qt::Horizontal, this);
    slider->setRange(min, max);
    slider->setValue(value);
    slider->setFocusPolicy(Qt::NoFocus); // see keyPressEvent()

    QLabel *number = new QLabel(QString("%1 %2").arg(max).arg(unit), this);
    number->setFixedWidth(number->sizeHint().width());
    number->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    number->setText(QString("%1 %2").arg(value).arg(unit));

    QHBoxLayout *row = new QHBoxLayout();
    row->addWidget(new QLabel(name, this));
    row->addWidget(slider, 1);
    row->addWidget(number);
    box->addSpacing(box->spacing());
    box->addLayout(row);

    connect(slider, SIGNAL(valueChanged(int)),
                           this, SIGNAL(sliderChanged(int)));
    connect(slider, &QSlider::valueChanged, number, [=](int v)
            { number->setText(QString("%1 %2").arg(v).arg(unit)); });
}

int toolPanel::value() const
{
    int v = 0;
    foreach(QAbstractButton *b, group->buttons())
    {
        if(b->isChecked())
            v |= group->id(b);
    }
    return v;
}

void toolPanel::setValue(const int &v)
{
    foreach(QAbstractButton *b, group->buttons())
    {
        const int id = group->id(b);
        b->setChecked(mode == PickOne ? v == id : (v & id) == id);
    }
}

void toolPanel::setToolsEnabled(const bool &on)
{
    foreach(QWidget *w, findChildren<QWidget *>())
        w->setEnabled(on);
}

void toolPanel::click()
{
    if(mode == PickOne)
        hide();
    emit valueChanged(value());
}

void toolPanel::keyPressEvent(QKeyEvent *e)
{
    if(slider && slider->isEnabled() && (e->key() == Qt::Key_Left || e->key() == Qt::Key_Right))
        slider->triggerAction(e->key() == Qt::Key_Left ? QSlider::SliderSingleStepSub : QSlider::SliderSingleStepAdd);
    else
        dropDown::keyPressEvent(e);
}
