// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef STRUCTUREVIEWS_H
#define STRUCTUREVIEWS_H

#include "structureview.h"

/* The four views of a file. The linked ones move together, at least one is always visible */
class structureViews : public QObject
{
    Q_OBJECT
public:
    explicit structureViews(Structure *tw, startedObject *started, QObject *parent = nullptr);

    structureView *at(int i) const { return views.at(i); }
    const QList<structureView *> &all() const { return views; }

    const QList<int> &visible() const { return visible_; }
    void setVisible(const QList<int> &shown);
    void showAll();

    void zoomAll();
    void showOpened(); // all of it in every size, until it is seen
    void zoom(const double &factor);
    void setMarks(const calculationMarks &marks);
    const Result *highlighted() const; // with its line at the mouse, null for none
    void update();

signals:
    void visibleChanged();

private:
    void link(int i);
    void follow(structureView *v);
    void highlight();

    Structure *tw;
    QList<structureView *> views;
    QList<int> visible_ = {0};
    bool isOpened = false; // and not seen yet
};

#endif // STRUCTUREVIEWS_H
