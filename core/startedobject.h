// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef STARTEDOBJECT_H
#define STARTEDOBJECT_H

#include <QObject>
#include <QPointF>

#include "structure.h"

/* What is drawn or dragged with the mouse and not finished: where a beam or a load
 * starts after the first of two clicks, or the object the mouse holds. All viewports
 * of a file share it. The numbers stay right when undo adds or removes objects */
class startedObject : public QObject
{
    Q_OBJECT
public:
    enum drag
    {
        Nothing,
        Fixed, // a beam, it can't be dragged
        NodePlace,
        LoadPlace, // to another node or beam
        LoadValue
    };

    explicit startedObject(Structure *tw);

    void startAtNode(const int &node);
    void startAtBeam(const int &beam, const QPointF &at);
    void startAtBeamEnd(const int &beam, const bool &right);
    void heat(const int &beam, const int &view); // its temperature is chosen in this viewport

    void hold(const drag &what, const int &object);
    void setStart(const QPointF &p) { start_ = p; }

    void finish(); // everything that was changed by dragging is one undo step

    bool isStarted() const { return node_ >= 0 || beam_ >= 0 || load_ >= 0; }
    const drag &dragged() const { return dragged_; }
    // -1 if there is none
    const int &node() const { return node_; }
    const int &beam() const { return beam_; }
    const int &load() const { return load_; }
    const QPointF &start() const { return start_; } // of a load, in meters

    struct thermometer
    {
        int view = -1; // none
        double value = 20;
        bool isDifference = false;
    };
    thermometer temperature;

signals:
    void erased(); // what was drawn or dragged, so it is finished

private:
    void inserted(int *object, const int &i);
    void removed(int *object, const int &i);

    Structure *tw;
    drag dragged_ = Nothing;
    int node_ = -1, beam_ = -1, load_ = -1;
    QPointF start_;
};

#endif // STARTEDOBJECT_H
