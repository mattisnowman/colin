// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "drawnstructure.h"

#include "loadshapes.h"
#include "notebook.h"
#include "unitsettings.h"

struct diagram
{
    BeamResult::function value;
    QList<double> BeamResult::*extremes;
    Colin::Color positive, negative;
    double scale;
    Unit unit;
};

static QList<diagram> diagramsOf(const shownStructure &s)
{
    const unitSettings &units = unitSettings::instance();
    QList<diagram> all;
    if(s.elements.testFlag(Colin::N))
        all.append({&BeamResult::N, &BeamResult::extremesN, Colin::C_Np, Colin::C_Nm, s.tw.scaleP(), units.force()});
    if(s.elements.testFlag(Colin::Q))
        all.append({&BeamResult::Q, &BeamResult::extremesQ, Colin::C_Qp, Colin::C_Qm, s.tw.scaleP(), units.force()});
    if(s.elements.testFlag(Colin::M))
        all.append({&BeamResult::M, &BeamResult::extremesM, Colin::C_Mp, Colin::C_Mm, s.tw.scaleM(), units.moment()});
    return all;
}

// from the parabolas through the values, x is the number of the parabola
static double valueAt(const QList<double> &values, double x)
{
    const int piece = qMin(int(x), int(values.size()) / 2 - 1);
    const double t = x - piece, left = values[2 * piece], middle = values[2 * piece + 1], right = values[2 * piece + 2];
    return left + t * (4 * middle - 3 * left - right) + t * t * 2 * (left - 2 * middle + right);
}

static double zeroBetween(const QList<double> &values, double from, double to)
{
    const bool rises = valueAt(values, to) > 0;
    for(int i = 0; i < 20; i++)
    {
        const double middle = (from + to) / 2;
        ((valueAt(values, middle) > 0) == rises ? to : from) = middle;
    }
    return to;
}

// From the beam to f and back, wherever side * f is positive. xs are the ends of the parabolas
static void addParts(QPainterPath *path, const auto &f, int side, const QList<double> &xs, double length)
{
    const auto point = [&](double x)
    { return QPointF(x * length / xs.last(), side * qMax(0., side * f(x))); };
    const auto onBeam = [&](double x)
    { return QPointF(x * length / xs.last(), 0); };
    bool isOpen = false;
    for(int i = 1; i < xs.size(); i++)
    {
        const double from = xs[i - 1], to = xs[i], middle = (from + to) / 2;
        const bool isPart = fabs(point(middle).y()) > 0.01;
        if(isPart && !isOpen)
        {
            path->moveTo(onBeam(from));
            path->lineTo(point(from));
        }
        if(!isPart && isOpen)
            path->lineTo(onBeam(from));
        if(isPart)
            addParabola(path, point(middle), point(to));
        isOpen = isPart;
    }
    if(isOpen)
        path->lineTo(onBeam(xs.last()));
}

/* N, Q or M of a beam */
struct beamDiagram
{
    QLineF line;
    QColor positive, negative;
};

// lines: the values of the combinations in pixels, at the ends and in the middle of every parabola
static void addLines(shapeList *d, const beamDiagram &b, int pieces, const QList<QList<double>> &lines, int lineAlpha, int areaAlpha)
{
    QList<double> xs; // a zero is between two parabolas
    for(int k = 0; k <= pieces; k++)
        xs.append(k);
    for(const QList<double> &values : lines)
        for(int k = 1; k < values.size(); k++)
            if(values[k - 1] * values[k] < 0)
                xs.append(zeroBetween(values, (k - 1) / 2., k / 2.));
    std::sort(xs.begin(), xs.end());

    const QTransform toPlace = beamAxes(b.line).transform();
    for(const int side : {1, -1})
    {
        QPainterPath inside, outline;
        for(const QList<double> &values : lines)
            addParts(&outline, [&](double x)
                     { return valueAt(values, x); }, side, xs, b.line.length());
        // the areas are one, otherwise the color gets darker where they overlap
        const auto outermost = [&](double x)
        {
            double most = 0;
            for(const QList<double> &values : lines)
                most = qMax(most, side * valueAt(values, x));
            return side * most;
        };
        addParts(&inside, outermost, side, xs, b.line.length());
        if(inside.isEmpty())
            continue;
        const QColor c = side > 0 ? b.positive : b.negative;
        d->addFill(toPlace.map(inside), faded(c, areaAlpha));
        d->addLine(toPlace.map(outline), lineWidth, faded(c, lineAlpha));
    }
}

// at the ends and at the extremes
static void addValues(shapeLayers *layers, const shownStructure &s, const diagram &d, int beam)
{
    const beamAxes axes(s.toPixels.map(s.tw.beam(beam).toQLineF()));
    const double l = s.tw.beam(beam).l();
    const QList<const Result *> results = s.highlighted ? QList{s.highlighted} : s.results();
    const auto valueOf = [&](int k, double x)
    { return (results.at(k)->beams.at(beam).get()->*d.value)(x); };

    for(int k = 0; k < results.size(); k++)
    {
        QList<double> xs = {0};
        for(const double &x : (*results.at(k)->beams.at(beam)).*d.extremes)
            xs << (qFuzzyIsNull(x) ? 0 : x);
        xs << l;

        QList<double> done;
        for(const double &x : std::as_const(xs))
        {
            const double value = valueOf(k, x);
            if(!(x >= 0 && x <= l) || done.contains(x) || d.unit.isZero(value))
                continue;
            done.append(x);

            // only the outermost line gets the value
            bool hidden = false;
            for(int j = 0; j < results.size() && !hidden; j++)
            {
                const double other = valueOf(j, x);
                if(fabs(other - value) <= 1e-9 * fabs(value))
                    hidden = (j < k);
                else
                    hidden = (value > 0 ? other > value : other < value);
            }
            if(hidden)
                continue;

            // the values at the ends are above their own beam, not above the next one
            const QPointF side(x == 0 ? 1 : (x == l ? -1 : 0), value > 0 ? 1 : -1);
            const QPointF place = axes.at(QPointF(x, value * d.scale) * s.zoom());
            const QColor c = color(value > 0 ? d.positive : d.negative), background = color(Colin::C_Background);
            (*layers)[ValueDots].addDot(place, 2 + lineWidth, background);
            (*layers)[ValueDots].addDot(place, 2, c);
            (*layers)[Values].addLabel(place + axes.across * 4 * side.y(), axes.direction(side), notebook::typeset(d.unit.number(value)), c, background);
        }
    }
}

static void addDiagram(shapeLayers *d, const shownStructure &s, const diagram &diagram, int beam)
{
    const beamDiagram b = {s.toPixels.map(s.tw.beam(beam).toQLineF()), color(diagram.positive), color(diagram.negative)};
    const double l = s.tw.beam(beam).l();
    const int pieces = curvePieces(b.line.length());
    double most = 0;
    QList<QList<double>> pale, strong;
    for(const Result *r : s.results())
    {
        QList<double> values(2 * pieces + 1);
        for(int k = 0; k < values.size(); k++)
        {
            values[k] = (r->beams.at(beam).get()->*diagram.value)(l * k / (values.size() - 1)) * diagram.scale * s.zoom();
            most = qMax(most, fabs(values[k]));
        }
        (s.isPale(r) ? pale : strong).append(values);
    }
    most += 100; // the texts are beside the lines
    if(!QRectF(b.line.p1(), b.line.p2()).normalized().adjusted(-most, -most, most, most).intersects(QRectF({}, s.size)))
        return;
    addLines(&(*d)[Diagrams], b, pieces, pale, 70, 15);
    addLines(&(*d)[Diagrams], b, pieces, strong, 255, s.highlighted ? 100 : 50);
    addValues(d, s, diagram, beam);
}

diagramPlace nearestDiagram(const shownStructure &s, const QPointF &mouse, double range)
{
    const QPointF pos = s.toPixels.inverted().map(mouse);
    range /= s.zoom();
    diagramPlace nearest;
    for(int i = 0; i < s.tw.beam_n(); i++)
    {
        const double l = s.tw.beam(i).l();
        const QPointF p = s.tw.beam(i).transform().inverted().map(pos);
        if(p.x() < 0 || p.x() > l)
            continue;
        const double from = qMax(0., p.x() - range), to = qMin(l, p.x() + range);
        for(const diagram &d : diagramsOf(s))
            for(const Result *r : s.results())
            {
                const auto y = [&](double x)
                { return (r->beams.at(i).get()->*d.value)(x)*d.scale; };
                const double slope = (y(to) - y(from)) / (to - from),
                             distance = fabs(y(p.x()) - p.y()) / hypot(1, slope);
                if(distance < range)
                {
                    range = distance;
                    nearest = {r, i, p.x()};
                }
            }
    }
    return nearest;
}

void addDiagrams(shapeLayers *d, const shownStructure &s)
{
    if(s.results().isEmpty())
        return;
    for(const diagram &diagram : diagramsOf(s))
        for(int i = 0; i < s.tw.beam_n(); i++)
            addDiagram(d, s, diagram, i);
}
