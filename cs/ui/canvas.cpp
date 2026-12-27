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

#include "canvas.h"

#include <QApplication>
#include <QInputDialog>
#include <QKeyEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <cmath>

#include "abstractcolintooltip.h"
#include "appearance.h"
#include "coverage.h"
#include "grid.h"
#include "gridlines.h"
#include "sectionpainter.h"
#include "svgicons.h"

static const double catchRange = 12, handleRange = 8; // pixels

canvas::canvas(document *doc, QWidget *parent) :
    QWidget(parent), doc(doc), lengthUnit(unit::all().first())
{
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setMinimumSize(200, 150);
    connect(doc, &document::changed, this, [this]
            {
                drag = Nothing;
                findCorners();
                update(); });
    connect(doc, &document::selectionChanged, this, qOverload<>(&QWidget::update));
    connect(doc, &document::hoveredChanged, this, qOverload<>(&QWidget::update));
    connect(&appearance::instance(), &appearance::changed, this, qOverload<>(&QWidget::update));
}

void canvas::setUnit(const unit &u)
{
    lengthUnit = u;
    update();
}

void canvas::setHole(bool on)
{
    hole = on;
    if(drawn)
        drawn->setHole(on);
    update();
}

void canvas::showTriangles(bool on)
{
    triangles = on;
    update();
}

// -------------------------------------------------------------------- view

void canvas::zoomAll()
{
    QRectF all = doc->current().extent();
    if(all.isEmpty())
        all = QRectF(-0.05, -0.05, 0.4, 0.4);
    t = fit(all, size());
    fitted = true;
    update();
}

void canvas::zoom(double factor, const QPointF &centre)
{
    const double limited = qBound(1e-8, t.m11() * factor, 1e12) / t.m11();
    t = t * QTransform::fromTranslate(-centre.x(), -centre.y()) * QTransform::fromScale(limited, limited) *
        QTransform::fromTranslate(centre.x(), centre.y());
    fitted = false;
    update();
}

void canvas::resizeEvent(QResizeEvent *)
{
    if(fitted)
        zoomAll();
}

void canvas::wheelEvent(QWheelEvent *e)
{
    zoom(std::pow(1.2, e->angleDelta().y() / 120.), e->position());
    findHovered();
}

// ---------------------------------------------------------------- what is where

// p if there is none
static QPointF nearestCorner(const QList<part> &parts, const QPointF &p, double range)
{
    QPointF nearest = p;
    for(const part &q : parts)
        for(const QPointF &c : q.cornerPoints())
            if(length(c - p) < range)
            {
                range = length(c - p);
                nearest = c;
            }
    return nearest;
}

// q gets the coordinates of target that p is near to, false if there are none
static bool catchLines(QPointF *q, const QPointF &p, const QPointF &target, double range)
{
    const bool x = std::abs(target.x() - p.x()) < range, y = std::abs(target.y() - p.y()) < range;
    if(x)
        q->setX(target.x());
    if(y)
        q->setY(target.y());
    return x || y;
}

QPointF canvas::snapped(const QPointF &p, const QList<part> &others, const std::optional<QPointF> &start)
{
    const double range = catchRange / t.m11(), cell = grid::cell(t.m11());
    QPointF q = p;
    if(snap & Points)
        q = nearestCorner(others, p, range);
    snappedTo = q != p ? Points : 0;
    if(snappedTo)
        return q;
    if(snap & Grid && catchLines(&q, p, QPointF(std::round(p.x() / cell) * cell, std::round(p.y() / cell) * cell), range))
        snappedTo = Grid;
    if(snap & Orthogonal && start && catchLines(&q, p, *start, range))
        snappedTo = Orthogonal;
    return q;
}

QString canvas::snapIcon(int to)
{
    return to == Grid ? "grid" : to == Points ? "node" : "ortho_g";
}

// the smallest one, a large part would hide what is inside of it
int canvas::partAt(const QPointF &pixel) const
{
    const QList<part> &parts = doc->current().parts;
    int found = -1;
    double smallest = 0;
    for(int i = 0; i < parts.size(); i++)
    {
        const double size = parts[i].area();
        if(parts[i].contains(toSection(pixel)) && (found == -1 || size < smallest))
        {
            found = i;
            smallest = size;
        }
    }
    return found;
}

std::pair<int, int> canvas::handleAt(const QPointF &pixel) const
{
    // several parts can have a corner there: the selected one, then the uppermost one
    QList<int> order = doc->selection();
    for(int i = doc->current().parts.size() - 1; i >= 0; i--)
        order.append(i);
    std::pair<int, int> found(-1, -1);
    double nearest = handleRange;
    for(const int i : order)
    {
        const QList<QPointF> handles = handlePositions(doc->current().parts[i], t);
        for(int k = handles.size() - 1; k >= 0; k--)
            if(length(handles[k] - pixel) < nearest)
            {
                nearest = length(handles[k] - pixel);
                found = {i, k};
            }
    }
    return found;
}

// the part that a click would select
void canvas::findHovered()
{
    const int handle = handleAt(mouse).first;
    doc->hover(tool || roundTool || drag != Nothing ? -1 : (handle >= 0 ? handle : partAt(mouse)));
}

void canvas::selectAt(const QPointF &pixel, bool add)
{
    const int i = partAt(pixel);
    QList<int> selection = doc->selection();
    if(add && i >= 0)
    {
        if(!selection.removeOne(i))
            selection.append(i);
        doc->select(selection);
    }
    else if(!selection.contains(i))
        doc->select(i >= 0 ? QList<int>{i} : QList<int>());
}

void canvas::selectInFrame(bool add)
{
    if(!add)
        doc->select({});
    if(length(mouse - pressed) < QApplication::startDragDistance())
    {
        selectAt(pressed, add);
        return;
    }
    const QRectF frame = QRectF(pressed, mouse).normalized();
    QList<int> selection = doc->selection();
    for(int i = 0; i < doc->current().parts.size(); i++)
    {
        const part &q = doc->current().parts[i];
        const bool caught = selectsTouched() ? t.map(q.path()).intersects(frame) : frame.contains(t.mapRect(q.bounds()));
        if(caught && !selection.contains(i))
            selection.append(i);
    }
    doc->select(selection);
}

// ----------------------------------------------------------------- drawing

void canvas::setTool(std::optional<part::Type> type)
{
    tool = type;
    selectTool = false;
    roundTool = false;
    findCorners();
    drawn.reset();
    drag = Nothing;
    doc->hover(-1);
    if(tool)
    {
        doc->select({});
        setCursor(Qt::CrossCursor);
    }
    else
        unsetCursor();
    update();
}

void canvas::setSelecting()
{
    setTool(std::nullopt);
    selectTool = true;
}

void canvas::setRounding()
{
    setTool(std::nullopt);
    doc->select({});
    roundTool = true;
    findCorners();
}

bool canvas::escape()
{
    if(drawn)
        drawn.reset();
    else if(!chosen.isEmpty())
        findCorners();
    else if(drag == Parts || drag == Point || drag == Frame)
        drag = Nothing;
    else
        return false;
    update();
    return true;
}

QPointF canvas::drawingPoint(const QPointF &pixel, const QList<part> &others)
{
    std::optional<QPointF> start;
    if(drawn && nextPoint > 0 && tool != part::Rectangle)
        start = drawn->points()[tool == part::Polygon ? nextPoint - 1 : 0];
    const QPointF p = snapped(toSection(pixel), others, start);
    const section &s = doc->current();
    return QPointF(s.symmetricY ? qMax(0., p.x()) : p.x(), s.symmetricX ? qMax(0., p.y()) : p.y());
}

void canvas::moveTo(const QPointF &pixel)
{
    QList<part> targets = doc->current().parts;
    if(*tool == part::Polygon && nextPoint > 0) // to its own points, but not to the moved one
        targets.append(part(part::Polygon, false, drawn->points().first(nextPoint)));
    const QPointF p = drawingPoint(pixel, targets);
    for(int i = nextPoint; i < drawn->points().size(); i++)
        drawn->setPoint(i, p);
}

void canvas::click(const QPointF &pixel)
{
    if(!drawn)
    {
        nextPoint = 0;
        drawn = part(*tool, hole, QList<QPointF>(qMax(1, part::pointCount(*tool))));
    }
    moveTo(pixel);
    if(*tool == part::Polygon)
    {
        const QList<QPointF> &points = drawn->points();
        const QPointF p = points.last();
        if(nextPoint > 2 && (p == points.first() || length(t.map(points.first()) - pixel) < catchRange))
        {
            finishPolygon();
            return;
        }
        if(nextPoint == 0 || p != points[nextPoint - 1])
        {
            drawn->insertPoint(points.size(), p);
            nextPoint++;
        }
    }
    else if(nextPoint == 0 || drawn->isValid())
    {
        nextPoint++;
        if(nextPoint == drawn->points().size())
            finish();
    }
}

void canvas::finishPolygon()
{
    const part before = *drawn;
    drawn->removePoint(nextPoint); // it is still moving
    if(drawn->isValid())
        finish();
    else
        drawn = before;
}

void canvas::finish()
{
    const part p = *drawn;
    drawn.reset();
    doc->add({p}, tr("draw %1").arg(p.name()));
}

// ----------------------------------------------------------------- corners

void canvas::findCorners()
{
    chosen.clear();
    sizing = false;
    if(roundTool)
        corners = ::findCorners(doc->current());
}

int canvas::cornerAt(const QPointF &pixel) const
{
    int found = -1;
    double nearest = catchRange;
    for(int i = 0; i < corners.size(); i++)
    {
        const corner &c = corners[i]; // others can be at the same point, but on another side
        const double distance = length(t.map(c.p + polar(1 / t.m11(), c.from + c.angle / 2)) - pixel);
        if(distance < nearest)
        {
            nearest = distance;
            found = i;
        }
    }
    return found;
}

QList<corner> canvas::chosenCorners() const
{
    QList<corner> list;
    for(const int i : chosen)
        list.append(corners[i]);
    return list;
}

double canvas::mouseRadius()
{
    const double r = length(toSection(mouse) - corners[chosen.last()].p), most = maxRadius(chosenCorners());
    const double steps = snapped(QPointF(r, r), {}).x(); // of the grid
    if(steps > most)
        snappedTo = 0;
    return qMin(steps, most);
}

void canvas::askRadius()
{
    const double most = maxRadius(chosenCorners());
    const int decimals = 6 - qRound(std::log10(lengthUnit.factor)); // to 1/1000 mm
    bool ok;
    const double number = QInputDialog::getDouble(this, tr("round corners"), tr("Radius in %1, up to %2:").arg(lengthUnit.name, lengthUnit.text(most)),
                                                  lengthUnit.value(qMin(radius, most)), lengthUnit.value(1e-6), lengthUnit.value(most), decimals, &ok);
    if(ok)
        roundCorners(number / lengthUnit.factor);
    else
        findCorners();
}

void canvas::roundCorners(double r)
{
    if(r <= 0)
        return;
    radius = r;
    QList<part> parts;
    for(const corner &c : chosenCorners())
        parts += rounding(c, radius);
    doc->add(parts, tr("round corners"));
}

// ------------------------------------------------------------------- mouse

static bool isAdding(const QMouseEvent *e)
{
    return e->modifiers() & (Qt::ControlModifier | Qt::ShiftModifier);
}

void canvas::mousePressEvent(QMouseEvent *e)
{
    if(e->button() == Qt::RightButton) // opens the menu or cancels, see contextMenuEvent()
        return;
    pressed = mouse = e->position();
    if(e->button() == Qt::MiddleButton)
        drag = View;
    if(e->button() != Qt::LeftButton)
        return;
    if(tool)
    {
        click(pressed);
        update();
        return;
    }

    if(sizing)
    {
        roundCorners(mouseRadius());
        return;
    }
    if(roundTool)
    {
        const int i = cornerAt(pressed);
        if(i < 0)
            drag = View;
        else if(!chosen.removeOne(i) || !isAdding(e))
            chosen.append(i);
        sizing = i >= 0 && !isAdding(e);
        update();
        return;
    }

    if(selectTool)
    {
        drag = Frame;
        return;
    }

    dragged = doc->current();
    snappedTo = 0;
    const bool add = isAdding(e);
    std::tie(dragPart, dragPoint) = handleAt(pressed);
    if(dragPart >= 0 && !add)
    {
        doc->select({dragPart});
        drag = Point;
    }
    else
    {
        selectAt(pressed, add);
        drag = partAt(pressed) >= 0 ? Parts : View;
    }
}

void canvas::mouseMoveEvent(QMouseEvent *e)
{
    const QPointF before = mouse;
    mouse = e->position();
    if(drag == View)
    {
        t *= QTransform::fromTranslate(mouse.x() - before.x(), mouse.y() - before.y());
        fitted = false;
    }
    else if(drawn)
        moveTo(mouse);
    else if(drag == Point || drag == Parts)
    {
        const section &s = doc->current();
        if(length(mouse - pressed) < QApplication::startDragDistance())
        {
            dragged = s;
            snappedTo = 0;
        }
        else if(drag == Point)
        {
            QList<part> others = s.parts;
            others.removeAt(dragPart);
            dragged.parts[dragPart] = s.parts[dragPart];
            dragged.parts[dragPart].setPoint(dragPoint, snapped(toSection(mouse), others, s.parts[dragPart].handles()[dragPoint]));
        }
        else
        {
            // the corner next to the mouse snaps
            const QPointF start = toSection(pressed);
            QList<part> moved, others;
            for(int i = 0; i < s.parts.size(); i++)
                (doc->selection().contains(i) ? moved : others).append(s.parts[i]);
            const QPointF corner = nearestCorner(moved, start, INFINITY);
            const QPointF d = snapped(corner + toSection(mouse) - start, others, corner) - corner;
            for(const int i : doc->selection())
            {
                dragged.parts[i] = s.parts[i];
                dragged.parts[i].translate(d);
            }
        }
    }
    else if(!tool && !selectTool)
        setCursor((roundTool ? cornerAt(mouse) : handleAt(mouse).first) >= 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
    findHovered();
    update();
}

void canvas::leaveEvent(QEvent *)
{
    doc->hover(-1);
    update();
}

void canvas::mouseReleaseEvent(QMouseEvent *e)
{
    if(e->button() == Qt::RightButton)
        return;
    // a part or a radius can also be drawn with the button held down
    if(e->button() == Qt::LeftButton && length(e->position() - pressed) > 2 * catchRange)
    {
        if(drawn)
            click(e->position());
        else if(sizing)
            roundCorners(mouseRadius());
    }

    const Drag finished = drag;
    drag = Nothing;
    if(finished == Frame)
        selectInFrame(isAdding(e));
    if(finished == Parts || finished == Point)
    {
        bool valid = true;
        for(const int i : doc->selection())
            valid = valid && dragged.parts[i].isValid();
        if(valid)
            doc->change(dragged, tr("move"), doc->selection());
    }
    findHovered();
    update();
}

void canvas::mouseDoubleClickEvent(QMouseEvent *e)
{
    if(e->button() != Qt::LeftButton)
        return;
    if(tool == part::Polygon && drawn)
    {
        finishPolygon();
        update();
    }
    else if(tool)
        mousePressEvent(e);
    else if(!roundTool && partAt(e->position()) >= 0)
        emit editRequested();
}

void canvas::keyPressEvent(QKeyEvent *e)
{
    const bool enter = e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter;
    if(enter && tool == part::Polygon && drawn)
    {
        finishPolygon();
        update();
    }
    else if(enter && !chosen.isEmpty())
        askRadius();
    else
        QWidget::keyPressEvent(e);
}

void canvas::contextMenuEvent(QContextMenuEvent *e)
{
    if(drawn || sizing || drag == Parts || drag == Point || drag == Frame)
    {
        escape();
        return;
    }
    if(e->reason() == QContextMenuEvent::Mouse)
        selectAt(e->pos(), false);
    QMenu::exec(actions(), e->globalPos(), nullptr, this);
}

// ---------------------------------------------------------------- painting

// at the mouse, like the results in Colin
void canvas::drawMouseTip(QPainter *p, const QString &icon, const QStringList &lines) const
{
    const QString text = lines.join("\n");
    const int iconSize = svgIcons::iconSize().width(), margin = 10;
    const QRect textRect = fontMetrics().boundingRect(QRect(0, 0, 400, 400), Qt::AlignLeft, text);
    QRect r(0, 0, textRect.width() + iconSize + 3 * margin, qMax(textRect.height(), iconSize) + 2 * margin - 4);
    r.moveTopLeft(mouse.toPoint() + QPoint(20, 20));
    if(r.right() > width())
        r.moveRight(mouse.x() - 20);
    if(r.bottom() > height())
        r.moveBottom(mouse.y() - 20);
    abstractColinToolTip::drawPanel(p, r, palette());
    svgIcons::svgIcon(icon).paint(p, r.left() + margin, r.top() + margin - 2, iconSize, iconSize);
    p->setPen(palette().color(QPalette::WindowText));
    p->drawText(r.adjusted(iconSize + 2 * margin, 0, 0, 0), Qt::AlignLeft | Qt::AlignVCenter, text);
}

void canvas::drawCorners(QPainter *p, const colors &c)
{
    const int hovered = !underMouse() ? -1 : (sizing ? chosen.last() : cornerAt(mouse));
    QList<corner> rounded = chosenCorners();
    const double r = sizing ? mouseRadius() : 0;
    p->setPen(QPen(c.selection, 1.5, Qt::DashLine));
    p->setBrush(Qt::NoBrush);
    if(r > 0)
        for(const corner &k : rounded)
            for(const part &q : rounding(k, r))
                p->drawPath(t.map(q.path()));
    if(hovered >= 0 && !chosen.contains(hovered))
        rounded.append(corners[hovered]);
    for(int i = 0; i < corners.size(); i++)
    {
        p->setPen(QPen(i == hovered || chosen.contains(i) ? c.selection : c.ink, 1.5));
        drawHandle(p, t.map(corners[i].p), c);
    }
    if(hovered >= 0)
        drawMouseTip(p, sizing && snappedTo ? snapIcon(snappedTo) : "round", {corners[hovered].inner ? tr("inner corner") : tr("outer corner"), (sizing ? "r = " + lengthUnit.text(r) : "r ≤ " + lengthUnit.text(maxRadius(rounded))) + " " + lengthUnit.name});
    else if(underMouse())
        drawMouseTip(p, "round", {tr("click on a corner,"), tr("with Ctrl on several")});
}

QStringList canvas::dimensionLines(const part &q, int point) const
{
    QStringList lines;
    QList<dimension> dimensions = q.dimensions();
    if(q.type() == part::Polygon)
        dimensions = dimensions.mid(2 * point, 2);
    for(const dimension &d : dimensions)
        lines << d.name + " = " + (d.kind == dimension::Angle ? numberText(d.value) + "°" : lengthUnit.text(d.value) + " " + lengthUnit.name);
    return lines;
}

// gray where nothing can be drawn, the mirror images are there
void canvas::drawMirroredSide(QPainter *p, const colors &c) const
{
    QRectF drawingSide = rect();
    if(doc->current().symmetricY)
        drawingSide.setLeft(qBound(0., t.dx(), double(width())));
    if(doc->current().symmetricX)
        drawingSide.setBottom(qBound(0., t.dy(), double(height())));
    QPainterPath mirrored; // the inner rectangle is a hole
    mirrored.addRect(rect());
    mirrored.addRect(drawingSide);
    p->fillPath(mirrored, faded(c.ink, 30));
}

void canvas::paintEvent(QPaintEvent *)
{
    const colors &c = colors::current();
    const bool moving = drag == Parts || drag == Point;
    const section &shown = moving ? dragged : doc->current();
    QPainter p(this);
    grid::draw(&p, t, rect(), c);
    drawMirroredSide(&p, c);
    grid::drawOrigin(&p, t);
    grid::drawScale(&p, t.m11(), c);
    drawSection(&p, t, shown, c, doc->selection(), triangles);
    if(doc->hovered() >= 0)
        p.fillPath(t.map(shown.parts[doc->hovered()].path()), faded(c.ink, 40));
    drawResults(&p, size(), shown, lengthUnit, c);

    if(drawn)
    {
        const bool open = drawn->type() == part::Polygon && drawn->points().size() < 3;
        p.setPen(QPen(open || drawn->isValid() ? (hole ? c.ink : c.area(shown.parts.size())) : c.selection, 1.5, Qt::DashLine));
        p.setBrush(Qt::NoBrush);
        p.drawPath(t.map(drawn->path()));
    }

    if(drag == Frame)
    {
        gridLines::drawFrame(&p, pressed, mouse, selectsTouched() ? Qt::DashLine : Qt::SolidLine);
        drawMouseTip(&p, "select", {selectsTouched() ? tr("all it touches") : tr("completely inside")});
    }

    if(roundTool)
        drawCorners(&p, c);
    else if(underMouse())
    {
        const auto icon = [this](const QString &name) { return snappedTo ? snapIcon(snappedTo) : name; };
        const QStringList kind = {hole ? tr("hole") : tr("area")}; // of what is drawn
        if(drawn)
            drawMouseTip(&p, icon(drawn->name()), kind + dimensionLines(*drawn, nextPoint));
        else if(tool)
        {
            const QPointF q = drawingPoint(mouse, doc->current().parts);
            p.setPen(QPen(hole ? c.ink : c.area(shown.parts.size()), 1.5));
            drawHandle(&p, t.map(q), c);
            drawMouseTip(&p, icon(part::name(*tool)), kind + QStringList{lengthUnit.text(q.x()) + ", " + lengthUnit.text(q.y())});
        }
        else if(drag == Point)
            drawMouseTip(&p, icon(shown.parts[dragPart].name()), dimensionLines(shown.parts[dragPart], dragPoint));
        else if(drag == Parts && !doc->selection().isEmpty())
        {
            const int i = doc->selection().first();
            const QPointF d = shown.parts[i].points().first() - doc->current().parts[i].points().first();
            drawMouseTip(&p, icon("move"), {tr("moved by"), lengthUnit.text(d.x()) + ", " + lengthUnit.text(d.y())});
        }
        else if(doc->hovered() >= 0)
        {
            const part &q = shown.parts[doc->hovered()];
            QStringList lines = {QString("#%1 %2").arg(doc->hovered() + 1).arg(q.isHole() ? tr("hole") : tr("area"))};
            if(q.type() != part::Polygon)
                lines << dimensionLines(q, 0);
            lines << "A = " + lengthUnit.text(q.area(), 2) + " " + lengthUnit.powerName(2);
            for(const mistake &m : findMistakes(shown))
                if(m.outline.containsPoint(toSection(mouse), Qt::OddEvenFill))
                    lines << (m.count > 1 ? tr("counted %1 times!").arg(m.count) : tr("nothing here to subtract from!"));
            drawMouseTip(&p, q.name(), lines);
        }
    }

    // frame
    p.setPen(Qt::darkGray); // seen on light and dark backgrounds
    p.setBrush(Qt::NoBrush);
    p.setRenderHint(QPainter::Antialiasing, false);
    p.drawRect(rect().adjusted(0, 0, -1, -1));
}
