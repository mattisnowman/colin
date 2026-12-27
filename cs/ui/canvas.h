/***********************************************************
 * Colin
 *
 * Copyright (C) 2026 Matthias Rauter (matthias@rauter.it)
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

#ifndef CANVAS_H
#define CANVAS_H

#include <QTransform>
#include <QWidget>
#include <optional>

#include "colors.h"
#include "corners.h"
#include "document.h"
#include "unit.h"

/* Shows the cross section to draw, select and move its parts with the mouse */
class canvas : public QWidget
{
    Q_OBJECT
public:
    enum Snap // sums of them
    {
        Grid = 1,
        Points = 2,
        Orthogonal = 4
    };

    explicit canvas(document *doc, QWidget *parent = nullptr);

    void setTool(std::optional<part::Type> type); // what to draw, or nothing to move and select
    void setSelecting();                          // the tool to select with a frame
    void setRounding();                           // the tool to round corners
    bool escape();                                // stops the last thing the user started, false if there is none
    void setHole(bool on);
    void setSnap(int to) { snap = to; }
    static QString snapIcon(int to); // its name
    void setUnit(const unit &u);
    void showTriangles(bool on); // of the polygons, for the calculation

public slots:
    void zoomAll();
    void zoomIn() { zoom(1.4, rect().center()); }
    void zoomOut() { zoom(1 / 1.4, rect().center()); }

signals:
    void editRequested(); // a double click on a part

protected:
    void paintEvent(QPaintEvent *) override;
    void leaveEvent(QEvent *) override;
    void resizeEvent(QResizeEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void mouseDoubleClickEvent(QMouseEvent *e) override;
    void keyPressEvent(QKeyEvent *e) override;
    void wheelEvent(QWheelEvent *e) override;
    void contextMenuEvent(QContextMenuEvent *e) override;

private:
    enum Drag
    {
        Nothing,
        View,
        Parts,
        Point,
        Frame // to select
    };

    void zoom(double factor, const QPointF &centre);
    QPointF toSection(const QPointF &pixel) const { return t.inverted().map(pixel); }
    // to the points of the parts in others, orthogonal to start or to the grid
    QPointF snapped(const QPointF &p, const QList<part> &others, const std::optional<QPointF> &start = {});
    // snapped, and not on the side of the mirror images
    QPointF drawingPoint(const QPointF &pixel, const QList<part> &others);
    int partAt(const QPointF &pixel) const;                   // -1 if there is none
    std::pair<int, int> handleAt(const QPointF &pixel) const; // part and its point, or -1
    void findHovered();
    void selectAt(const QPointF &pixel, bool add);
    void selectInFrame(bool add); // a click selects a single part
    // drawn to the right it selects what is completely inside, to the left also what it only touches
    bool selectsTouched() const { return mouse.x() < pressed.x(); }

    void click(const QPointF &pixel);  // the next point of the drawn part
    void moveTo(const QPointF &pixel); // the next point is not fixed yet
    void finishPolygon();
    void finish();

    void findCorners();
    QList<corner> chosenCorners() const;
    int cornerAt(const QPointF &pixel) const; // -1 if there is none
    double mouseRadius();                     // as far as the mouse is away from the last chosen one
    void askRadius();
    void roundCorners(double r); // the chosen ones
    void drawCorners(QPainter *p, const colors &c);

    void drawMirroredSide(QPainter *p, const colors &c) const;
    void drawMouseTip(QPainter *p, const QString &icon, const QStringList &lines) const;
    QStringList dimensionLines(const part &q, int point) const; // point: only this one of a polygon

    document *doc;
    unit lengthUnit;
    bool triangles = false;
    QTransform t;       // from the section to pixels
    bool fitted = true; // the view follows the size of the widget

    std::optional<part::Type> tool;
    bool hole = false;
    int snap = 0;
    int snappedTo = 0; // one of them, what the last point was snapped to
    std::optional<part> drawn;
    int nextPoint = 0;

    bool selectTool = false;

    bool roundTool = false;
    QList<corner> corners;
    QList<int> chosen;    // of the corners
    bool sizing = false;  // the mouse sets the radius
    double radius = 0.01; // the last one

    Drag drag = Nothing;
    section dragged; // while parts or a point are moved
    int dragPart = 0, dragPoint = 0;
    QPointF pressed, mouse; // pixels
};

#endif // CANVAS_H
