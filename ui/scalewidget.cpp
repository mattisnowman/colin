// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "scalewidget.h"

#include <QHBoxLayout>

scaleWidget::scaleWidget(QWidget *parent) :
    QWidget(parent)
{
    setLayout(new QHBoxLayout());
    layout()->setContentsMargins(0, 0, 0, 0);
    down = newButton(Colin::drawZoomOut);
    slider = new QSlider(Qt::Horizontal, this);
    layout()->addWidget(slider);
    up = newButton(Colin::drawZoomIn);
    restore = newButton(Colin::drawZoomAll);
    end = 1;
    setFixedWidth(260);
}

QToolButton *scaleWidget::newButton(const Colin::Action &icon)
{
    QToolButton *b = new QToolButton(this);
    b->setIcon(colinIcons::instance().icon(icon));
    layout()->addWidget(b);
    return b;
}
