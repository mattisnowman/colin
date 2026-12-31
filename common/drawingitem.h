// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef DRAWINGITEM_H
#define DRAWINGITEM_H

#include <QCanvasPainterItem>
#include <QPointer>

#include "drawingview.h"

/* Paints a view and gives it the mouse. DrawingBackground is below it, MouseMarks and ObjectTip are above */
class drawingItem : public QCanvasPainterItem
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Drawing)
    Q_PROPERTY(drawingView *view READ view WRITE setView REQUIRED)
public:
    explicit drawingItem(QQuickItem *parent = nullptr);

    drawingView *view() const { return view_; }
    void setView(drawingView *v);

protected:
    QCanvasPainterItemRenderer *createItemRenderer() const override;
    void geometryChange(const QRectF &now, const QRectF &before) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void mouseDoubleClickEvent(QMouseEvent *e) override;
    void wheelEvent(QWheelEvent *e) override { view_->wheel(e); }
    void hoverEnterEvent(QHoverEvent *e) override { view_->setMouse(e->position()); }
    void hoverMoveEvent(QHoverEvent *e) override { view_->setMouse(e->position()); }
    void hoverLeaveEvent(QHoverEvent *) override;

private:
    QPointer<drawingView> view_; // none while its tab is closed
};

#endif // DRAWINGITEM_H
