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

cWidget::cWidget(wgv_tw *tw, QWidget *parent) :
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
    views.at(0)->setFullyArea(true);
    hasFullArea = 0;
    shown = 1;
}

void cWidget::setVisibleViews(const QByteArray &vis)
{
    if(vis.size() < views.size())
        return;
    if(vis == QByteArray(12, false))
        return;

    if(hasFullArea != -1)
        views.at(hasFullArea)->setFullyArea(false);
    int j = 0;
    for(int i = 0; i < views.size(); i++)
    {
        views.at(i)->setVisible(vis.at(i));
        if(vis.at(i))
        {
            j++;
            hasFullArea = i;
        }
    }
    shown = j;
    if(shown != 1)
        hasFullArea = -1;
    else
        views.at(hasFullArea)->setFullyArea(true);
}

void cWidget::maximizeView()
{
    for(int i = 0; i < views.size(); i++)
    {
        if(views.at(i) != sender())
        {
            views.at(i)->hide();
        }
        else
        {
            hasFullArea = i;
            views.at(i)->setFullyArea(true);
        }
    }
    static_cast<QWidget *>(sender())->show();
    shown = 1;
}

void cWidget::hideView()
{
    static_cast<QWidget *>(sender())->hide();
    shown--;
    if(shown == 1)
    {
        for(int i = 0; i < views.size(); i++)
        {
            if(!views.at(i)->isHidden())
            {
                hasFullArea = i;
                views.at(i)->setFullyArea(true);
                break;
            }
        }
    }
}

void cWidget::showAll()
{
    foreach(viewport *v, views)
    {
        v->show();
    }
    shown = views.size();
    if(hasFullArea > -1 && hasFullArea < views.size())
        views.at(hasFullArea)->setFullyArea(false);
    hasFullArea = -1;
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
            other->globalMatrix() = v->globalMatrix();
    }
}

void cWidget::zoomAll(const QRectF &r)
{
    QSize smallest = size(); // of the linked viewports, they have the same zoom
    foreach(viewport *v, views)
    {
        if(v->isVisible() && v->isLinked())
            smallest = smallest.boundedTo(v->size());
    }
    foreach(viewport *v, views)
    {
        if(v->isVisible())
            v->zoomRect(r, v->isLinked() ? smallest : v->size(), true);
    }
}

void cWidget::zoom(const double &factor)
{
    foreach(viewport *v, views)
    {
        v->globalMatrix().scale(factor, factor);
    }
    repaintyourChildren();
}

void cWidget::repaintyourChildren()
{
    foreach(QWidget *w, views)
    {
        w->update();
    }
}
