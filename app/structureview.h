// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef STRUCTUREVIEW_H
#define STRUCTUREVIEW_H

#include <QBasicTimer>
#include <QPixmap>

#include "catcher.h"
#include "colinicons.h"
#include "drawingview.h"
#include "drawnstructure.h"
#include "calculationmarks.h"
#include "loadshapes.h"
#include "startedobject.h"
#include "structuremodel.h"
#include "unitsettings.h"

/* What a viewport shows of the structure, and what the mouse does there with the active tool */
class structureView : public drawingView
{
    Q_OBJECT
    QML_NAMED_ELEMENT(StructureView)
    QML_UNCREATABLE("")
    Q_PROPERTY(int number READ number CONSTANT)
    // of the beam that was clicked with this tool
    Q_PROPERTY(bool asksTemperature READ asksTemperature NOTIFY changed)
    Q_PROPERTY(QPointF heatedPlace READ heatedPlace NOTIFY changed) // the middle of the beam
    Q_PROPERTY(double temperature READ temperature WRITE setTemperature NOTIFY temperatureChanged)
    Q_PROPERTY(bool isDifference READ isDifference WRITE setDifference NOTIFY temperatureChanged)
public:
    structureView(Structure *tw, startedObject *started, int number, QObject *parent = nullptr);

    int number() const { return number_; }
    drawingGrid grid() const override;
    QList<shape> shapes() override;
    mouseMarks marks() override;
    objectTip tip() override;
    QPixmap resultsAtMouse(const double &pixelRatio) const;
    QCursor cursor() const override { return cursor_; }

    void setSize(const QSize &s) override;
    const QSize &size() const { return size_; }
    void press(const QMouseEvent *e) override;
    void drag(const QMouseEvent *e) override;
    void release(const QMouseEvent *e) override;
    void wheel(const QWheelEvent *e) override;

    bool asksTemperature() const { return started->temperature.view == number_; }
    QPointF heatedPlace() const;
    double temperature() const { return started->temperature.value; }
    void setTemperature(double value);
    bool isDifference() const { return started->temperature.isDifference; }
    void setDifference(bool on);
    Q_INVOKABLE void addTemperature();

    void zoomRect(const QRectF &r, const QSizeF &size, bool keepSpace = false); // meters into pixels
    void zoomAt(const QPointF &p, const double &factor);
    bool isLinked() const { return vS->isLinked(number_); }
    // what is seen, whatever the size: meters from the middle of the viewport, in units of sizeUnit()
    const QTransform &view() const { return view_; }
    void setView(const QTransform &v);
    double sizeUnit() const { return sqrt(double(size_.width()) * size_.height()); } // pixels
    QTransform globalMatrix() const { return view_ * viewToPixels(); }               // meters into pixels
    void setMarks(const calculationMarks &m)
    {
        calculated = m;
        emit changed();
    }

    std::optional<Load> loadTo(const QPointF &mouse) const; // that is just drawn, snapped

    const Result *pointed() const { return pointed_; } // the combination with its line at the mouse
    void setHighlighted(const Result *r) { highlighted = r; }

signals:
    void menuWanted(const treeRow &place, const QPointF &at);
    void temperatureChanged();
    void viewMoved();
    void pointedChanged();
    void resized();
    void seen();

protected:
    void timerEvent(QTimerEvent *) override;
    void mouseMoved() override;

private:
    QRect rect() const { return QRect(QPoint(), size_); }
    void setCursor(const QCursor &c)
    {
        cursor_ = c;
        emit cursorChanged();
    }
    void startTool();
    void renewCursor(); // its icon follows the light and dark mode

    Structure *tw;
    startedObject *started;
    int number_;
    QSize size_ = QSize(640, 480); // until there is a window
    QTransform view_;
    QTransform viewToPixels() const;
    void setGlobalMatrix(const QTransform &m);

    QPointF basePointAt(QPointF p) const;
    void clickClipboard(const QPointF &p);
    void pasteLoad(int nodeOrBeam);
    catcher::Catch catchAt(const QPointF &mouse, const catcher::CatchCases &cases, bool ignoreOff = false) const
    {
        return catcher::instance().catchAt(*tw, *started, vS->toDraw(), mouse, cases, globalMatrix(), ignoreOff);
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

    Colin::Elements shownElements() const;
    const Structure *pasted() const; // null if nothing is pasted
    void findPointed();
    bool canDrag() const { return vS->toClip() == Colin::noRequest && vS->toDraw() == Colin::DrawMove && started->dragged() == startedObject::Nothing; }
    bool drawsLoad() const { return started->isStarted() && Colin::testForLoad(vS->toDraw()); }
    catcher::Catch catchFor(const QPointF &mouse) const;
    diagramPlace diagramAt(const QPointF &mouse) const; // only where nothing else is found

    Load drawnLoad(const QPointF &pos) const;
    catcher::CatchCases drawnLoadSnap() const;
    void addDrawnLoad(const QPointF &p);

    catcher::CatchCases visibleOnly(const catcher::CatchCases &c) const;
    catcher::CatchCases moveSnap() const;
    void findMoveObject(const QPointF &p);
    void endMove();
    void openMenu(const QPointF &at);

    void translate(const QPoint &p);
    void selectRect(const QRect &r);
    void selectNearest(const QPointF &p);
    void zoomClick(const QPointF &p);

    QBasicTimer hold; // runs until the touch is a long press
    QPoint lastMousePosition = QPoint(-100, 100);
    Qt::MouseButtons lastMouseButtons = Qt::NoButton;

    // not static: they read the settings, which the browser only has once main() runs
    viewPortSettings *vS = &viewPortSettings::instance();
    QCursor cursor_;
    calculationMarks calculated; // what the page of the calculation points at
    const Result *pointed_ = nullptr;
    const Result *highlighted = nullptr; // in any viewport
};

#endif // STRUCTUREVIEW_H
