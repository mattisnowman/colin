// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef DRAWINGVIEW_H
#define DRAWINGVIEW_H

#include <QCursor>
#include <QMouseEvent>
#include <QWheelEvent>
#include <optional>

#include "drawingparts.h"
#include "objecttip.h"
#include "shapes.h"

/* What a Drawing shows, and what the mouse does in it. It does not know the window */
class drawingView : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(DrawingView)
    QML_UNCREATABLE("")
    Q_PROPERTY(drawingGrid grid READ grid NOTIFY changed)
    Q_PROPERTY(bool hasMouse READ hasMouse NOTIFY mouseChanged)
    Q_PROPERTY(QPointF mouse READ mouse NOTIFY mouseChanged)
    Q_PROPERTY(mouseMarks marks READ marks NOTIFY mouseChanged)
    Q_PROPERTY(objectTip tip READ tip NOTIFY mouseChanged)
public:
    virtual drawingGrid grid() const = 0;
    virtual QList<shape> shapes() = 0; // for the next picture, the window waits for it
    virtual mouseMarks marks() = 0;
    virtual objectTip tip() = 0; // of what is at the mouse
    virtual QCursor cursor() const = 0;

    virtual void setSize(const QSize &s) = 0;
    virtual void press(const QMouseEvent *e) = 0;
    virtual void drag(const QMouseEvent *) {} // setMouse() follows
    virtual void release(const QMouseEvent *e) = 0;
    virtual void doubleClick(const QMouseEvent *e) { press(e); }
    virtual void wheel(const QWheelEvent *e) = 0;

    bool hasMouse() const { return mouse_.has_value(); }
    QPointF mouse() const { return mouse_.value_or(QPointF()); }
    void setMouse(const std::optional<QPointF> &p) // none outside and over a button
    {
        mouse_ = p;
        mouseMoved();
    }

signals:
    void changed();
    void mouseChanged(); // or what is there
    void cursorChanged();

protected:
    explicit drawingView(QObject *parent = nullptr) :
        QObject(parent)
    {
        connect(this, &drawingView::changed, this, &drawingView::mouseChanged);
    }
    virtual void mouseMoved() = 0;

private:
    std::optional<QPointF> mouse_;
};

#endif // DRAWINGVIEW_H
