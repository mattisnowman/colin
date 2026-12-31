// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "sectionview.h"

#include <QGuiApplication>
#include <QMouseEvent>
#include <QStyleHints>
#include <cmath>

#include "coverage.h"
#include "drawing.h"
#include "report.h"
#include "svgicons.h"

static const double handleRange = 8, dragRange = 24; // pixels

// so that rect is in the middle of the size, beside the results. The y axis goes up
static QTransform fit(const QRectF &rect, const QSize &all)
{
    const int results = 170;
    const QSize size(all.width() - (all.width() > 3 * results ? results : 0), all.height());
    const double margin = qMin(70., qMin(size.width(), size.height()) / 5.); // for the axes
    const double zoom = qMin(qMax(size.width() - 2 * margin, 50.) / rect.width(),
                             qMax(size.height() - 2 * margin, 50.) / rect.height());
    return QTransform(zoom, 0, 0, -zoom,
                      size.width() / 2. - zoom * rect.center().x(),
                      size.height() / 2. + zoom * rect.center().y());
}

static int dragDistance()
{
    return QGuiApplication::styleHints()->startDragDistance();
}

sectionView::sectionView(editedSection *edited) :
    edited(edited)
{
    connect(edited, &editedSection::changed, this, [this]
            {
                drag = Nothing;
                findCorners();
                emit changed(); });
    connect(edited, &editedSection::selectionChanged, this, &sectionView::changed);
    connect(edited, &editedSection::hoveredChanged, this, &sectionView::changed);
    connect(&appearance::instance(), &appearance::changed, this, &sectionView::changed);
    connect(this, &sectionView::changed, this, &sectionView::cursorChanged);
}

void sectionView::setHole(bool on)
{
    hole = on;
    if(drawn)
        drawn->setHole(on);
    emit changed();
}

void sectionView::showTriangles(bool on)
{
    triangles = on;
    emit changed();
}

// -------------------------------------------------------------------- view

void sectionView::zoomAll()
{
    QRectF all = edited->current().extent();
    if(all.isEmpty())
        all = QRectF(-0.05, -0.05, 0.4, 0.4);
    t = fit(all, size);
    fitted = true;
    emit changed();
}

void sectionView::zoom(double factor, const QPointF &centre)
{
    const double limited = qBound(1e-8, t.m11() * factor, 1e12) / t.m11();
    t = t * QTransform::fromTranslate(-centre.x(), -centre.y()) * QTransform::fromScale(limited, limited) *
        QTransform::fromTranslate(centre.x(), centre.y());
    fitted = false;
    emit changed();
}

void sectionView::setSize(const QSize &s)
{
    size = s;
    if(fitted)
        zoomAll();
    emit changed();
}

void sectionView::wheel(const QWheelEvent *e)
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

QPointF sectionView::snapped(const QPointF &p, const QList<part> &others, const std::optional<QPointF> &start)
{
    const double range = catchRange / t.m11(), cell = drawing::cell(t.m11());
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

static QString snapIcon(int to) // its name
{
    return to == sectionView::Grid ? "grid" : to == sectionView::Points ? "point"
                                                                        : "orthogonal";
}

// the smallest one, a large part would hide what is inside of it
int sectionView::partAt(const QPointF &pixel) const
{
    const QList<part> &parts = edited->current().parts;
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

std::pair<int, int> sectionView::handleAt(const QPointF &pixel) const
{
    // several parts can have a corner there: the selected one, then the uppermost one
    QList<int> order = edited->selection();
    for(int i = edited->current().parts.size() - 1; i >= 0; i--)
        order.append(i);
    std::pair<int, int> found(-1, -1);
    double nearest = handleRange;
    for(const int i : order)
    {
        const QList<QPointF> handles = handlePositions(edited->current().parts[i], t);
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
void sectionView::findHovered()
{
    const int handle = handleAt(last).first;
    edited->hover(tool || roundTool || drag != Nothing ? -1 : (handle >= 0 ? handle : partAt(last)));
}

void sectionView::selectAt(const QPointF &pixel, bool add)
{
    const int i = partAt(pixel);
    QList<int> selection = edited->selection();
    if(add)
    {
        if(i >= 0 && !selection.removeOne(i))
            selection.append(i);
        edited->select(selection);
    }
    else if(!selection.contains(i))
        edited->select(i >= 0 ? QList<int>{i} : QList<int>());
}

void sectionView::selectInFrame(bool add)
{
    if(!add)
        edited->select({});
    if(length(last - pressed) < dragDistance())
    {
        selectAt(pressed, add);
        return;
    }
    const QRectF frame = QRectF(pressed, last).normalized();
    QList<int> selection = edited->selection();
    for(int i = 0; i < edited->current().parts.size(); i++)
    {
        const part &q = edited->current().parts[i];
        const bool caught = selectsTouched() ? t.map(q.path()).intersects(frame) : frame.contains(t.mapRect(q.bounds()));
        if(caught && !selection.contains(i))
            selection.append(i);
    }
    edited->select(selection);
}

// ----------------------------------------------------------------- drawing

void sectionView::setTool(Tool t)
{
    tool = draws(t) ? std::optional(part::Type(t)) : std::nullopt;
    selectTool = t == Select;
    roundTool = t == Round;
    drawn.reset();
    drag = Nothing;
    edited->hover(-1);
    if(tool || roundTool)
        edited->select({});
    findCorners();
    emit changed();
}

QCursor sectionView::cursor() const
{
    if(tool)
        return Qt::BlankCursor; // there are lines through the mouse
    if(selectTool || roundTool)
        return Qt::ArrowCursor;
    return drag == Nothing ? Qt::OpenHandCursor : Qt::ClosedHandCursor;
}

bool sectionView::escape()
{
    if(drawn)
        drawn.reset();
    else if(!chosen.isEmpty())
        findCorners();
    else if(drag == Parts || drag == Point || drag == Frame)
        drag = Nothing;
    else
        return false;
    emit changed();
    return true;
}

QPointF sectionView::drawingPoint(const QPointF &pixel, const QList<part> &others)
{
    std::optional<QPointF> start;
    if(drawn && nextPoint > 0 && tool != part::Rectangle)
        start = drawn->points()[tool == part::Polygon ? nextPoint - 1 : 0];
    const QPointF p = snapped(toSection(pixel), others, start);
    const section &s = edited->current();
    return QPointF(s.symmetricY ? qMax(0., p.x()) : p.x(), s.symmetricX ? qMax(0., p.y()) : p.y());
}

void sectionView::moveTo(const QPointF &pixel)
{
    QList<part> targets = edited->current().parts;
    if(*tool == part::Polygon && nextPoint > 0) // to its own points, but not to the moved one
        targets.append(part(part::Polygon, false, drawn->points().first(nextPoint)));
    const QPointF p = drawingPoint(pixel, targets);
    for(int i = nextPoint; i < drawn->points().size(); i++)
        drawn->setPoint(i, p);
}

void sectionView::click(const QPointF &pixel)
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

void sectionView::finishPolygon()
{
    const part before = *drawn;
    drawn->removePoint(nextPoint); // it is still moving
    if(drawn->isValid())
        finish();
    else
        drawn = before;
}

void sectionView::finish()
{
    const part p = *drawn;
    drawn.reset();
    edited->add({p}, tr("draw %1").arg(p.name()));
}

// ----------------------------------------------------------------- corners

void sectionView::findCorners()
{
    chosen.clear();
    sizing = false;
    if(roundTool)
        corners = ::findCorners(edited->current());
}

int sectionView::cornerAt(const QPointF &pixel) const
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

QList<corner> sectionView::chosenCorners() const
{
    QList<corner> list;
    for(const int i : chosen)
        list.append(corners[i]);
    return list;
}

double sectionView::mouseRadius()
{
    const QPointF d = snapped(toSection(last), edited->current().parts) - corners[chosen.last()].p;
    const double r = qMax(std::abs(d.x()), std::abs(d.y())), most = maxRadius(chosenCorners());
    if(r > most)
        snappedTo = 0;
    return qMin(r, most);
}

void sectionView::askRadius()
{
    const double most = maxRadius(chosenCorners());
    const int decimals = 6 - qRound(std::log10(unit::current.factor)); // to 1/1000 mm
    emit radiusWanted(tr("Radius in %1, up to %2:").arg(unit::current.name, unit::current.text(most)),
                      unit::current.value(qMin(radius, most)), unit::current.value(1e-6), unit::current.value(most), decimals);
}

void sectionView::roundCorners(double r)
{
    if(r <= 0 || chosen.isEmpty())
        return;
    radius = r;
    QList<part> parts;
    for(const corner &c : chosenCorners())
        parts += rounding(c, radius);
    edited->add(parts, tr("round corners"));
}

// ------------------------------------------------------------------- mouse

static bool isAdding(const QMouseEvent *e)
{
    return e->modifiers() & (Qt::ControlModifier | Qt::ShiftModifier);
}

void sectionView::press(const QMouseEvent *e)
{
    if(e->button() == Qt::RightButton)
        return openMenu(e->position());
    pressed = last = e->position();
    if(e->button() == Qt::MiddleButton)
        drag = View;
    if(e->button() != Qt::LeftButton)
        return;
    if(tool)
    {
        click(pressed);
        emit changed();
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
        emit changed();
        return;
    }

    if(selectTool)
    {
        drag = Frame;
        return;
    }

    dragged = edited->current();
    snappedTo = 0;
    const bool add = isAdding(e);
    std::tie(dragPart, dragPoint) = handleAt(pressed);
    if(dragPart >= 0 && !add)
    {
        edited->select({dragPart});
        drag = Point;
    }
    else
    {
        selectAt(pressed, add);
        drag = partAt(pressed) >= 0 ? Parts : View;
    }
}

void sectionView::mouseMoved()
{
    if(hasMouse())
        move(mouse());
    else
        edited->hover(-1);
    emit changed();
}

void sectionView::move(const QPointF &to)
{
    const QPointF before = last;
    last = to;
    if(drag == View && last != before)
    {
        t *= QTransform::fromTranslate(last.x() - before.x(), last.y() - before.y());
        fitted = false;
    }
    else if(drawn)
        moveTo(last);
    else if(drag == Point || drag == Parts)
    {
        const section &s = edited->current();
        if(length(last - pressed) < dragDistance())
        {
            dragged = s;
            snappedTo = 0;
        }
        else if(drag == Point)
        {
            QList<part> others = s.parts;
            others.removeAt(dragPart);
            dragged.parts[dragPart] = s.parts[dragPart];
            dragged.parts[dragPart].setPoint(dragPoint, snapped(toSection(last), others, s.parts[dragPart].handles()[dragPoint]));
        }
        else
        {
            // the corner next to the mouse snaps
            const QPointF start = toSection(pressed);
            QList<part> moved, others;
            for(int i = 0; i < s.parts.size(); i++)
                (edited->selection().contains(i) ? moved : others).append(s.parts[i]);
            const QPointF corner = nearestCorner(moved, start, INFINITY);
            const QPointF d = snapped(corner + toSection(last) - start, others, corner) - corner;
            for(const int i : edited->selection())
            {
                dragged.parts[i] = s.parts[i];
                dragged.parts[i].translate(d);
            }
        }
    }
    findHovered();
}

void sectionView::release(const QMouseEvent *e)
{
    if(e->button() == Qt::RightButton)
        return;
    // a part or a radius can also be drawn with the button held down
    if(e->button() == Qt::LeftButton && length(e->position() - pressed) > dragRange)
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
        for(const int i : edited->selection())
            valid = valid && dragged.parts[i].isValid();
        if(valid)
            edited->change(dragged, tr("move"), edited->selection());
    }
    findHovered();
    emit changed();
}

void sectionView::doubleClick(const QMouseEvent *e)
{
    if(e->button() != Qt::LeftButton)
        return;
    if(tool == part::Polygon && drawn)
    {
        finishPolygon();
        emit changed();
    }
    else if(tool)
        press(e);
    else if(!roundTool && partAt(e->position()) >= 0)
        emit editRequested();
}

void sectionView::enter()
{
    if(tool == part::Polygon && drawn)
    {
        finishPolygon();
        emit changed();
    }
    else if(!chosen.isEmpty())
        askRadius();
}

// or cancels
void sectionView::openMenu(const QPointF &pixel)
{
    if(drawn || sizing || drag == Parts || drag == Point || drag == Frame)
    {
        escape();
        return;
    }
    selectAt(pixel, false);
    emit menuWanted(pixel);
}

// ---------------------------------------------------------------- painting

int sectionView::hoveredCorner() const
{
    return !hasMouse() ? -1 : (sizing ? chosen.last() : cornerAt(last));
}

QStringList sectionView::dimensionLines(const part &q, int point) const
{
    QStringList lines;
    QList<dimension> dimensions = q.dimensions();
    if(q.type() == part::Polygon)
        dimensions = dimensions.mid(2 * point, 2);
    for(const dimension &d : dimensions)
        lines << d.name + " = " + (d.kind == dimension::Angle ? numberText(d.value) + "°" : lengthText(d.value));
    return lines;
}

const section &sectionView::shown() const
{
    return drag == Parts || drag == Point ? dragged : edited->current();
}

// what is there or what is drawn
objectTip sectionView::tip()
{
    if(!hasMouse())
        return {};
    const auto makeTip = [](const QString &icon, const QStringList &lines, const QString &hint = {})
    { return objectTip{icon, lines.join("\n"), hint}; };
    const auto icon = [this](const QString &name)
    { return snappedTo ? snapIcon(snappedTo) : name; };
    const auto coordinates = [](const QPointF &q)
    { return unit::current.text(q.x()) + ", " + unit::current.text(q.y()); };
    if(drag == Frame)
        return makeTip("select_profile", {selectsTouched() ? tr("all it touches") : tr("completely inside")});
    if(roundTool)
    {
        const int hovered = hoveredCorner();
        if(hovered < 0)
            return makeTip("round", {tr("click on a corner,"), tr("with Ctrl on several")});
        QList<corner> rounded = chosenCorners();
        if(!chosen.contains(hovered))
            rounded.append(corners[hovered]);
        const QString size = sizing ? "r = " + lengthText(mouseRadius()) : "r ≤ " + lengthText(maxRadius(rounded));
        return makeTip(sizing ? icon("round") : "round", {corners[hovered].inner ? tr("inner corner") : tr("outer corner"), size});
    }
    if(tool)
    {
        const QStringList kind = {hole ? tr("hole") : tr("area")};
        return makeTip(icon(part::name(*tool)), kind + (drawn ? dimensionLines(*drawn, nextPoint) : QStringList{coordinates(cursorPoint())}));
    }
    if(drag == Point)
        return makeTip(icon(shown().parts[dragPart].name()), dimensionLines(shown().parts[dragPart], dragPoint));
    if(drag == Parts && !edited->selection().isEmpty())
    {
        const int i = edited->selection().first();
        return makeTip(icon("move"), {tr("moved by"), coordinates(shown().parts[i].points().first() - edited->current().parts[i].points().first())});
    }
    if(edited->hovered() < 0)
        return makeTip("", {coordinates(toSection(last))});

    const part &q = shown().parts[edited->hovered()];
    QStringList lines = {QString("#%1 %2").arg(edited->hovered() + 1).arg(q.isHole() ? tr("hole") : tr("area"))};
    if(q.type() != part::Polygon)
        lines << dimensionLines(q, 0);
    lines << "A = " + unit::current.text(q.area(), 2) + " " + unit::current.powerName(2);
    for(const mistake &m : findMistakes(shown()))
        if(m.outline.containsPoint(toSection(last), Qt::OddEvenFill))
            lines << (m.count > 1 ? tr("counted %1 times!").arg(m.count) : tr("nothing here to subtract from!"));
    const QString hint = handleAt(last).first >= 0 ? tr("drag to change the part") : tr("drag to move the part");
    return makeTip(q.name(), lines, selectTool ? QString() : hint);
}

QString sectionView::results() const
{
    return mainResults(shown(), unit::current);
}

// that is drawn next
QPointF sectionView::cursorPoint()
{
    return drawn ? drawn->points()[nextPoint] : drawingPoint(last, edited->current().parts);
}

drawingGrid sectionView::grid() const
{
    const colors c = colors::current();
    return {QPointF(t.dx(), t.dy()), t.m11(), drawing::cell(t.m11()), c.background, c.grid, c.ink};
}

sectionDrawing sectionView::drawing()
{
    const colors c = colors::current();
    sectionDrawing d = {shown(), t, size, c, edited->selection(), edited->hovered(), triangles};
    if(drawn)
    {
        const bool open = drawn->type() == part::Polygon && drawn->points().size() < 3;
        d.dashed.append({t.map(drawn->path()), !open && !drawn->isValid() ? c.mistake : hole ? c.ink
                                                                                             : c.area(shown().parts.size())});
    }
    if(!roundTool)
        return d;
    const int hovered = hoveredCorner();
    const double r = sizing ? mouseRadius() : 0;
    if(r > 0)
        for(const corner &k : chosenCorners())
            for(const part &q : rounding(k, r))
                d.dashed.append({t.map(q.path()), c.selection});
    for(int i = 0; i < corners.size(); i++)
        d.corners.append({t.map(corners[i].p), i == hovered || chosen.contains(i) ? c.selection : c.ink});
    return d;
}

mouseMarks sectionView::marks()
{
    mouseMarks m;
    if(drag == Frame)
    {
        m.isFrame = true;
        m.isDashed = selectsTouched();
        m.from = pressed;
        m.to = last;
    }
    else if(tool && hasMouse())
    {
        const QPointF q = cursorPoint();
        m.to = t.map(q);
        m.x = lengthText(q.x());
        m.y = lengthText(q.y());
    }
    return m;
}
