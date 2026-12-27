/***********************************************************
 * Colin
 *
 * Copyright (C) 2011 Matthias Rauter (matthias@rauter.it)
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 3
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, see
 *
 * http://www.gnu.org/licenses/.
 *
 * Author: Matthias Rauter
 *
 ***********************************************************/

#ifndef VIEWPORT_H
#define VIEWPORT_H

#include <QWheelEvent>
#include <QBasicTimer>
#include <QStyle>
#include <QTime>
#include <QBitmap>
#include <QApplication>

#include "grid.h"
#include "filelist.h"
#include "structpainter.h"
#include "catcher.h"
#include "colinicons.h"
#include "termovaluewidget.h"
#include "combinationselector.h"
#include "drawselectionwidget.h"
#include "selectorbutton.h"
#include "viewporttooltip.h"

class viewport : public QWidget
{
    Q_OBJECT
public:
    viewport(Structure *tw, int id, QWidget *parent = 0);
    void paintEvent(QPaintEvent *);
    void wheelEvent(QWheelEvent *e);
    void resizeEvent(QResizeEvent *);
    void moveEvent(QMoveEvent *);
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
        update();
    }
    static void setToPaste(Structure *tw) { toPaste_ = tw; }
    static void removeToPaste()
    {
        delete toPaste_;
        toPaste_ = 0;
        viewPortSettings::instance().setClipBoard(Colin::noRequest);
    }

signals:
    void maximizeMe();
    void hideMe();
    void showAll();
    void viewMoved();
    void basePoint(QPointF);
public slots:
    void setFullyArea(bool doI);
    void placeSelectors();
    void emit_maximizeMe() { emit maximizeMe(); }
    void emit_hideMe() { emit hideMe(); }
    void emit_showAll() { emit showAll(); }
    void setDrawCursor(Colin::Action a);
    void setClipCursor(Colin::clipboardAction a);
    void renewCursor(); // its icon follows the light and dark mode
    void newTemp(double val, int type);

private slots:
    void endMoveOfErased();

private:
    const int &id() const { return id_; }

    Structure *tw;
    int id_;
    QTransform view_;
    QTransform viewToPixels() const;
    void setGlobalMatrix(const QTransform &m);

    QPointF basePointAt(QPointF p) const;
    int nodeAt(const QPointF &p, const catcher::CatchCases &cC, const int &catched, const int &aditional = -1);
    void addNode(QPointF p);
    void addBeam(QPointF p);
    void addSupport(QPointF p);
    void addNLoad(QPointF p);
    void addSLoad(QPointF p);
    void addTemp(QPointF p);
    void addJoint(QPointF p);
    void addDoubleLoad(QPointF p);

    Load drawnLoad(const QPointF &pos) const;
    catcher::CatchCases drawnLoadSnap() const;
    void addDrawnLoad(QPointF p);

    catcher::CatchCases visibleOnly(const catcher::CatchCases &c) const;
    catcher::CatchCases moveSnap() const;
    void findMoveObject(QPointF p);
    void endMove();
    void openMenu(const QPoint &at);

    void drawStruct(QPainter *p);
    void drawCursorAxes(QPainter *p);
    void drawCoordinate(QPainter *p, const double &value, QPoint pos, bool above);
    void drawCurrentObject(QPainter *p, const QPointF &cursorpos);
    void translate(const QPoint &p);
    void selectRect(const QRect &r);
    void selectNearest(QPointF p);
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

    bool mouseIsOverChild;

    static catcher::CatchCases movingObject;
    static Structure *toPaste_;

    // not static: they read the settings, which the browser only has once main() runs
    viewPortSettings *vS = &viewPortSettings::instance();
    structPainter sPainter;
    calculationMarks marks;

    void inline fuzzyNull(QPointF *p) const
    {
        if(qFuzzyIsNull(p->x()))
            p->setX(0);
        if(qFuzzyIsNull(p->y()))
            p->setY(0);
    }
};

#endif // VIEWPORT_H
