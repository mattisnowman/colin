// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SECTIONVIEW_H
#define SECTIONVIEW_H

#include <QTransform>

#include "colors.h"
#include "corners.h"
#include "editedsection.h"
#include "drawingview.h"
#include "drawnsection.h"
#include "unit.h"

/* The drawing of the cross section, to draw, select and move its parts with the mouse */
class sectionView : public drawingView
{
    Q_OBJECT
    QML_NAMED_ELEMENT(SectionView)
    QML_UNCREATABLE("")
    Q_PROPERTY(QString results READ results NOTIFY changed)
public:
    enum Tool
    {
        Rectangle = part::Rectangle, // to draw this part
        Circle = part::Circle,
        Sector = part::Sector,
        Polygon = part::Polygon,
        Move,   // and select
        Select, // with a frame
        Round   // corners
    };
    Q_ENUM(Tool)
    static bool draws(Tool t) { return t < Move; }
    enum Snap // sums of them
    {
        Grid = 1,
        Points = 2,
        Orthogonal = 4
    };
    Q_ENUM(Snap)

    explicit sectionView(editedSection *edited);
    void setSize(const QSize &s) override;
    drawingGrid grid() const override;
    QList<shape> shapes() override { return drawSection(drawing()); }
    mouseMarks marks() override;
    QString results() const;
    objectTip tip() override;
    QCursor cursor() const override;

    void setTool(Tool t);
    bool escape(); // stops the last thing the user started, false if there is none
    void setHole(bool on);
    void setSnap(int to) { snap = to; }
    void setCatchRange(int pixels) { catchRange = pixels; }
    void showTriangles(bool on); // of the polygons, for the calculation
    const QTransform &toPixels() const { return t; }

    void press(const QMouseEvent *e) override;
    void release(const QMouseEvent *e) override;
    void doubleClick(const QMouseEvent *e) override;
    void wheel(const QWheelEvent *e) override;
    Q_INVOKABLE void enter();                                                                  // the key: the polygon or the choice of the corners is complete
    Q_INVOKABLE void findCorners();                                                            // chooses none
    Q_INVOKABLE void setRadius(double number) { roundCorners(number / unit::current.factor); } // the answer to radiusWanted()

    Q_INVOKABLE void zoomAll();
    Q_INVOKABLE void zoomIn() { zoom(1.4, QRectF(QPointF(), size).center()); }
    Q_INVOKABLE void zoomOut() { zoom(1 / 1.4, QRectF(QPointF(), size).center()); }

signals:
    void editRequested(); // a double click on a part
    void menuWanted(const QPointF &at);
    void radiusWanted(const QString &text, double value, double from, double to, int decimals); // in the unit

protected:
    void mouseMoved() override;

private:
    enum Drag
    {
        Nothing,
        View,
        Parts,
        Point,
        Frame // to select
    };

    sectionDrawing drawing();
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
    bool selectsTouched() const { return last.x() < pressed.x(); }

    void click(const QPointF &pixel);  // the next point of the drawn part
    void moveTo(const QPointF &pixel); // the next point is not fixed yet
    void finishPolygon();
    void finish();

    void move(const QPointF &to);

    QList<corner> chosenCorners() const;
    int cornerAt(const QPointF &pixel) const; // -1 if there is none
    double mouseRadius();                     // from the last chosen one to the mouse, horizontally or vertically
    void askRadius();
    void roundCorners(double r); // the chosen ones
    int hoveredCorner() const;
    void openMenu(const QPointF &pixel);

    const section &shown() const; // with what is just moved
    QPointF cursorPoint();
    QString lengthText(double meters) const { return unit::current.text(meters) + " " + unit::current.name; }
    QStringList dimensionLines(const part &q, int point) const; // point: only this one of a polygon

    editedSection *edited;
    bool triangles = false;
    QTransform t; // from the section to pixels
    QSize size;
    bool fitted = true; // the view follows its size

    std::optional<part::Type> tool; // to draw
    bool hole = false;
    int snap = 0;
    int catchRange = 0;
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
    QPointF pressed, last; // places of the mouse, pixels
};

#endif // SECTIONVIEW_H
