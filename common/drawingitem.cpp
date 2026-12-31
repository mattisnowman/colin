// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "drawingitem.h"

#include <QCanvasPainterItemRenderer>

#include "drawing.h"

/* Paints in the thread of the graphics card. The window only waits for synchronizeData() */
class drawingRenderer : public QCanvasPainterItemRenderer
{
protected:
    void synchronizeData(QCanvasPainterItem *item) override
    {
        drawingView *view = static_cast<drawingItem *>(item)->view();
        shapes = view ? view->shapes() : QList<shape>();
    }
    void paint(QCanvasPainter *p) override;

private:
    QList<shape> shapes;
};

void drawingRenderer::paint(QCanvasPainter *p)
{
    p->setLineJoin(QCanvasPainter::LineJoin::Round);
    for(const shape &s : std::as_const(shapes))
    {
        p->beginPath();
        p->addPath(s.path);
        if(s.width > 0)
        {
            p->setStrokeStyle(s.color);
            p->setLineWidth(s.width);
            p->setLineCap(s.ends == Qt::RoundCap ? QCanvasPainter::LineCap::Round : QCanvasPainter::LineCap::Butt);
            p->setHighQualityStroking(s.color.alpha() < 255); // the line is not darker where it crosses itself
            p->stroke();
            continue;
        }
        if(s.gradient)
            p->setFillStyle(*s.gradient);
        else
            p->setFillStyle(s.color);
        p->fill(s.path.fillRule() == Qt::WindingFill ? QCanvasPainter::FillRule::NonZero : QCanvasPainter::FillRule::EvenOdd);
        if(s.isFramed)
        {
            p->setStrokeStyle(faded(s.ink, 110));
            p->setLineWidth(1);
            p->setHighQualityStroking(false);
            p->stroke();
        }
        for(const shape::textPiece &piece : s.text)
        {
            p->setFillStyle(s.ink);
            p->setFont(piece.font);
            p->fillText(piece.text, piece.place);
        }
    }
}

drawingItem::drawingItem(QQuickItem *parent) :
    QCanvasPainterItem(parent)
{
    setFillColor(Qt::transparent);
    setAlphaBlending(true);
    setAcceptedMouseButtons(Qt::AllButtons);
    setAcceptHoverEvents(true);
}

QCanvasPainterItemRenderer *drawingItem::createItemRenderer() const
{
    return new drawingRenderer;
}

void drawingItem::setView(drawingView *v)
{
    view_ = v;
    const auto showCursor = [this]
    { setCursor(view_->cursor()); };
    connect(v, &drawingView::changed, this, [this]
            { update(); });
    connect(v, &drawingView::cursorChanged, this, showCursor);
    showCursor();
}

void drawingItem::geometryChange(const QRectF &now, const QRectF &before)
{
    QCanvasPainterItem::geometryChange(now, before);
    if(view_ && !now.isEmpty())
        view_->setSize(now.size().toSize());
}

void drawingItem::mousePressEvent(QMouseEvent *e)
{
    forceActiveFocus();
    view_->press(e);
    view_->setMouse(e->position()); // a finger does not hover
}

void drawingItem::mouseMoveEvent(QMouseEvent *e)
{
    view_->drag(e);
    view_->setMouse(e->position());
}

void drawingItem::mouseReleaseEvent(QMouseEvent *e)
{
    view_->release(e);
    view_->setMouse(contains(e->position()) ? std::optional(e->position()) : std::nullopt);
}

void drawingItem::mouseDoubleClickEvent(QMouseEvent *e)
{
    view_->doubleClick(e);
    view_->setMouse(e->position());
}

void drawingItem::hoverLeaveEvent(QHoverEvent *)
{
    if(view_)
        view_->setMouse({});
}
