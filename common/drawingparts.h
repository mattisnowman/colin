// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef DRAWINGPARTS_H
#define DRAWINGPARTS_H

#include <QTransform>
#include <QtQmlIntegration/qqmlintegration.h>

#include "drawing.h"

/* What DrawingBackground.qml shows below a drawing */
struct drawingGrid
{
    Q_GADGET
    QML_VALUE_TYPE(drawingGrid)
    Q_PROPERTY(QPointF origin MEMBER origin CONSTANT)
    Q_PROPERTY(double zoom MEMBER zoom CONSTANT)
    Q_PROPERTY(double cell MEMBER cell CONSTANT)
    Q_PROPERTY(QColor background MEMBER background CONSTANT)
    Q_PROPERTY(QColor lines MEMBER lines CONSTANT)
    Q_PROPERTY(QColor ink MEMBER ink CONSTANT)
public:
    QPointF origin;
    double zoom = 1; // pixels per meter
    double cell = 1; // meters
    QColor background, lines, ink;
};

/* What MouseMarks.qml shows while something is drawn or selected */
struct mouseMarks
{
    Q_GADGET
    QML_VALUE_TYPE(mouseMarks)
    Q_PROPERTY(bool isLine MEMBER isLine CONSTANT)
    Q_PROPERTY(bool isFrame MEMBER isFrame CONSTANT)
    Q_PROPERTY(bool isDashed MEMBER isDashed CONSTANT)
    Q_PROPERTY(QPointF from MEMBER from CONSTANT)
    Q_PROPERTY(QPointF to MEMBER to CONSTANT)
    Q_PROPERTY(QString x MEMBER x CONSTANT)
    Q_PROPERTY(QString y MEMBER y CONSTANT)
public:
    bool isLine = false;
    bool isFrame = false;
    bool isDashed = false; // the frame
    QPointF from, to;      // at the mouse, maybe snapped
    QString x, y;          // the coordinates if a point is drawn
};

/* For QML */
class axis : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Axis)
    QML_SINGLETON
    Q_PROPERTY(QList<QColor> colors READ colors CONSTANT)
public:
    QList<QColor> colors() const { return {drawing::axisColor(0), drawing::axisColor(1), drawing::axisColor(2)}; }
};

#endif // DRAWINGPARTS_H
