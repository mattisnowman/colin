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

#include "scalepanel.h"

#include <QLabel>

#include "filelist.h"
#include "selectorbox.h"

static const int steps = 1000; // of a slider

scalePanel::scalePanel(QWidget *parent) :
    dropDown(parent),
    tw(0)
{
    const int space = 3 * selectorBox::offset; // the sliders have no boxes around them
    box->setContentsMargins(space, space, space, space);
    box->setSpacing(space);

    const QChar equals(0x2259);
    addScale(QString("u [m%1m]").arg(equals), {0, &Structure::scaleU, &Structure::setScaleU, &Structure::uMax, 0.03});
    addScale(QString("P [N%1m]").arg(equals), {0, &Structure::scaleP, &Structure::setScaleP, &Structure::pMax});
    addScale(QString("q [N/m%1m]").arg(equals), {0, &Structure::scaleLineLoad, &Structure::setScaleLineLoad, &Structure::lineLoadMax});
    addScale(QString("M [Nm%1m]").arg(equals), {0, &Structure::scaleM, &Structure::setScaleM, &Structure::mMax});
    addScale(tr("results at the mouse"), {0, &Structure::scaleResults, &Structure::setScaleResults, 0});

    connect(&filelist::instance(), SIGNAL(currentChanged(Structure*)),
                                          this, SLOT(setTw(Structure*)));

    connect(this, SIGNAL(aboutToShow()),
                         this, SLOT(setRanges()));
}

void scalePanel::addScale(const QString &name, scale s)
{
    s.widget = new scaleWidget(this);
    s.widget->setFixedHeight(selectorBox::height(fontMetrics()));
    s.widget->slider->setRange(0, steps);
    s.widget->slider->setTracking(false);
    s.widget->slider->setPageStep(steps / 10);
    s.widget->setEnabled(false); // until there is a file
    scales.append(s);

    QHBoxLayout *row = new QHBoxLayout();
    row->setSpacing(6 * selectorBox::offset);
    row->addWidget(new QLabel(name, this), 1);
    row->addWidget(s.widget);
    box->addLayout(row);

    const auto apply = [=, this]()
    { if(tw) (tw->*s.setValue)(s.widget->slider->sliderPosition() * s.widget->end / steps); };
    connect(s.widget->slider, &QSlider::sliderMoved, this, apply);
    connect(s.widget->slider, &QSlider::actionTriggered, this, apply); // a click next to the handle or the mouse wheel
    connect(s.widget->slider, SIGNAL(sliderReleased()),
                                     this, SLOT(setRanges()));
    connect(s.widget->down, &QAbstractButton::clicked, this, [=, this]()
            { multiply(s, 1 / 1.2); });
    connect(s.widget->up, &QAbstractButton::clicked, this, [=, this]()
            { multiply(s, 1.2); });
    connect(s.widget->restore, &QAbstractButton::clicked, this, [=, this]()
            { autoScale(s); });
}

void scalePanel::dumpTw(QObject *o)
{
    if(tw == o)
        tw = 0;
}

void scalePanel::setTw(Structure *t)
{
    if(tw)
        tw->disconnect(this);
    tw = t;

    foreach(const scale &s, scales)
        s.widget->setEnabled(tw);

    if(!tw)
        return;

    connect(tw, SIGNAL(destroyed(QObject*)),
                       this, SLOT(dumpTw(QObject*)));
    connect(tw, SIGNAL(changedScale()),
                       this, SLOT(showValues()));
    setRanges();
}

void scalePanel::showValues()
{
    foreach(const scale &s, scales)
        showValue(s);
}

void scalePanel::showValue(const scale &s)
{
    if(!s.widget->slider->isSliderDown())
        s.widget->slider->setValue(qRound(qMin((tw->*s.value)() / s.widget->end, 1.) * steps));
}

void scalePanel::multiply(const scale &s, const double &factor)
{
    if(!tw)
        return;
    (tw->*s.setValue)((tw->*s.value)() * factor);
    if((tw->*s.value)() > s.widget->end * 0.8)
        setRange(s);
}

// the slider ends at the double of the current value
void scalePanel::setRange(const scale &s)
{
    if(!tw)
        return;
    if((tw->*s.value)() > 0)
        s.widget->end = 2 * (tw->*s.value)();
    showValue(s);
}

void scalePanel::setRanges()
{
    foreach(const scale &s, scales)
        setRange(s);
}

// the biggest value of the results is drawn as large as a part of the structure
void scalePanel::autoScale(const scale &s)
{
    if(!tw)
        return;
    if(!s.max)
    {
        (tw->*s.setValue)(1);
        setRange(s);
        return;
    }
    const QRectF structure = tw->boundingNodeRect();
    const double max = (tw->*s.max)(),
                 size = s.part * qMax(structure.width(), structure.height());
    if(max <= 0 || size <= 0) // nothing to scale (e.g. no deformation)
        return;
    (tw->*s.setValue)(size / max);
    setRange(s);
}

void scalePanel::fitAll()
{
    foreach(const scale &s, scales)
        autoScale(s);
}

void scalePanel::autoScale()
{
    foreach(const scale &s, scales)
    {
        if(s.max) // the others fit any results
            autoScale(s);
    }
}
