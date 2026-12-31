// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "structureviews.h"

structureViews::structureViews(Structure *tw, startedObject *started, QObject *parent) :
    QObject(parent),
    tw(tw)
{
    for(int i = 0; i < 4; i++)
    {
        structureView *v = new structureView(tw, started, i, this);
        views.append(v);
        connect(v, &structureView::viewMoved, this, [=, this]
                { follow(v); });
        connect(v, &structureView::pointedChanged, this, &structureViews::highlight);
        connect(v, &structureView::resized, this, [this]
                {
                    if(isOpened)
                        zoomAll(); });
        connect(v, &structureView::seen, this, [this]
                { isOpened = false; });
    }
    connect(&viewPortSettings::instance(), &viewPortSettings::linkedChanged, this, &structureViews::link);
}

void structureViews::setVisible(const QList<int> &shown)
{
    if(shown.isEmpty())
        return;
    visible_ = shown;
    emit visibleChanged();
}

void structureViews::showAll()
{
    viewPortSettings::instance().setFoundViews();
    setVisible({0, 1, 2, 3});
}

// view i gets the place of the other linked views. without one it keeps its own
void structureViews::link(int i)
{
    structureView *leader = views.at(i);
    for(const int &j : std::as_const(visible_))
        if(j != i && views.at(j)->isLinked())
            leader = views.at(j);
    follow(leader);
}

// v has moved: if it is linked, the other linked views get its place
void structureViews::follow(structureView *v)
{
    if(v->isLinked())
        for(structureView *other : std::as_const(views))
            if(other->isLinked())
                other->setView(v->view());
    update();
}

void structureViews::showOpened()
{
    isOpened = true;
    zoomAll();
}

void structureViews::zoomAll()
{
    const QRectF r = tw->boundingRect();
    QSizeF smallest(INFINITY, INFINITY); // of the linked views in their sizeUnit(), they show the same place
    for(const int &i : std::as_const(visible_))
        if(views.at(i)->isLinked())
            smallest = smallest.boundedTo(QSizeF(views.at(i)->size()) / views.at(i)->sizeUnit());
    for(const int &i : std::as_const(visible_))
        views.at(i)->zoomRect(r, views.at(i)->isLinked() ? smallest * views.at(i)->sizeUnit() : views.at(i)->size(), true);
}

void structureViews::zoom(const double &factor)
{
    bool linkedDone = false; // the other linked views follow the first one
    for(const int &i : std::as_const(visible_))
    {
        structureView *v = views.at(i);
        if(v->isLinked() && linkedDone)
            continue;
        v->zoomAt(QRectF(QPointF(), v->size()).center(), factor);
        linkedDone = linkedDone || v->isLinked();
    }
}

void structureViews::setMarks(const calculationMarks &marks)
{
    for(structureView *v : std::as_const(views))
        v->setMarks(marks);
}

const Result *structureViews::highlighted() const
{
    for(const structureView *v : views)
        if(v->pointed())
            return v->pointed();
    return nullptr;
}

void structureViews::highlight()
{
    for(structureView *v : std::as_const(views))
        v->setHighlighted(highlighted());
    update();
}

void structureViews::update()
{
    for(structureView *v : std::as_const(views))
        emit v->changed();
}
