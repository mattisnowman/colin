// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "cwidget.h"

#include <algorithm>

cWidget::cWidget(document *doc, QWidget *parent) :
    QWidget(parent)
{
    for(int i = 0; i < 4; i++)
    {
        viewport *v = new viewport(doc, i, this);
        views.append(v);

        connect(v, &viewport::maximizeMe, this, &cWidget::maximizeView);
        connect(v, &viewport::hideMe, this, &cWidget::hideView);
        connect(v, &viewport::showAll, this, &cWidget::showAll);

        connect(v, &viewport::viewMoved, this, [=, this]()
                { follow(v); });

        connect(v, &viewport::pointedAt, this, &cWidget::highlight);

        connect(v, &viewport::basePoint, this, &cWidget::basePoint);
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
    viewPortSettings::instance().foundViews = true;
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

void cWidget::highlight(const Result *r)
{
    foreach(viewport *v, views)
        v->highlight(r);
}

void cWidget::repaintyourChildren()
{
    foreach(viewport *v, views)
        v->redraw();
}
