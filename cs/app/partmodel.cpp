// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "partmodel.h"

#include <cmath>

#include "colors.h"
#include "svgicons.h"
#include "unit.h"

static const QList<part::Type> types = {part::Rectangle, part::Circle, part::Sector, part::Polygon};

// The value on the screen. Turned corners have endless decimals
static QString valueText(const dimension &d)
{
    return editText(d.kind == dimension::Angle ? std::round(d.value * 1e3) / 1e3 : std::round(d.value * 1e6) / 1e6 * unit::current.factor);
}

// NaN after a wrong input
static double toValue(const dimension &d, const QString &text)
{
    bool ok;
    const double number = fromText(text, &ok);
    if(!ok || (number <= 0 && d.kind == dimension::Size))
        return qQNaN();
    return d.kind == dimension::Angle ? number : number / unit::current.factor;
}

/* Each list has a row for every part, so that all have the same numbers, but only shows its shape.
 * The rows below a polygon are its points, the last one adds a point */
class partModel::partList : public objectList
{
public:
    partList(const partModel *model, part::Type type) :
        model(model), type(type) {}

    QString icon() const override { return part::name(type); }
    QStringList titles() const override
    {
        QStringList names = {part::name(type) + "s"};
        for(const dimension &d : part::standard(type).dimensions())
            names << d.name + (d.kind == dimension::Angle ? "[°]" : "[" + unit::current.name + "]");
        return names;
    }
    int count() const override { return model->edited->current().parts.size(); }
    int partCount(int i) const override { return type == part::Polygon ? object(i)->points().size() + 1 : 0; }
    bool isShown(int i) const override { return object(i) ? object(i)->type() == type : type != part::Polygon; } // it is drawn
    int shownNumber(int i) const override { return i + 1; }

    treeCell cell(int i, int point, int column) const override
    {
        if(!isShown(i))
            return {};
        const bool isPolygon = type == part::Polygon;
        const part *object = this->object(i);
        if(object && point < 0 && column == 0)
            return {.text = object->isHole() ? tr("hole") : tr("area"), .icon = object->isHole() ? "hole" : object->name(), .editable = true, .choices = {tr("area"), tr("hole")}};
        if(column == 0)
        {
            const bool exists = object && point < object->points().size();
            return {.text = exists ? QString::number(point + 1) : QString(), .icon = (isPolygon ? "point" : part::name(type)) + (exists ? "" : "_plus")};
        }
        const QList<dimension> draft = draftOf(i);
        if((isPolygon && point < 0) || column > draft.size())
            return {};
        if(adds(i, point))
        {
            const dimension &d = draft[column - 1];
            return {.text = qIsNaN(d.value) ? QString() : valueText(d), .hint = isUpright(d) ? "0" : d.name, .editable = true};
        }
        return {.text = valueText(object->dimensions()[index(point, column)]), .editable = true};
    }

    void enter(int i, int point, int column, const QString &text) override
    {
        if(adds(i, point))
        {
            QList<dimension> draft = draftOf(i);
            draft[column - 1].value = toValue(draft[column - 1], text);
            drafts[i] = draft;
            addDraft(i);
            return;
        }
        part p = *object(i);
        if(column == 0)
        {
            p.setHole(text == tr("hole"));
            model->change(i, p, tr("switch area and hole"));
            return;
        }
        const int k = index(point, column);
        const double value = toValue(p.dimensions()[k], text);
        if(qIsNaN(value))
            return;
        p.setDimension(k, value);
        model->change(i, p, tr("edit %1").arg(p.name()));
    }

private:
    const part *object(int i) const // nullptr in the row that adds one
    {
        const QList<part> &parts = model->edited->current().parts;
        return i < parts.size() ? &parts[i] : nullptr;
    }
    bool adds(int i, int point) const { return !object(i) || point == object(i)->points().size(); }
    static int index(int point, int column) { return 2 * qMax(0, point) + column - 1; }                        // of the dimension
    bool isUpright(const dimension &d) const { return type == part::Rectangle && d.kind == dimension::Angle; } // if nothing else is entered

    QList<dimension> draftOf(int i) const
    {
        QList<dimension> empty = part::standard(type).dimensions();
        for(dimension &d : empty)
            d.value = qQNaN();
        return drafts.value(i, empty);
    }

    // as soon as all its numbers are there
    void addDraft(int i)
    {
        QList<double> values;
        for(const dimension &d : draftOf(i))
        {
            if(qIsNaN(d.value) && !isUpright(d))
                return;
            values.append(qIsNaN(d.value) ? 0 : d.value);
        }
        drafts.remove(i);
        part p = object(i) ? *object(i) : part::standard(type);
        if(object(i))
        {
            p.insertPoint(p.points().size(), QPointF(values[0], values[1]));
            model->change(i, p, tr("add a point"));
            return;
        }
        for(int j = 0; j < values.size(); j++)
            p.setDimension(j, values[j]);
        if(p.isValid())
            model->edited->add({p}, tr("add %1").arg(p.name()));
    }

    const partModel *model;
    const part::Type type;
    QHash<int, QList<dimension>> drafts; // of new points and of a new part, by the number of the row
};

partModel::partModel(editedSection *edited) :
    edited(edited)
{
    for(const part::Type type : types)
        addList(new partList(this, type));
    refresh();
    connect(edited, &editedSection::changed, this, &partModel::fitCounts);
    connect(edited, &editedSection::selectionChanged, this, &partModel::refreshLater);
}

QColor partModel::selectionColor() const
{
    return colors::current().selection;
}

void partModel::change(int i, const part &p, const QString &text) const
{
    if(!p.isValid())
        return;
    section s = edited->current();
    s.parts[i] = p;
    edited->change(s, text, {i});
}

// also the parts of the points
void partModel::setSelection(const QList<row> &selected)
{
    QList<int> parts;
    for(const row &r : selected)
        if(r.object >= 0 && r.object < edited->current().parts.size() && !parts.contains(r.object))
            parts.append(r.object);
    edited->select(parts);
}

bool partModel::isPoint(int i) const
{
    const row &r = rows[i];
    return r.part >= 0 && r.part < edited->current().parts[r.object].points().size();
}

void partModel::insertPoint(int i)
{
    const row r = rows[i];
    part p = edited->current().parts[r.object];
    const QList<QPointF> points = p.points();
    p.insertPoint(r.part + 1, (points[r.part] + points[(r.part + 1) % points.size()]) / 2);
    change(r.object, p, tr("insert a point"));
}

void partModel::deletePoint(int i)
{
    const row r = rows[i];
    part p = edited->current().parts[r.object];
    p.removePoint(r.part);
    change(r.object, p, tr("delete a point"));
}
