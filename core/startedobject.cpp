// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "startedobject.h"

startedObject::startedObject(Structure *tw) :
    tw(tw)
{
    connect(tw, &Structure::addedNode, this, [this](int i)
            { inserted(&node_, i); });
    connect(tw, &Structure::addedBeam, this, [this](int i)
            { inserted(&beam_, i); });
    connect(tw, &Structure::addedLoad, this, [this](int i)
            { inserted(&load_, i); });
    connect(tw, &Structure::erasedNode, this, [this](int i)
            { removed(&node_, i); });
    connect(tw, &Structure::erasedBeam, this, [this](int i)
            { removed(&beam_, i); });
    connect(tw, &Structure::erasedLoad, this, [this](int i)
            { removed(&load_, i); });
}

void startedObject::inserted(int *object, const int &i)
{
    if(*object >= i)
        (*object)++;
}

void startedObject::removed(int *object, const int &i)
{
    if(*object > i)
        (*object)--;
    else if(*object == i)
    {
        *object = -1;
        finish();
        emit erased();
    }
}

void startedObject::startAtNode(const int &node)
{
    node_ = node;
    start_ = tw->node(node).toQPointF();
}

void startedObject::startAtBeam(const int &beam, const QPointF &at)
{
    beam_ = beam;
    start_ = at;
}

void startedObject::startAtBeamEnd(const int &beam, const bool &right)
{
    beam_ = beam;
    startAtNode(right ? tw->beam(beam).rightNodeI() : tw->beam(beam).leftNodeI());
}

void startedObject::heat(const int &beam, const int &view)
{
    beam_ = beam;
    temperature.view = view;
}

void startedObject::hold(const drag &what, const int &object)
{
    dragged_ = what;
    if(what == NodePlace)
        node_ = object;
    else if(what != Fixed)
        load_ = object;
    if(what == LoadValue)
        (tw->load(object).isOnBeam() ? beam_ : node_) = tw->load(object).at();
}

void startedObject::finish()
{
    if(load_ >= 0)
        tw->prepareFor(tw->load(load_));
    tw->endMove();
    dragged_ = Nothing;
    node_ = beam_ = load_ = -1;
    temperature = {};
}
