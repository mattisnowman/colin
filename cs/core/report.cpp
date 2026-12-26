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

#include "report.h"

#include <QMap>
#include <QRegularExpression>
#include <QtMath>
#include <cmath>
#include <functional>

namespace
{
    class writer
    {
    public:
        writer(const section &s, const unit &u) :
            s(s), u(u), total(s.values())
        {
            for(const part &p : s.parts)
                for(const QPointF &c : p.cornerPoints())
                    size = qMax(size, length(c));
            for(const image &m : s.images())
                counts[m.original]++;
        }

        QString results() const;
        QString parts(int shown) const; // or all
        QString formulas(const part &p, const piece &q, const QString &sketch) const;
        QString tables(const QString &selectionColor, const QList<int> &selection) const;
        QString principalAxes() const;
        QString symmetry() const;

    private:
        const section &s;
        const unit &u;
        const areaValues total;
        QMap<int, int> counts; // of each part with its mirror images
        double size = 0;       // to know what is only a rounding error

        QString n(double v, int power = 1) const { return u.text(std::abs(v) < 1e-12 * std::pow(size, power) ? 0 : v, power); }
        // to stand behind another sign
        static QString brackets(const QString &number) { return number.startsWith("−") ? "(" + number + ")" : number; }
        QString b(double v) const { return brackets(n(v)); }
        QString withUnit(double v, int power = 1) const { return n(v, power) + " " + u.powerName(power); }
        // of angles and their sines, 0 instead of a rounding error
        static QString angular(double v) { return numberText(std::abs(v) < 1e-9 ? 0 : v); }
        static QString degrees(double v) { return angular(v) + "°"; }
        // single letters are variables
        static QString math(QString formula)
        {
            static const QRegularExpression variable("(?<![A-Za-z<>])([A-Za-zαφ])(?!\\w)");
            return formula.replace(variable, "<i>\\1</i>");
        }
        // {a}{b} is a fraction. The = of all lines are below each other
        static QString equation(const QString &name, const QString &value);
        // name = formula = numbers = result
        QString line(const QString &name, const QString &formula, const QString &numbers, double v, int power) const
        {
            return equation(name, math(formula) + " = " + numbers + " = <b>" + withUnit(v, power) + "</b>");
        }

        // like "1" or "3.2" for the second triangle of the third part
        QString number(int i, int k) const
        {
            const bool several = s.parts[i].type() == part::Polygon;
            return QString::number(i + 1) + (several ? "." + QString::number(k + 1) : "");
        }

        QString turned(double Iu, double Iv, double phi, const areaValues &v) const; // from u and v to x and y
        QString rectangle(const part &p, const areaValues &v) const;
        QString circle(const part &p, const areaValues &v) const;
        QString sector(const part &p, const areaValues &v) const;
        QString quarterCircle(const QPointF &centre, double r, const areaValues &v) const;
        QString triangle(const piece &p) const;
    };

    const QString xS = "x<sub>S</sub>", yS = "y<sub>S</sub>";
    const QString Ix = "I<sub>x</sub>", Iy = "I<sub>y</sub>", Ixy = "I<sub>xy</sub>";
    const QString Iu = "I<sub>u</sub>", Iv = "I<sub>v</sub>";
    const QString I1 = "I<sub>1</sub>", I2 = "I<sub>2</sub>";
} // namespace

QString writer::equation(const QString &name, const QString &value)
{
    static const QRegularExpression fraction("\\{([^{}]*)\\}\\{([^{}]*)\\}");
    const auto cell = [](const QString &attributes, const QString &style, const QString &text)
    { return "<td " + attributes + " style=\"white-space:pre;vertical-align:middle;" + style + "\">" + text + "</td>"; };
    const auto beside = [&](const QString &text)
    { return cell("rowspan=\"2\"", "padding-left:2px;padding-right:2px", text); };
    const QString all = "= " + value;
    QString upper = cell("rowspan=\"2\" align=\"right\" width=\"36\"", "", math(name)), lower;
    qsizetype done = 0;
    for(const QRegularExpressionMatch &m : fraction.globalMatch(all))
    {
        upper += beside(all.mid(done, m.capturedStart() - done)) + cell("align=\"center\"", "border-bottom:1px solid gray", m.captured(1));
        lower += cell("align=\"center\"", "", m.captured(2));
        done = m.capturedEnd();
    }
    // as a header, a fraction is not split between two pages
    return "<table cellspacing=\"0\" cellpadding=\"0\" style=\"border-collapse:collapse;margin-top:3px\"><thead><tr>" + upper + beside(all.mid(done)) + "</tr><tr>" + lower + "</tr></thead></table>";
}

QString writer::results() const
{
    QString html = "<table cellspacing=\"0\" cellpadding=\"1\">";
    const auto row = [&](const QString &name, const QString &value)
    { html += QString("<tr><td>%1</td><td>&nbsp;=&nbsp;</td><td style=\"white-space:nowrap\">%2</td></tr>").arg(math(name), value); };
    row("A", withUnit(total.A, 2));
    row(Ix, withUnit(total.Ix, 4));
    row(Iy, withUnit(total.Iy, 4));
    if(isRotated(total))
    {
        const principalValues m = principal(total);
        row(Ixy, withUnit(total.Ixy, 4));
        row(I1, withUnit(m.I1, 4));
        row(I2, withUnit(m.I2, 4));
        row("α", degrees(m.angle));
    }
    row(xS, withUnit(total.c.x()));
    row(yS, withUnit(total.c.y()));
    return html + "</table>";
}

QString writer::principalAxes() const
{
    QString html = "<h2>4&emsp;Principal axes</h2><p>About one of the principal axes the moment of inertia is the largest, about the other one the smallest. For them " + math(Ixy) + " is 0.</p>";
    if(!isRotated(total))
        return html + "<p>" + math(Ixy) + " = 0, the axes <i>x</i> and <i>y</i> are the principal axes.</p>";
    const principalValues m = principal(total);
    const QString x = n(total.Ix, 4), y = n(total.Iy, 4), xy = brackets(n(total.Ixy, 4));
    html += equation("I<sub>1,2</sub>", math(QString("{%1 + %2}{2} ± {1}{2}·√((%1 − %2)² + 4·%3²)").arg(Ix, Iy, Ixy))) +
            equation("", QString("{%1 + %2}{2} ± {1}{2}·√((%1 − %2)² + 4·%3²)").arg(x, y, xy)) +
            equation(I1, "<b>" + withUnit(m.I1, 4) + "</b>") +
            equation(I2, "<b>" + withUnit(m.I2, 4) + "</b>") +
            equation("tan 2α", math(QString("−{2·%1}{%2 − %3}").arg(Ixy, Ix, Iy)) + QString(" = −{2·%1}{%2 − %3}").arg(xy, x, y));
    return html + QString("<p>Axis 1 is turned by <i>α</i> = <b>%1</b> from the <i>x</i> axis, counter-clockwise.</p>").arg(degrees(m.angle));
}

QString writer::symmetry() const
{
    QStringList axes;
    if(s.symmetricX)
        axes << "<i>x</i>";
    if(s.symmetricY)
        axes << "<i>y</i>";
    if(axes.isEmpty())
        return QString();
    return "<p>The cross section is symmetric about " + axes.join(" and ") + ". Every part is counted <i>n</i> times, once for itself and once for each mirror image.</p>";
}

QString writer::tables(const QString &selectionColor, const QList<int> &selection) const
{
    const auto row = [](const QStringList &cells, const QString &style, const QString &color = "")
    {
        QString html = "<tr" + (color.isEmpty() ? "" : " bgcolor=\"" + color + "\"") + ">";
        for(const QString &cell : cells)
            html += "<td align=\"right\" style=\"white-space:nowrap;padding:3px 7px;" + style + "\">" + cell + "</td>";
        return html + "</tr>";
    };
    const QString titles = "border-bottom:1px solid gray;", sum = "border-top:1px solid gray;";
    const QString begin = "<table cellspacing=\"0\" cellpadding=\"0\" style=\"border-collapse:collapse\">";
    const QString unitOf = "<p>All values in %1:</p>";

    // what is 0 because of the symmetry is left out
    const bool symmetric = s.symmetricX || s.symmetricY;
    const QString times = symmetric ? "n·" : "", A = times + "A";
    const QStringList quantities = {A, A + "·x", A + "·y",
                                    times + Ix, A + "·d<sub>y</sub>²",
                                    times + Iy, A + "·d<sub>x</sub>²",
                                    times + Ixy, A + "·d<sub>x</sub>·d<sub>y</sub>"};
    QList<int> moments, inertia = {3, 4, 5, 6};
    if(!s.symmetricY)
        moments << 1;
    if(!s.symmetricX)
        moments << 2;
    if(!symmetric)
        inertia << 7 << 8;

    const QStringList start = symmetric ? QStringList{"", math("n")} : QStringList{""};
    const auto cells = [&](const QList<int> &columns, const std::function<QString(int)> &cell)
    {
        QStringList list;
        for(const int j : columns)
            list << cell(j);
        return list;
    };
    const auto title = [&](int j)
    { return math(quantities[j]); };
    QString first = begin + row(start + QStringList{math(A), math("x"), math("y")} + cells(moments, title), titles),
            second = begin + row(start + cells(inertia, title), titles);
    double sums[9] = {};
    for(int i = 0; i < s.parts.size(); i++)
    {
        const part &p = s.parts[i];
        const QList<piece> pieces = p.pieces();
        for(int k = 0; k < pieces.size(); k++)
        {
            const areaValues &v = pieces[k].values;
            const int count = counts[i] * p.sign();
            const double a = count * v.A;
            const QPointF d = v.c - total.c;
            const double values[9] = {a, a * v.c.x(), a * v.c.y(),
                                      count * v.Ix, a * d.y() * d.y(),
                                      count * v.Iy, a * d.x() * d.x(),
                                      count * v.Ixy, a * d.x() * d.y()};
            for(int j = 0; j < 9; j++)
                sums[j] += values[j];
            QStringList name = {QString("<a href=\"%1\">#%2</a>").arg(QString::number(i), number(i, k))};
            if(symmetric)
                name << QString::number(counts[i]);
            const QString color = selection.contains(i) ? selectionColor : "";
            first += row(name + QStringList{n(a, 2), n(v.c.x()), n(v.c.y())} + cells(moments, [&](int j)
                                                                                     { return n(values[j], 3); }),
                         "", color);
            second += row(name + cells(inertia, [&](int j)
                                       { return n(values[j], 4); }),
                          "", color);
        }
    }
    const QStringList sumStart = symmetric ? QStringList{"Σ", ""} : QStringList{"Σ"};
    first += row(sumStart + QStringList{n(sums[0], 2), "", ""} + cells(moments, [&](int j)
                                                                       { return n(sums[j], 3); }),
                 sum) +
             "</table>";
    second += row(sumStart + cells(inertia, [&](int j)
                                   { return n(sums[j], 4); }),
                  sum) +
              "</table>";

    const auto zero = [](const QString &name)
    { return equation(name, "<b>0</b> because of the symmetry"); };
    const auto sumOf = [&](int j)
    { return symmetric ? "Σ(" + quantities[j] + ")" : "Σ" + quantities[j]; };
    const auto centre = [&](const QString &name, int j, double v)
    { return line(name, "{Σ(" + quantities[j] + ")}{" + sumOf(0) + "}", "{" + n(sums[j], 3) + "}{" + n(sums[0], 2) + "}", v, 1); };
    const auto steiner = [&](const QString &name, int j, double v)
    { return line(name, sumOf(j) + " + Σ(" + quantities[j + 1] + ")", n(sums[j], 4) + " + " + brackets(n(sums[j + 1], 4)), v, 4); };
    return "<h2>2&emsp;Area and centre</h2>" + symmetry() + "<p>The area is the sum of all parts, holes count negative. The centre <i>S</i> is the mean value of the centres of the parts, weighted with their areas:</p>" + unitOf.arg(QStringList{u.name, u.powerName(2), u.powerName(3)}.join(", ")) + first + "<p></p>" +
           (s.symmetricY ? zero(xS) : centre(xS, 1, total.c.x())) +
           (s.symmetricX ? zero(yS) : centre(yS, 2, total.c.y())) +
           "<h2>3&emsp;Moments of inertia about the centre</h2><p>The moments of inertia of the parts are about their own centres. To have them about <i>S</i>, the area times the square of the distance is added (parallel axis theorem). The distances are:</p>" +
           equation("d<sub>x</sub>", math("x − " + xS)) + equation("d<sub>y</sub>", math("y − " + yS)) + unitOf.arg(u.powerName(4)) + second + "<p></p>" +
           steiner(Ix, 3, total.Ix) +
           steiner(Iy, 5, total.Iy) +
           (symmetric ? zero(Ixy) : steiner(Ixy, 7, total.Ixy));
}

QString writer::turned(double u, double v, double phi, const areaValues &values) const
{
    const QString numberU = n(u, 4), numberV = n(v, 4), f = degrees(phi);
    return line(Ix, QString("%1·cos² φ + %2·sin² φ").arg(Iu, Iv), QString("%1·cos² %3 + %2·sin² %3").arg(numberU, numberV, f), values.Ix, 4) +
           line(Iy, QString("%1·sin² φ + %2·cos² φ").arg(Iu, Iv), QString("%1·sin² %3 + %2·cos² %3").arg(numberU, numberV, f), values.Iy, 4) +
           line(Ixy, QString("(%2 − %1)·sin φ·cos φ").arg(Iu, Iv), QString("(%2 − %1)·sin %3·cos %3").arg(numberU, numberV, f), values.Ixy, 4);
}

QString writer::rectangle(const part &p, const areaValues &v) const
{
    const rectangleSteps q(p);
    const QString w = n(q.b), h = n(q.h);
    const bool isTurned = p.rotation() != 0;
    const QPointF from = p.points()[0], to = p.points()[1];
    return QString("<p>Two opposite corners are 1 (%1 | %2) and 2 (%3 | %4), the centre is in the middle between them.</p>").arg(n(from.x()), n(from.y()), n(to.x()), n(to.y())) +
           (isTurned ? "<p>The side <i>b</i> is rotated by <i>φ</i> = " + degrees(p.rotation()) + ". <i>u</i> and <i>v</i> are the axes along <i>b</i> and <i>h</i>:</p>" : "") +
           line("A", "b·h", w + "·" + h, v.A, 2) +
           line("x", "{x<sub>1</sub> + x<sub>2</sub>}{2}", QString("{%1 + %2}{2}").arg(b(from.x()), b(to.x())), v.c.x(), 1) +
           line("y", "{y<sub>1</sub> + y<sub>2</sub>}{2}", QString("{%1 + %2}{2}").arg(b(from.y()), b(to.y())), v.c.y(), 1) +
           line(isTurned ? Iu : Ix, "{b·h³}{12}", QString("{%1·%2³}{12}").arg(w, h), q.Iu, 4) +
           line(isTurned ? Iv : Iy, "{h·b³}{12}", QString("{%1·%2³}{12}").arg(h, w), q.Iv, 4) +
           (isTurned ? turned(q.Iu, q.Iv, p.rotation(), v) : "");
}

QString writer::circle(const part &p, const areaValues &v) const
{
    const QString r = n(length(p.points()[1] - p.points()[0]));
    return QString("<p>A circle with the radius <i>r</i> around its centre <i>M</i> (%1 | %2):</p>").arg(n(v.c.x()), n(v.c.y())) +
           line("A", "π·r²", "π·" + r + "²", v.A, 2) +
           equation("x", math("x<sub>M</sub>") + " = <b>" + n(v.c.x()) + " " + u.name + "</b>") +
           equation("y", math("y<sub>M</sub>") + " = <b>" + n(v.c.y()) + " " + u.name + "</b>") +
           line(Ix, Iy + " = {π·r⁴}{4}", "{π·" + r + "⁴}{4}", v.Ix, 4);
}

QString writer::sector(const part &p, const areaValues &v) const
{
    const sectorSteps q(p);
    if(isQuarterCircle(p))
        return quarterCircle(p.points()[0], q.r, v);
    const double sinCos = std::sin(q.alpha) * std::cos(q.alpha);
    const QString r = n(q.r), a = numberText(q.alpha), f = degrees(q.phi);
    return QString("<p>A slice of a circle with the radius <i>r</i> around <i>M</i>. <i>α</i> = %1 = %2 rad is half of its angle, "
                   "<i>φ</i> = %3 the direction of its axis of symmetry <i>u</i>. <i>s</i> is the distance from <i>M</i> to the centre:</p>")
               .arg(degrees(qRadiansToDegrees(q.alpha)), a, f) +
           line("A", "α·r²", a + "·" + r + "²", v.A, 2) +
           line("s", "{2·r·sin α}{3·α}", QString("{2·%1·%2}{3·%3}").arg(r, angular(std::sin(q.alpha)), a), q.s, 1) +
           line("x", "x<sub>M</sub> + s·cos φ", QString("%1 + %2·cos %3").arg(n(p.points()[0].x()), n(q.s), f), v.c.x(), 1) +
           line("y", "y<sub>M</sub> + s·sin φ", QString("%1 + %2·sin %3").arg(n(p.points()[0].y()), n(q.s), f), v.c.y(), 1) +
           line(Iu, "{r⁴}{4}·(α − sin α·cos α)", QString("{%1⁴}{4}·(%2 − %3)").arg(r, a, brackets(angular(sinCos))), q.Iu, 4) +
           line(Iv, "{r⁴}{4}·(α + sin α·cos α) − A·s²",
                QString("{%1⁴}{4}·(%2 + %3) − %4·%5²").arg(r, a, brackets(angular(sinCos)), n(v.A, 2), n(q.s)), q.Iv, 4) +
           turned(q.Iu, q.Iv, q.phi, v);
}

// between the directions of x and y
QString writer::quarterCircle(const QPointF &centre, double radius, const areaValues &v) const
{
    const QString r = n(radius);
    const bool right = v.c.x() > centre.x(), up = v.c.y() > centre.y();
    const auto coordinate = [&](const QString &name, bool positive, double from, double value)
    {
        const QString sign = positive ? " + " : " − ";
        return line(name, name + "<sub>M</sub>" + sign + "{4·r}{3·π}", n(from) + sign + "{4·" + r + "}{3·π}", value, 1);
    };
    const auto inertia = [&](const QString &name, const QString &factor, double value)
    { return line(name, factor + "·r⁴", numberText(value / std::pow(radius, 4)) + "·" + r + "⁴", value, 4); };
    return "<p>A quarter of a circle with the radius <i>r</i> around <i>M</i>:</p>" +
           line("A", "{π·r²}{4}", "{π·" + r + "²}{4}", v.A, 2) +
           coordinate("x", right, centre.x(), v.c.x()) +
           coordinate("y", up, centre.y(), v.c.y()) +
           inertia(Ix, Iy + " = ({π}{16} − {4}{9·π})", v.Ix) +
           inertia(Ixy, right == up ? "({1}{8} − {4}{9·π})" : "({4}{9·π} − {1}{8})", v.Ixy);
}

QString writer::triangle(const piece &p) const
{
    const areaValues &v = p.values;
    const QList<QPointF> &q = p.points;
    QStringList corners, dx2, dy2, dxy;
    for(int i = 0; i < 3; i++)
    {
        const QPointF d = q[(i + 1) % 3] - q[i];
        corners << QString("%1 (%2 | %3)").arg(QString::number(i + 1), n(q[i].x()), n(q[i].y()));
        dx2 << b(d.x()) + "²";
        dy2 << b(d.y()) + "²";
        dxy << b(d.x()) + "·" + b(d.y());
    }
    const QPointF e = q[1] - q[0], f = q[2] - q[0];
    const QString A36 = "{" + n(v.A, 2) + "}{36}·(";
    return "<p>The corners are " + corners.join(", ") + ". Δ<i>x</i> and Δ<i>y</i> go from one corner to the next:</p>" +
           line("A", "{|Δx<sub>12</sub>·Δy<sub>13</sub> − Δy<sub>12</sub>·Δx<sub>13</sub>|}{2}",
                QString("{|%1·%2 − %3·%4|}{2}").arg(b(e.x()), b(f.y()), b(e.y()), b(f.x())), v.A, 2) +
           line("x", "{x<sub>1</sub> + x<sub>2</sub> + x<sub>3</sub>}{3}",
                QString("{%1 + %2 + %3}{3}").arg(b(q[0].x()), b(q[1].x()), b(q[2].x())), v.c.x(), 1) +
           line("y", "{y<sub>1</sub> + y<sub>2</sub> + y<sub>3</sub>}{3}",
                QString("{%1 + %2 + %3}{3}").arg(b(q[0].y()), b(q[1].y()), b(q[2].y())), v.c.y(), 1) +
           line(Ix, "{A}{36}·Σ Δy²", A36 + dy2.join(" + ") + ")", v.Ix, 4) +
           line(Iy, "{A}{36}·Σ Δx²", A36 + dx2.join(" + ") + ")", v.Iy, 4) +
           line(Ixy, "{A}{36}·Σ Δx·Δy", A36 + dxy.join(" + ") + ")", v.Ixy, 4);
}

QString writer::formulas(const part &p, const piece &q, const QString &sketch) const
{
    const QString picture = QString("<p><img src=\"%1\" width=\"%2\" height=\"%3\"></p>").arg(sketch).arg(sketchSize.width()).arg(sketchSize.height());
    switch(p.type())
    {
    case part::Rectangle:
        return picture + rectangle(p, q.values);
    case part::Circle:
        return picture + circle(p, q.values);
    case part::Sector:
        return picture + sector(p, q.values);
    case part::Polygon:
        break;
    }
    return picture + triangle(q);
}

QString writer::parts(int shown) const
{
    const QString about = "<p>Every part has formulas for its area <i>A</i>, its centre and its moments of inertia about the axes <i>x</i> and <i>y</i> through this centre.</p>";
    QString html = shown < 0 ? "<h2>1&emsp;Parts</h2>" + about : "";
    for(int i = 0; i < s.parts.size(); i++)
    {
        if(shown >= 0 && i != shown)
            continue;
        const part &p = s.parts[i];
        const QString name = "#" + QString::number(i + 1) + " " + p.name(), hole = p.isHole() ? "<p>This is a hole, its values are subtracted.</p>" : "";
        html += shown < 0 ? "<h3>" + name + "</h3>" + hole
                          : "<h2>1&emsp;Part <a href=\"choose\">" + name + " <span class=\"arrow\">▾</span></a></h2>" + about + hole;
        if(p.type() == part::Polygon)
            html += "<p>A polygon is split into triangles.</p>";
        const QList<piece> pieces = p.pieces();
        for(int k = 0; k < pieces.size(); k++)
            html += (p.type() == part::Polygon ? "<h3>triangle #" + number(i, k) + "</h3>" : "") + formulas(p, pieces[k], sketchName(i, k));
    }
    return html;
}

// empty if everything is fine
static QString nothingToCalculate(const section &s)
{
    if(s.parts.isEmpty())
        return "Draw a rectangle, circle, sector or polygon to start.";
    if(!(s.values().A > 0))
        return "The holes are larger than the area, there is nothing to calculate.";
    return QString();
}

QString mainResults(const section &s, const unit &u)
{
    const QString nothing = nothingToCalculate(s);
    return nothing.isEmpty() ? writer(s, u).results() : nothing;
}

QString sketchName(int i, int k)
{
    return QString("sketch%1.%2").arg(i).arg(k);
}

QString report(const section &s, const unit &u, const QString &selectionColor, const QList<int> &selection, int shown)
{
    const QString nothing = nothingToCalculate(s);
    if(!nothing.isEmpty())
        return "<p>" + nothing + "</p>";
    const writer w(s, u);
    return w.parts(shown) + w.tables(selectionColor, selection) + w.principalAxes();
}
