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

#include "cwidget.h"

#include <algorithm>

cWidget::cWidget(Structure *tw, QWidget *parent) :
    QWidget(parent)
{
    for(int i = 0; i < 4; i++)
    {
        viewport *v = new viewport(tw, i, this);
        views.append(v);

        connect(v, SIGNAL(maximizeMe()),
                          this, SLOT(maximizeView()));

        connect(v, SIGNAL(hideMe()),
                          this, SLOT(hideView()));

        connect(v, SIGNAL(showAll()),
                          this, SLOT(showAll()));

        connect(v, &viewport::viewMoved, this, [=, this]()
                { follow(v); });

        connect(v, SIGNAL(basePoint(QPointF)),
                          this, SLOT(emitBasePoint(QPointF)));
    }
    connect(&viewPortSettings::instance(), &viewPortSettings::linkedChanged, this, &cWidget::link);

    rowmax_ = ceil(sqrt(views.size()));
    QHBoxLayout *layout = new QHBoxLayout(this);
    layout->setSpacing(0);
    layout->setContentsMargins(QMargins(0, 0, 0, 0));
    for(int column = 0; column < rowmax_; column++)
    {
        QVBoxLayout *l = new QVBoxLayout();
        layout->addLayout(l);
        for(int i = column; i < views.size(); i += rowmax_)
            l->addWidget(views.at(i));
    }

    for(int i = 1; i < views.size(); i++)
        views.at(i)->hide();
    updateButtons();
}

void cWidget::setVisibleViews(const QList<int> &visible)
{
    if(visible.isEmpty())
        return;
    for(int i = 0; i < views.size(); i++)
        views.at(i)->setVisible(visible.contains(i));
    updateButtons();
}

void cWidget::maximizeView()
{
    setVisibleViews({int(views.indexOf(static_cast<viewport *>(sender())))});
}

void cWidget::hideView()
{
    static_cast<QWidget *>(sender())->hide();
    updateButtons();
}

void cWidget::showAll()
{
    foreach(viewport *v, views)
        v->show();
    updateButtons();
}

// a viewport without others has a different button
void cWidget::updateButtons()
{
    const int shown = std::count_if(views.begin(), views.end(), [](viewport *v)
                                    { return !v->isHidden(); });
    foreach(viewport *v, views)
        v->setFullyArea(shown == 1);
}

// viewport i gets the view of the other linked viewports. without one it keeps its own
void cWidget::link(int i)
{
    viewport *leader = views.at(i);
    foreach(viewport *other, views)
    {
        if(other != views.at(i) && other->isLinked() && !other->isHidden())
            leader = other;
    }
    follow(leader);
}

// v has moved: if it is linked, the other linked viewports get its view
void cWidget::follow(viewport *v)
{
    repaintyourChildren();
    if(!v->isLinked())
        return;
    foreach(viewport *other, views)
    {
        if(other->isLinked())
            other->setView(v->view());
    }
}

void cWidget::zoomAll(const QRectF &r)
{
    QSizeF smallest = size(); // of the linked viewports in their sizeUnit(), they have the same view
    foreach(viewport *v, views)
    {
        if(v->isVisible() && v->isLinked())
            smallest = smallest.boundedTo(QSizeF(v->size()) / v->sizeUnit());
    }
    foreach(viewport *v, views)
    {
        if(v->isVisible())
            v->zoomRect(r, v->isLinked() ? smallest * v->sizeUnit() : v->size(), true);
    }
}

void cWidget::zoom(const double &factor)
{
    bool linkedDone = false; // the other linked viewports follow the first one
    foreach(viewport *v, views)
    {
        if(!v->isVisible() || (v->isLinked() && linkedDone))
            continue;
        v->zoomAt(QRectF(v->rect()).center(), factor);
        linkedDone = linkedDone || v->isLinked();
    }
}

void cWidget::setMarks(const calculationMarks &marks)
{
    foreach(viewport *v, views)
        v->setMarks(marks);
}

void cWidget::repaintyourChildren()
{
    foreach(QWidget *w, views)
    {
        w->update();
    }
}
