// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef VIEWPORT_H
#define VIEWPORT_H

#include <QWheelEvent>
#include <QBasicTimer>
#include <QApplication>
#include <memory>

#include "structpainter.h"
#include "catcher.h"
#include "colinicons.h"
#include "document.h"
#include "termovaluewidget.h"
#include "combinationselector.h"
#include "drawselectionwidget.h"
#include "selectorbutton.h"
#include "viewporttooltip.h"

class viewport : public QWidget
{
    Q_OBJECT
public:
    viewport(document *doc, int id, QWidget *parent = 0);
    void paintEvent(QPaintEvent *);
    void wheelEvent(QWheelEvent *e);
    void resizeEvent(QResizeEvent *);
    void moveEvent(QMoveEvent *);
    void leaveEvent(QEvent *) { emit pointedAt(nullptr); }
    void showEvent(QShowEvent *) { redraw(); } // the settings can be different
    void mousePressEvent(QMouseEvent *e);
    void mouseReleaseEvent(QMouseEvent *e);
    void mouseMoveEvent(QMouseEvent *e);
    void timerEvent(QTimerEvent *);

    void zoomRect(const QRectF &r, const QSizeF &size, bool keepSpace = false); // meters into pixels
    void zoomAt(const QPointF &p, const double &factor);
    bool isLinked() const { return vS->isLinked(id()); }
    // what is seen, whatever the size: meters from the middle of the viewport, in units of sizeUnit()
    const QTransform &view() const { return view_; }
    void setView(const QTransform &v) { view_ = v; }
    double sizeUnit() const { return sqrt(double(width()) * height()); } // pixels
    QTransform globalMatrix() const { return view_ * viewToPixels(); } // meters into pixels
    void setMarks(const calculationMarks &m)
    {
        marks = m;
        redraw();
    }
    void highlight(const Result *r) // null for none
    {
        if(r == highlighted_)
            return;
        highlighted_ = r;
        redraw();
    }
    const Result *highlighted() const { return highlighted_; }
    static void setToPaste(Structure *tw) { toPaste_.reset(tw); }
    static void removeToPaste()
    {
        toPaste_.reset();
        viewPortSettings::instance().setClipBoard(Colin::noRequest);
    }

signals:
    void maximizeMe();
    void hideMe();
    void showAll();
    void viewMoved();
    void pointedAt(const Result *r); // its line is at the mouse, null for none
    void basePoint(QPointF);
public slots:
    void redraw(); // update() only draws what is at the mouse again
    void setFullyArea(bool doI);
    void placeSelectors();
    void setDrawCursor(Colin::Action a);
    void setClipCursor(Colin::clipboardAction a);
    void renewCursor(); // its icon follows the light and dark mode
    void newTemp(double val, Load::form typ);

private:
    const int &id() const { return id_; }

    Structure *tw;
    startedObject *started;
    int id_;
    QTransform view_;
    QTransform viewToPixels() const;
    void setGlobalMatrix(const QTransform &m);

    QPointF basePointAt(QPointF p) const;
    catcher::Catch catchAt(const QPointF &mouse, const catcher::CatchCases &cases, bool ignoreOff = false) const
    {
        return catcher::instance().catchAt(*tw, *started, mouse, cases, globalMatrix(), ignoreOff);
    }
    int nodeAt(const catcher::Catch &found);
    void addNode(const QPointF &p);
    void addBeam(const QPointF &p);
    void addSupport(const QPointF &p);
    void addNLoad(const QPointF &p);
    void addSLoad(const QPointF &p);
    void addTemp(const QPointF &p);
    void addJoint(const QPointF &p);
    void addDoubleLoad(const QPointF &p);

    // in the tooltip
    struct tip
    {
        QIcon icon;
        QString text, hint;
        QPixmap results;
    };
    bool drawsLoad() const { return started->isStarted() && Colin::testForLoad(vS->toDraw()); }
    catcher::Catch catchFor(const QPointF &mouse) const;
    diagramPlace diagramAt(const QPointF &mouse) const; // only where nothing else is found
    tip tipFor(const catcher::Catch &found) const;

    Load drawnLoad(const QPointF &pos) const;
    catcher::CatchCases drawnLoadSnap() const;
    void addDrawnLoad(const QPointF &p);

    catcher::CatchCases visibleOnly(const catcher::CatchCases &c) const;
    catcher::CatchCases moveSnap() const;
    void findMoveObject(const QPointF &p);
    void endMove();
    void openMenu(const QPoint &at);

    Colin::Elements shownElements() const;
    void drawPicture();
    void drawStruct(QPainter *p);
    void drawHints(QPainter *p);
    void drawMouse(QPainter *p);
    void drawCurrentObject(QPainter *p, const QPointF &cursorpos);
    void translate(const QPoint &p);
    void selectRect(const QRect &r);
    void selectNearest(const QPointF &p);
    void zoomClick(const QPointF &p);

    QBasicTimer hold; // runs until the touch is a long press
    QPoint lastMousePosition;
    Qt::MouseButtons lastMouseButtons;

    selectorButton *linker,
        *maximizer,
        *hider,
        *allshower;

    drawSelectionWidget *selec;
    combinationSelector *combinations;
    bool isTopLeft() const;

    viewPortToolTip *tooltip;

    static std::unique_ptr<Structure> toPaste_;

    // not static: they read the settings, which the browser only has once main() runs
    viewPortSettings *vS = &viewPortSettings::instance();
    calculationMarks marks;
    const Result *highlighted_ = nullptr;
    QPixmap picture; // the grid and the structure

    void inline fuzzyNull(QPointF *p) const
    {
        if(qFuzzyIsNull(p->x()))
            p->setX(0);
        if(qFuzzyIsNull(p->y()))
            p->setY(0);
    }
};

#endif // VIEWPORT_H
