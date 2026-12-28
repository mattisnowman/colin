// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include <QImage>
#include <QPainter>
#include <QtTest>
#include <cmath>

#include "corners.h"
#include "coverage.h"
#include "document.h"
#include "report.h"

static bool near(double a, double b, double tolerance = 1e-9)
{
    if(std::abs(a - b) <= tolerance * std::max({1e-3, std::abs(a), std::abs(b)}))
        return true;
    qWarning() << a << "is not" << b;
    return false;
}

static bool same(const areaValues &a, const areaValues &b, double tolerance = 1e-9)
{
    return near(a.A, b.A, tolerance) && near(a.c.x(), b.c.x(), tolerance) && near(a.c.y(), b.c.y(), tolerance) &&
           near(a.Ix, b.Ix, tolerance) && near(a.Iy, b.Iy, tolerance) && near(a.Ixy, b.Ixy, tolerance);
}

static part rect(double x, double y, double b, double h, bool hole = false)
{
    return part(part::Rectangle, hole, {QPointF(x, y), QPointF(x + b, y + h)});
}

static part polygon(const QList<QPointF> &points)
{
    return part(part::Polygon, false, points);
}

static areaValues values(const QList<part> &parts)
{
    return section{parts}.values();
}

// integrated along the outline, without any triangles
static areaValues integrated(const QList<QPointF> &p)
{
    areaValues v; // the moments of inertia about the origin first
    for(int i = 0; i < p.size(); i++)
    {
        const QPointF a = p[i], b = p[(i + 1) % p.size()];
        const double cross = a.x() * b.y() - b.x() * a.y();
        v.A += cross / 2;
        v.c += cross / 6 * (a + b);
        v.Ix += cross / 12 * (a.y() * a.y() + a.y() * b.y() + b.y() * b.y());
        v.Iy += cross / 12 * (a.x() * a.x() + a.x() * b.x() + b.x() * b.x());
        v.Ixy += cross / 24 * (2 * a.x() * a.y() + a.x() * b.y() + b.x() * a.y() + 2 * b.x() * b.y());
    }
    v.c /= v.A;
    return {v.A, v.c, v.Ix - v.A * v.c.y() * v.c.y(), v.Iy - v.A * v.c.x() * v.c.x(), v.Ixy - v.A * v.c.x() * v.c.y()};
}

// the arc of a sector as a polygon with many corners
static part roughSector(const QPointF &c, double r, double from, double to)
{
    QList<QPointF> points = {c};
    const int n = 1000;
    for(int i = 0; i <= n; i++)
    {
        const double a = qDegreesToRadians(from + (to - from) * i / n);
        points.append(c + r * QPointF(std::cos(a), std::sin(a)));
    }
    return polygon(points);
}

static QList<QPointF> scaled(QList<QPointF> points, double factor)
{
    for(QPointF &p : points)
        p *= factor;
    return points;
}

static section rotated(QList<part> parts, double degrees)
{
    for(part &p : parts)
        p.rotate({3, 1}, degrees);
    return {parts};
}

static section randomSection(QRandomGenerator &random)
{
    const auto number = [&]
    { return random.bounded(10.); };
    section s;
    while(s.parts.size() < 6)
    {
        const bool hole = random.bounded(3) == 0;
        const part::Type type = part::Type(random.bounded(4));
        QList<QPointF> points;
        for(int i = 0; i < (type == part::Polygon ? 5 : part::pointCount(type)); i++)
            points.append({number(), number()});
        part p(type, hole, points);
        if(type == part::Sector)
            p = part::sector(hole, points[0], number() / 2 + 0.1, 36 * number(), 36 * number());
        p.rotate({5, 5}, 36 * number());
        if(p.isValid())
            s.parts.append(p);
    }
    return s;
}

/* Without any formula: every part is painted, and all pixels are summed up.
 * mistakes is the area that is counted too often or subtracted from nothing */
static areaValues sumOfPixels(const section &s, double *mistakes = nullptr)
{
    const int size = 500;
    const QRectF extent = s.extent();
    const double pixel = qMax(extent.width(), extent.height()) / size;
    QList<int> sums(size * size); // white is 255
    for(const part &q : s.parts)
    {
        QImage image(size, size, QImage::Format_Grayscale8);
        image.fill(Qt::black);
        QPainter p(&image);
        p.setRenderHint(QPainter::Antialiasing);
        p.scale(1 / pixel, 1 / pixel);
        p.translate(-extent.topLeft());
        const QList<QPointF> &points = q.points();
        if(q.type() == part::Circle || q.type() == part::Sector) // the arcs of Qt are up to 0.1% wrong
        {
            const QPointF d = points[1] - points[0];
            const double span = q.type() == part::Circle ? 360 : sectorSpan(points);
            p.fillPath(roughSector(points[0], length(d), angle(d), angle(d) + span).path(), Qt::white);
        }
        else
            p.fillPath(q.path(), Qt::white);
        p.end();
        const uchar *gray = image.constBits();
        for(int i = 0; i < sums.size(); i++)
            sums[i] += q.sign() * gray[i];
    }

    areaValues v; // the moments of inertia about the origin first
    double wrong = 0;
    for(int i = 0; i < sums.size(); i++)
    {
        const double count = sums[i] / 255., dA = count * pixel * pixel;
        const QPointF p = extent.topLeft() + pixel * QPointF(i % size + 0.5, i / size + 0.5);
        v.A += dA;
        v.c += dA * p;
        v.Ix += dA * p.y() * p.y();
        v.Iy += dA * p.x() * p.x();
        v.Ixy += dA * p.x() * p.y();
        wrong += std::max({count - 1, -count, 0.}) * pixel * pixel;
    }
    v.c /= v.A;
    v.Ix -= v.A * v.c.y() * v.c.y();
    v.Iy -= v.A * v.c.x() * v.c.x();
    v.Ixy -= v.A * v.c.x() * v.c.y();
    if(mistakes)
        *mistakes = wrong;
    return v;
}

// what is counted too often or subtracted from nothing
static double areaOfMistakes(const section &s)
{
    double sum = 0;
    for(const mistake &m : findMistakes(s))
        sum += (m.count > 1 ? m.count - 1 : -m.count) * polygon(m.outline).area();
    return sum;
}

// with the formulas of all parts, the page only shows one of them
static QString wholeReport(const section &s, const unit &u, const QString &selectionColor = QString(), const QList<int> &selection = {})
{
    QString html;
    for(int i = 0; i < s.parts.size(); i++)
        html += report(s, u, selectionColor, selection, i).section("<h2>2", 0, 0);
    return html + report(s, u, selectionColor, selection).section("<h2>2", 1);
}

// the equations of the calculation in meters as plain text, a fraction is {a}{b}
static QStringList equations(const section &s)
{
    static const QRegularExpression equation("<thead><tr>(.*?)</tr><tr>(.*?)</tr></thead>"), numerator("<td align=\"center\"[^>]*>(.*?)</td>"), tag("<[^>]*>");
    QStringList lines;
    const QString html = wholeReport(s, unit::all()[2]);
    for(const QRegularExpressionMatch &m : equation.globalMatch(html))
    {
        QString line = m.captured(1);
        for(const QRegularExpressionMatch &below : numerator.globalMatch(m.captured(2)))
        {
            const QRegularExpressionMatch above = numerator.match(line);
            line.replace(above.capturedStart(), above.capturedLength(), "{" + above.captured(1) + "}{" + below.captured(1) + "}");
        }
        line.remove(tag);
        lines << line.insert(line.indexOf('='), ' ');
    }
    return lines;
}

class tst_section : public QObject
{
    Q_OBJECT
private slots:
    void rectangle();
    void circle();
    void triangle();
    void sector_data();
    void sector();
    void polygons_data();
    void polygons();
    void randomPolygons();
    void crossingPolygons_data();
    void crossingPolygons();
    void holes();
    void heb240();
    void contains();
    void corners_data();
    void corners();
    void mistakes_data();
    void mistakes();
    void randomMistakes();
    void pieces_data();
    void pieces();
    void pixels_data();
    void pixels();
    void principalAxes();
    void dimensions();
    void setPoint();
    void rotate();
    void rotateSelection();
    void bounds();
    void symmetry();
    void undo();
    void files();
    void clipboard();
    void colin();
    void numbers();
    void printedEquations();
    void reports();
};

void tst_section::rectangle()
{
    const areaValues v = values({rect(1, 2, 3, 4)});
    QVERIFY(same(v, {12, {2.5, 4}, 3 * 64 / 12., 4 * 27 / 12., 0}));
}

void tst_section::circle()
{
    const areaValues v = values({part(part::Circle, false, {{1, 1}, {1, 3}})});
    QVERIFY(same(v, {4 * M_PI, {1, 1}, 4 * M_PI, 4 * M_PI, 0}));
}

void tst_section::triangle()
{
    // b*h^3/36 and b^2*h^2/72, the right angle at the origin
    const areaValues v = values({polygon({{0, 0}, {3, 0}, {0, 6}})});
    QVERIFY(same(v, {9, {1, 2}, 3 * 216 / 36., 6 * 27 / 36., -9 * 36 / 72.}));
}

void tst_section::sector_data()
{
    QTest::addColumn<double>("from");
    QTest::addColumn<double>("to");
    QTest::newRow("quarter") << 0. << 90.;
    QTest::newRow("half") << 90. << 270.;
    QTest::newRow("over zero") << -30. << 45.;
    QTest::newRow("large") << 100. << 400.;
    QTest::newRow("full") << 20. << 380.;
}

void tst_section::sector()
{
    QFETCH(double, from);
    QFETCH(double, to);
    const QPointF c(3, -2);
    const part s = part::sector(false, c, 2, from, to);
    if(to - from < 360)
        QVERIFY(same(values({s}), values({roughSector(c, 2, from, to)}), 1e-4));
    else
        QVERIFY(same(values({s}), values({part(part::Circle, false, {c, c + QPointF(2, 0)})})));
}

void tst_section::polygons_data()
{
    // the same area once as a polygon and once as rectangles
    QTest::addColumn<QList<QPointF>>("points");
    QTest::addColumn<QList<QRectF>>("rects");
    QTest::newRow("square") << QList<QPointF>{{0, 0}, {2, 0}, {2, 2}, {0, 2}} << QList<QRectF>{{0, 0, 2, 2}};
    QTest::newRow("clockwise") << QList<QPointF>{{0, 0}, {0, 2}, {2, 2}, {2, 0}} << QList<QRectF>{{0, 0, 2, 2}};
    QTest::newRow("point on an edge") << QList<QPointF>{{0, 0}, {1, 0}, {2, 0}, {2, 2}, {1, 2}, {0, 2}} << QList<QRectF>{{0, 0, 2, 2}};
    QTest::newRow("L") << QList<QPointF>{{0, 0}, {5, 0}, {5, 1}, {1, 1}, {1, 8}, {0, 8}}
                       << QList<QRectF>{{0, 0, 5, 1}, {0, 1, 1, 7}};
    QTest::newRow("U") << QList<QPointF>{{0, 0}, {6, 0}, {6, 5}, {5, 5}, {5, 1}, {1, 1}, {1, 5}, {0, 5}}
                       << QList<QRectF>{{0, 0, 6, 1}, {0, 1, 1, 4}, {5, 1, 1, 4}};
    QTest::newRow("Z") << QList<QPointF>{{0, 0}, {4, 0}, {4, 5}, {7, 5}, {7, 6}, {3, 6}, {3, 1}, {0, 1}}
                       << QList<QRectF>{{0, 0, 4, 1}, {3, 1, 1, 5}, {4, 5, 3, 1}};
}

void tst_section::polygons()
{
    QFETCH(QList<QPointF>, points);
    QFETCH(QList<QRectF>, rects);
    QList<part> parts;
    for(const QRectF &r : rects)
        parts.append(rect(r.x(), r.y(), r.width(), r.height()));
    const areaValues expected = values(parts);
    // the result does not depend on the first corner
    for(int i = 0; i < points.size(); i++)
    {
        QVERIFY(polygon(points).isValid());
        QVERIFY(same(values({polygon(points)}), expected));
        points.append(points.takeFirst());
    }
    // and in millimetres there is no other result
    for(QPointF &p : points)
        p /= 1000;
    QVERIFY(polygon(points).isValid());
    QVERIFY(near(values({polygon(points)}).Ix * 1e12, expected.Ix));
}

void tst_section::randomPolygons()
{
    QRandomGenerator random(1);
    for(int run = 0; run < 200; run++)
    {
        QList<QPointF> points = {{0, 0}, {20, 0}, {0, 20}};
        for(int i = 0; i < 100; i++) // whole numbers, so that many corners are on one line
        {
            QList<QPointF> more = points;
            more.insert(random.bounded(points.size()), QPointF(random.bounded(20), random.bounded(20)));
            if(polygon(more).isValid())
                points = more;
        }
        part turned = polygon(points);
        turned.rotate({}, run);
        const QList<QPointF> &p = turned.points();
        QVERIFY(same(values({turned}), integrated(p)));
        QVERIFY(same(values({polygon({p.rbegin(), p.rend()})}), integrated(p))); // clockwise
    }
}

void tst_section::crossingPolygons_data()
{
    QTest::addColumn<QList<QPointF>>("points");
    QTest::newRow("bow tie") << QList<QPointF>{{0, 0}, {2, 2}, {2, 0}, {0, 2}};
    QTest::newRow("line") << QList<QPointF>{{0, 0}, {1, 0}, {2, 0}};
    QTest::newRow("spike") << QList<QPointF>{{0, 0}, {3, 0}, {2, 0}, {2, 2}};
    QTest::newRow("same point") << QList<QPointF>{{0, 0}, {2, 0}, {2, 0}, {2, 2}};
    QTest::newRow("corner on an edge") << QList<QPointF>{{0, 0}, {4, 0}, {4, 4}, {2, 0}, {0, 4}};
    QTest::newRow("two points") << QList<QPointF>{{0, 0}, {4, 0}};
}

void tst_section::crossingPolygons()
{
    QFETCH(QList<QPointF>, points);
    QVERIFY(!polygon(points).isValid());
}

void tst_section::holes()
{
    const areaValues v = values({rect(0, 0, 6, 8), rect(1, 1, 4, 6, true)});
    QVERIFY(same(v, {24, {3, 4}, (6 * 512 - 4 * 216) / 12., (8 * 216 - 6 * 64) / 12., 0}));
    QVERIFY(isPossible(v));
    QVERIFY(values({rect(0, 0, 1, 1), rect(0, 0, 2, 2, true)}).A < 0);
    QVERIFY(values({rect(0.2, 0, 0.1, 0.1), rect(0, 0, 0.1, 0.1, true)}).A == 0); // no rounding error
    QVERIFY(!isPossible(values({rect(0, 0, 2, 2), rect(9, 0, 1, 1, true)})));
}

// with its fillets: squares without a quarter of a circle. A = 106 cm2, Ix = 11260 cm4, Iy = 3923 cm4
void tst_section::heb240()
{
    const double b = 24, h = 24, s = 1, t = 1.7, r = 2.1;
    QList<part> parts = {rect(0, 0, b, t), rect(0, h - t, b, t), rect((b - s) / 2, t, s, h - 2 * t)};
    const double left = (b - s) / 2 - r, right = (b + s) / 2, top = h - t - r;
    parts << rect(left, t, r, r) << part::sector(true, {left, t + r}, r, 270, 360)
          << rect(right, t, r, r) << part::sector(true, {right + r, t + r}, r, 180, 270)
          << rect(left, top, r, r) << part::sector(true, {left, top}, r, 0, 90)
          << rect(right, top, r, r) << part::sector(true, {right + r, top}, r, 90, 180);
    const areaValues v = values(parts);
    QCOMPARE(qRound(v.A), 106);
    QCOMPARE(qRound(v.Ix / 10) * 10, 11260);
    QCOMPARE(qRound(v.Iy), 3923);
    QVERIFY(near(v.c.x(), 12) && near(v.c.y(), 12));
    QVERIFY(!isRotated(v));
    QVERIFY(findMistakes({parts}).isEmpty()); // everything only touches
    QCOMPARE(findPieces({parts}).size(), 1);

    parts = parts.first(3); // the same corners, but not by hand
    for(const corner &c : findCorners({parts}))
        if(c.inner)
            parts += rounding(c, r);
    QCOMPARE(parts.size(), 11);
    QVERIFY(same(values(parts), v));
}

void tst_section::contains()
{
    const double r = 0.005; // in meters, a small hole
    const part circle(part::Circle, false, {{1, 1}, {1 + r, 1}}), sector = part::sector(false, {1, 1}, r, 300, 30);
    for(int degrees = 5; degrees < 360; degrees += 10)
        for(const double part : {0.01, 0.99, 1.01})
        {
            const QPointF p = QPointF(1, 1) + polar(part * r, degrees);
            QCOMPARE(circle.contains(p), part < 1);
            QCOMPARE(sector.contains(p), part < 1 && (degrees > 300 || degrees < 30));
        }
    class part turned = rect(1, 1, r, r);
    turned.rotate({1, 1}, 45);
    QVERIFY(turned.contains({1, 1 + r}));
    QVERIFY(!turned.contains({1 + 0.9 * r, 1 + 0.5 * r}));
}

void tst_section::corners_data()
{
    QTest::addColumn<QList<part>>("parts");
    QTest::addColumn<int>("inner");
    QTest::addColumn<int>("outer");
    QTest::addColumn<double>("largest"); // radius of all inner corners, or of all if there is none
    const part base = rect(0, 0, 10, 2);
    QTest::newRow("box") << QList<part>{base} << 0 << 4 << 1.;
    QTest::newRow("L") << QList<part>{base, rect(0, 2, 2, 5)} << 1 << 5 << 5.;
    QTest::newRow("T") << QList<part>{base, rect(4, 2, 2, 7)} << 2 << 6 << 4.;
    QTest::newRow("cross") << QList<part>{rect(0, 4, 10, 2), rect(4, 0, 2, 10)} << 4 << 8 << 4.;
    QTest::newRow("U") << QList<part>{base, rect(0, 2, 1, 5), rect(9, 2, 1, 5)} << 2 << 6 << 4.;
    QTest::newRow("side by side") << QList<part>{base, rect(10, 0, 5, 2)} << 0 << 4 << 1.;
    QTest::newRow("apart") << QList<part>{base, rect(0, 3, 5, 2)} << 0 << 8 << 1.;
    QTest::newRow("box with a hole") << QList<part>{rect(0, 0, 10, 10), rect(1, 1, 8, 6, true)} << 4 << 4 << 3.;
    QTest::newRow("round hole") << QList<part>{rect(0, 0, 10, 10), part(part::Circle, true, {{5, 5}, {6, 5}})} << 0 << 4 << 5.;
    QTest::newRow("round end") << QList<part>{base, part::sector(false, {10, 1}, 1, -90, 90)} << 0 << 2 << 1.;
    QTest::newRow("round notch") << QList<part>{base, part(part::Circle, true, {{5, 2}, {6, 2}})} << 0 << 4 << 1.;
    QTest::newRow("end in a circle") << QList<part>{base, part(part::Circle, false, {{10, 1}, {13, 1}})} << 0 << 2 << 1.;
    QTest::newRow("quarter circle") << QList<part>{part::sector(false, {}, 5, 0, 90)} << 0 << 1 << 5.;
    QTest::newRow("polygon") << QList<part>{polygon({{0, 0}, {6, 0}, {6, 2}, {2, 2}, {2, 6}, {0, 6}})} << 1 << 5 << 4.;
    QTest::newRow("sloped") << QList<part>{base, polygon({{3, 2}, {5, 2}, {8, 5}, {6, 5}})} << 2 << 6 << 3 * std::sqrt(2) * std::tan(qDegreesToRadians(22.5));
}

void tst_section::corners()
{
    QFETCH(QList<part>, parts);
    QFETCH(int, inner);
    QFETCH(int, outer);
    QFETCH(double, largest);
    for(part &p : parts) // meters, as in the program
        p = part(p.type(), p.isHole(), scaled(p.points(), 0.01));
    for(const double degrees : {0., 33., 90., 180.})
    {
        const section before = rotated(parts, degrees);
        const qsizetype pieces = findPieces(before).size();
        const double mistakes = areaOfMistakes(before); // boxes on top of each other
        const QList<corner> all = findCorners(before);
        QList<corner> innerOnes = all;
        innerOnes.removeIf([](const corner &c)
                           { return !c.inner; });
        QCOMPARE(innerOnes.size(), inner);
        QCOMPARE(all.size(), inner + outer);
        QVERIFY(near(maxRadius(inner > 0 ? innerOnes : all), largest / 100, 1e-6));

        const double radius = 0.9 * maxRadius(all);
        section together = before;
        double area = before.values().A;
        for(const corner &c : all)
        {
            const double half = qDegreesToRadians(c.angle / 2);
            together.parts += rounding(c, radius);
            area += (c.inner ? 1 : -1) * radius * radius * (1 / std::tan(half) - (M_PI / 2 - half));
        }
        for(const part &p : together.parts)
            QVERIFY(p.isValid());
        QVERIFY(near(together.values().A, area));
        QVERIFY(near(areaOfMistakes(together), mistakes, 1e-3));
        QCOMPARE(findPieces(together).size(), pieces);
        QCOMPARE(findCorners(together).size(), 0); // they are round now

        section oneByOne = before;
        for(int i = 0; i < all.size(); i++)
        {
            const QList<corner> left = findCorners(oneByOne);
            QCOMPARE(left.size(), all.size() - i);
            QVERIFY(maxRadius({left.first()}) > radius);
            oneByOne.parts += rounding(left.first(), radius);
        }
        QVERIFY(same(oneByOne.values(), together.values()));

        // a second one does not get into the way of the first one, however large that is
        for(const double share : {0.5, 0.9, 1.})
        {
            section greedy = before;
            QList<corner> left = all;
            for(int i = 0; i < all.size() && !left.isEmpty(); i++)
            {
                greedy.parts += rounding(left.first(), share * left.first().maxRadius);
                QVERIFY(near(areaOfMistakes(greedy), mistakes, 1e-3));
                left = findCorners(greedy);
            }
            QVERIFY(left.isEmpty());
        }
    }
}

void tst_section::mistakes_data()
{
    QTest::addColumn<QList<part>>("parts");
    QTest::addColumn<int>("count"); // 1 if it is plausible
    QTest::addColumn<QList<int>>("wrong");
    const part square = rect(0, 0, 4, 4);
    const auto circle = [](double x, double y, double r, bool hole)
    { return part(part::Circle, hole, {{x, y}, {x + r, y}}); };
    const QList<int> none;
    QTest::newRow("nothing") << QList<part>{} << 1 << none;
    QTest::newRow("side by side") << QList<part>{square, rect(4, 1, 2, 2), rect(0, 4, 4, 1)} << 1 << none;
    QTest::newRow("only a corner") << QList<part>{square, rect(4, 4, 2, 2)} << 1 << none;
    QTest::newRow("overlap") << QList<part>{square, rect(3, 3, 2, 2)} << 2 << QList<int>{0, 1};
    QTest::newRow("same") << QList<part>{square, square} << 2 << QList<int>{0, 1};
    QTest::newRow("three") << QList<part>{square, square, square} << 3 << QList<int>{0, 1, 2};
    QTest::newRow("overlap subtracted") << QList<part>{square, rect(3, 3, 2, 2), rect(3, 3, 1, 1, true)} << 1 << none;
    QTest::newRow("circle inside, touching") << QList<part>{square, circle(2, 2, 2, true)} << 1 << none;
    QTest::newRow("hole over two areas") << QList<part>{square, rect(4, 0, 4, 4), circle(4, 2, 1, true)} << 1 << none;
    QTest::newRow("whole area is a hole") << QList<part>{square, rect(0, 0, 4, 4, true)} << 1 << none;
    QTest::newRow("area in a hole") << QList<part>{square, circle(2, 2, 1.5, true), circle(2, 2, 1, false), circle(2, 2, 0.5, true)} << 1 << none;
    QTest::newRow("hole sticks out") << QList<part>{square, circle(3.5, 2, 1, true)} << -1 << QList<int>{1};
    QTest::newRow("hole outside") << QList<part>{square, circle(9, 9, 1, true)} << -1 << QList<int>{1};
    QTest::newRow("holes overlap") << QList<part>{square, circle(1.5, 2, 1, true), circle(2.5, 2, 1, true)} << -1 << QList<int>{1, 2};
    QTest::newRow("half circle on top") << QList<part>{square, part::sector(false, {2, 4}, 2, 0, 180)} << 1 << none;
    QTest::newRow("half circle inside") << QList<part>{square, part::sector(false, {2, 4}, 2, 180, 360)} << 2 << QList<int>{0, 1};
    QTest::newRow("circles") << QList<part>{circle(0, 0, 1, false), circle(1.9, 0, 1, false)} << 2 << QList<int>{0, 1};
    QTest::newRow("circles touch") << QList<part>{circle(0, 0, 1, false), circle(2, 0, 1, false)} << 1 << none;
    QTest::newRow("polygon inside of an L") << QList<part>{polygon({{0, 0}, {5, 0}, {5, 1}, {1, 1}, {1, 5}, {0, 5}}), polygon({{1, 1}, {5, 1}, {1, 5}})} << 1 << none;
}

// the same section in another size, and turned so that no edge is vertical any more
static section transformed(const QList<part> &parts, double size, double degrees)
{
    const QTransform turn = QTransform::fromScale(size, size).rotate(degrees);
    section s;
    for(const part &p : parts)
    {
        const bool rectangle = p.type() == part::Rectangle;
        const QRectF r = p.bounds();
        const QList<QPointF> points = rectangle ? QList<QPointF>{r.topLeft(), r.topRight(), r.bottomRight(), r.bottomLeft()} : p.points();
        s.parts.append(part(rectangle ? part::Polygon : p.type(), p.isHole(), turn.map(QPolygonF(points))));
    }
    return s;
}

void tst_section::mistakes()
{
    QFETCH(QList<part>, parts);
    QFETCH(int, count);
    QFETCH(QList<int>, wrong);
    for(const double size : {1., 0.001})
        for(const double degrees : {0., 33.})
        {
            const QList<mistake> found = findMistakes(transformed(parts, size, degrees));
            QCOMPARE(found.isEmpty(), count == 1);
            for(const mistake &m : found)
            {
                QCOMPARE(m.count, count);
                QCOMPARE(m.parts, wrong);
            }
        }
    for(const double degrees : {0., 33., 90.}) // with rectangles
        QCOMPARE(findMistakes(rotated(parts, degrees)).isEmpty(), count == 1);
}

void tst_section::pieces_data()
{
    using numbers = QList<QList<int>>;
    QTest::addColumn<QList<part>>("parts");
    QTest::addColumn<numbers>("expected");
    const part square = rect(0, 0, 4, 4);
    const auto circle = [](double x, double y, double r, bool hole)
    { return part(part::Circle, hole, {{x, y}, {x + r, y}}); };
    QTest::newRow("nothing") << QList<part>{} << numbers{};
    QTest::newRow("side by side") << QList<part>{square, rect(4, 1, 2, 2), rect(1, 4, 1, 3)} << numbers{{0, 1, 2}};
    QTest::newRow("overlap") << QList<part>{square, rect(3, 3, 2, 2)} << numbers{{0, 1}};
    QTest::newRow("rounded numbers") << QList<part>{square, rect(4.0001, 1, 2, 2), rect(1, 4.0001, 1, 3)} << numbers{{0, 1, 2}};
    QTest::newRow("beside") << QList<part>{rect(5, 1, 2, 2), square} << numbers{{1}, {0}};
    QTest::newRow("above") << QList<part>{square, rect(0, 5, 2, 2), rect(2, 5, 1, 1)} << numbers{{0}, {1, 2}};
    QTest::newRow("only a corner") << QList<part>{square, rect(4, 4, 2, 2)} << numbers{{0}, {1}};
    QTest::newRow("circle on a line") << QList<part>{square, circle(2, 5, 1, false)} << numbers{{0}, {1}};
    QTest::newRow("half circle on a line") << QList<part>{square, part::sector(false, {2, 4}, 2, 0, 180)} << numbers{{0, 1}};
    QTest::newRow("hole") << QList<part>{square, circle(2, 2, 1.5, true)} << numbers{{0}};
    QTest::newRow("ring in a hole") << QList<part>{square, circle(2, 2, 1.5, true), circle(2, 2, 1, false), circle(2, 2, 0.5, true)} << numbers{{0}, {2}};
    QTest::newRow("bridge in a hole") << QList<part>{square, rect(1, 1, 2, 2, true), rect(1, 1.5, 2, 1)} << numbers{{0, 2}};
    QTest::newRow("cut apart") << QList<part>{square, rect(1, 0, 0.5, 4, true)} << numbers{{0}, {0}};
    QTest::newRow("cut apart and joined") << QList<part>{square, rect(1, 0, 0.5, 4, true), rect(0, 4, 4, 1)} << numbers{{0, 2}};
}

void tst_section::pieces()
{
    QFETCH(QList<part>, parts);
    QFETCH(QList<QList<int>>, expected);
    for(const double size : {1., 0.001})
        for(const double degrees : {0., 33., 90.})
            QCOMPARE(findPieces(transformed(parts, size, degrees)), expected);
    for(const double degrees : {0., 33., 90.}) // with rectangles
        QCOMPARE(findPieces(rotated(parts, degrees)), expected);
}

// compares it with counting the parts at many points
void tst_section::randomMistakes()
{
    QRandomGenerator random(42);
    const auto number = [&]
    { return random.bounded(10.); };
    for(int run = 0; run < 100; run++)
    {
        const section s = randomSection(random);
        QList<QPainterPath> paths;
        for(const part &p : s.parts)
            paths.append(p.path());
        const QList<mistake> found = findMistakes(s);
        int different = 0;
        for(int i = 0; i < 200; i++)
        {
            const QPointF q(number(), number());
            int count = 0, expected = 0;
            for(int k = 0; k < paths.size(); k++)
                expected += paths[k].contains(q) ? s.parts[k].sign() : 0;
            for(const mistake &m : found)
                if(m.outline.containsPoint(q, Qt::OddEvenFill))
                    count = m.count;
            different += count != (expected == 1 ? 0 : expected);
        }
        QVERIFY2(different <= 2, qPrintable(QString("run %1: %2 points").arg(run).arg(different))); // next to an arc
    }
}

void tst_section::pixels_data()
{
    QTest::addColumn<QList<part>>("parts");
    const auto turned = [](part p, double degrees)
    {
        p.rotate({}, degrees);
        return p;
    };
    const auto withRoundCorners = [](QList<part> parts, double radius)
    {
        for(const corner &c : findCorners({parts}))
            parts += rounding(c, radius);
        return parts;
    };
    const auto circle = [](double x, double y, double r, bool hole)
    { return part(part::Circle, hole, {{x, y}, {x + r, y}}); };
    const part base = rect(0, 0, 10, 2);
    const QList<part> profile = {rect(0, 0, 24, 1.7), rect(0, 22.3, 24, 1.7), rect(11.5, 1.7, 1, 20.6)};

    QTest::newRow("rectangle") << QList<part>{rect(1, 2, 3, 5)};
    QTest::newRow("turned rectangle") << QList<part>{turned(rect(1, 2, 3, 5), 33)};
    QTest::newRow("circle") << QList<part>{circle(1, 2, 3, false)};
    QTest::newRow("quarter circle") << QList<part>{part::sector(false, {1, 2}, 3, 90, 180)};
    QTest::newRow("half circle") << QList<part>{part::sector(false, {1, 2}, 3, 20, 200)};
    QTest::newRow("small sector") << QList<part>{part::sector(false, {1, 2}, 3, 100, 130)};
    QTest::newRow("large sector") << QList<part>{part::sector(false, {1, 2}, 3, 50, 350)};
    QTest::newRow("triangle") << QList<part>{polygon({{0, 0}, {5, 1}, {2, 4}})};
    QTest::newRow("concave polygon") << QList<part>{polygon({{0, 0}, {8, 0}, {8, 6}, {4, 2}, {1, 7}, {2, 3}})};
    QTest::newRow("T") << QList<part>{base, rect(4, 2, 2, 7)};
    QTest::newRow("L") << QList<part>{base, rect(0, 2, 2, 9)};
    QTest::newRow("tube") << QList<part>{circle(5, 5, 5, false), circle(5, 5, 4, true)};
    QTest::newRow("holes") << QList<part>{rect(0, 0, 10, 6), circle(2, 2, 1, true), rect(4, 1, 3, 2, true), part::sector(true, {8, 4}, 1.5, 200, 300)};
    QTest::newRow("area in a hole") << QList<part>{rect(0, 0, 10, 10), rect(1, 1, 8, 8, true), circle(4, 5, 2, false)};
    QTest::newRow("rounded rectangle") << withRoundCorners({rect(1, 2, 3, 5)}, 1);
    QTest::newRow("round corners") << withRoundCorners(profile, 0.8);
    QTest::newRow("turned round corners") << withRoundCorners(rotated(profile, 33).parts, 0.8);
    QTest::newRow("sloped round corners") << withRoundCorners({base, polygon({{3, 2}, {5, 2}, {8, 7}, {6, 7}})}, 0.7);
    QTest::newRow("overlap") << QList<part>{base, rect(4, 0, 2, 7), circle(5, 6, 2, false)};
    QTest::newRow("hole outside") << QList<part>{rect(0, 0, 10, 6), circle(10, 3, 2, true)};
    QRandomGenerator random(7);
    for(int i = 0; i < 10; i++)
        QTest::addRow("random %d", i) << randomSection(random).parts;
}

void tst_section::pixels()
{
    QFETCH(QList<part>, parts);
    const double tolerance = 3e-4;
    section s{parts};
    const areaValues v = s.values();
    for(part &p : parts)
        p.setHole(false);
    const areaValues all = values(parts); // the errors of areas and holes add up
    const auto close = [](double a, double b, double error)
    {
        if(std::abs(a - b) < error)
            return true;
        qWarning() << a << "is not" << b;
        return false;
    };

    double counted = 0;
    const areaValues w = sumOfPixels(s, &counted);
    QVERIFY(close(w.A, v.A, tolerance * all.A));
    QVERIFY(close(counted, areaOfMistakes(s), 10 * tolerance * all.A)); // many pixels are only partly wrong
    if(v.A < all.A / 4)                                                 // too little is left to compare the rest
        return;
    const double lengthError = tolerance * std::sqrt(all.A), inertiaError = tolerance * (all.Ix + all.Iy);
    QVERIFY(close(w.c.x(), v.c.x(), lengthError));
    QVERIFY(close(w.c.y(), v.c.y(), lengthError));
    QVERIFY(close(w.Ix, v.Ix, inertiaError));
    QVERIFY(close(w.Iy, v.Iy, inertiaError));
    QVERIFY(close(w.Ixy, v.Ixy, inertiaError));

    // the principal axes become x and y
    const principalValues m = principal(v);
    for(part &p : s.parts)
        p.rotate(v.c, -m.angle);
    const areaValues turned = sumOfPixels(s);
    QVERIFY(close(turned.Ix, m.I1, inertiaError));
    QVERIFY(close(turned.Iy, m.I2, inertiaError));
    QVERIFY(close(turned.Ixy, 0, inertiaError));
}

void tst_section::principalAxes()
{
    // a bar turned by 30 degrees, the axis along it has the smaller moment
    const double a = qDegreesToRadians(30.);
    const QPointF u(std::cos(a), std::sin(a)), n(-std::sin(a), std::cos(a));
    const areaValues v = values({polygon({{0, 0}, 6 * u, 6 * u + 2 * n, 2 * n})});
    const principalValues p = principal(v);
    QVERIFY(isRotated(v));
    QVERIFY(near(p.I1, 2 * 216 / 12.));
    QVERIFY(near(p.I2, 6 * 8 / 12.));
    QVERIFY(near(std::fmod(p.angle + 180, 180), 120));
}

void tst_section::dimensions()
{
    part r = part::standard(part::Rectangle);
    const double numbers[] = {1, 2, 4, 5, 90};
    for(int i = 0; i < 4; i++)
        r.setDimension(i, numbers[i]);
    QCOMPARE(r.bounds(), QRectF(1, 2, 4, 5));
    r.setDimension(4, 90); // about the first corner
    QCOMPARE(r.bounds(), QRectF(-4, 2, 5, 4));
    for(int i = 0; i < 5; i++)
        QVERIFY(near(r.dimensions()[i].value, numbers[i]));

    part s = part::standard(part::Sector);
    const double sectorNumbers[] = {2, 2, 3, 30, 200};
    for(int i = 0; i < 5; i++)
        s.setDimension(i, sectorNumbers[i]);
    for(int i = 0; i < 5; i++)
        QVERIFY(near(s.dimensions()[i].value, sectorNumbers[i]));

    part p = polygon({{0, 0}, {1, 0}, {0, 1}});
    p.setDimension(3, 7);
    QCOMPARE(p.points()[1], QPointF(1, 7));

    part c = part::standard(part::Circle);
    c.setDimension(2, 0);
    QVERIFY(!c.isValid());
}

void tst_section::setPoint()
{
    part s = part::sector(false, {0, 0}, 1, 0, 90);
    s.setPoint(1, {0, -2}); // start and radius
    s.setPoint(2, {-7, 0}); // only the direction counts
    const QList<dimension> d = s.dimensions();
    QVERIFY(near(d[2].value, 2));
    QVERIFY(near(d[3].value, -90) && near(d[4].value, 180));
    part r = rect(0, 0, 2, 3);
    for(int i = 0; i < 4; i++)
    {
        r.setPoint(i, r.handles()[i] + QPointF(1, 1));
        QCOMPARE(r.handles()[i], rect(0, 0, 2, 3).handles()[i] + QPointF(1, 1));
        r = rect(0, 0, 2, 3);
    }
    s.setPoint(0, {5, 5});
    QVERIFY(near(s.dimensions()[2].value, 2));
}

void tst_section::rotate()
{
    const QPointF centre(1, 2);
    for(const part &p : {rect(0, 0, 4, 2), rect(4, 2, -4, -2), part(part::Circle, false, {{3, 3}, {4, 3}}), part::sector(false, {1, 1}, 2, 10, 70), polygon({{0, 0}, {3, 1}, {1, 4}})})
        for(const double degrees : {30., 90., 135., -200.})
        {
            part q = p;
            q.rotate(centre, degrees);
            QVERIFY(q.isValid());
            const areaValues before = values({p}), after = values({q});
            QVERIFY(near(after.A, before.A));
            const QPointF c = centre + QTransform().rotate(degrees).map(before.c - centre);
            QVERIFY(near(after.c.x(), c.x()) && near(after.c.y(), c.y()));
            QVERIFY(near(principal(after).I1, principal(before).I1) && near(principal(after).I2, principal(before).I2));
            if(p.type() == part::Rectangle)
            {
                QVERIFY(same(after, values({polygon(q.outline())})));
                for(int i = 0; i < 4; i++) // only the opposite corner and the angle stay
                {
                    part moved = q;
                    moved.setPoint(i, q.handles()[i] + QPointF(0.5, 0.3));
                    const QPointF d = moved.handles()[i] - q.handles()[i] - QPointF(0.5, 0.3);
                    QVERIFY(length(d) < 1e-9);
                    QVERIFY(length(moved.handles()[i ^ 1] - q.handles()[i ^ 1]) < 1e-9);
                    QCOMPARE(moved.rotation(), q.rotation());
                }
            }
            q.rotate(centre, -degrees);
            QVERIFY(same(values({q}), before));
            QVERIFY(near(q.rotation(), 0));
        }

    part turned = rect(0, 0, 4, 2);
    turned.rotate({0, 0}, 90);
    QCOMPARE(turned.bounds(), QRectF(-2, 0, 2, 4));
    QVERIFY(!isRotated(values({turned})));
    QVERIFY(report(section{{turned}}, unit::all()[0], "").contains("is rotated by"));
}

void tst_section::rotateSelection()
{
    document doc;
    const section L{{rect(0, 0, 4, 1), rect(0, 1, 1, 3), rect(0.2, 0.2, 0.5, 0.5, true)}};
    doc.change(L, "a", {0, 1, 2});
    const areaValues before = L.values();
    doc.rotateSelection(20);
    const areaValues after = doc.current().values();
    QVERIFY(near(after.c.x(), before.c.x()) && near(after.c.y(), before.c.y())); // the centre stays
    QVERIFY(near(principal(after).I1, principal(before).I1));
    QCOMPARE(doc.selection(), QList<int>({0, 1, 2}));
    QVERIFY(findMistakes(doc.current()).isEmpty());

    document pasted; // the angle is also in the files
    QVERIFY(pasted.paste(doc.selectionToText()));
    QCOMPARE(pasted.current(), doc.current());
    doc.undoStack()->undo();
    QCOMPARE(doc.current(), L);

    doc.select({2}); // a hole alone
    doc.rotateSelection(90);
    QCOMPARE(doc.current().parts[2].bounds(), QRectF(0.2, 0.2, 0.5, 0.5));
}

void tst_section::bounds()
{
    for(const double x : {1e200, qInf(), qQNaN()})
        QVERIFY(!part(part::Circle, false, {{0, 0}, {x, 0}}).isValid());

    const QRectF r = part::sector(false, {0, 0}, 2, -45, 45).bounds();
    QVERIFY(near(r.left(), 0) && near(r.right(), 2) && near(r.height(), 2 * std::sqrt(2)));
    QCOMPARE(part(part::Circle, false, {{0, 0}, {0, 1}}).bounds(), QRectF(-1, -1, 2, 2));
}

void tst_section::symmetry()
{
    const auto symmetric = [](const QList<part> &parts, bool x, bool y)
    { return section{parts, x, y}; };

    // half of an H
    const part flange = rect(2, -3, 1, 6), web = rect(0, -0.5, 2, 1);
    const section h = symmetric({flange, web}, false, true);
    QCOMPARE(h.images().size(), 4);
    QCOMPARE(h.images().last().number(), QString("2′"));
    QVERIFY(same(h.values(), values({flange, rect(-2, -0.5, 4, 1), rect(-3, -3, 1, 6)})));
    QCOMPARE(h.extent(), QRectF(-3, -3, 6, 6));
    QVERIFY(describeMistakes(h).isEmpty());
    const QString text = report(h, unit::all()[0], "");
    QVERIFY(!text.contains("′")); // the drawn half is counted twice
    QCOMPARE(text.count("because of the symmetry"), 2);

    // what crosses the axis overlaps with its image, also in the middle
    for(const part &p : {rect(-1, 0, 3, 1), rect(-1, 0, 2, 1), part(part::Circle, false, {{0, 0}, {1, 0}}), part::sector(false, {}, 1, 30, 390)})
    {
        const section s = symmetric({p}, false, true);
        QVERIFY(near(s.values().A, 2 * p.area()));
        QCOMPARE(describeMistakes(s), QStringList("The areas #1, #1′ overlap, this is counted more than once."));
    }

    // every shape is reflected
    part turned = rect(3, 1, 2, 1);
    turned.rotate(QPointF(3, 1), 20);
    for(const part &p : {turned, part(part::Circle, false, {QPointF(2, 3), QPointF(3, 3)}), part::sector(false, QPointF(2, 3), 1, 20, 250), polygon({{1, 1}, {4, 2}, {2, 2}, {2, 5}})})
    {
        const areaValues v = values({p});
        QVERIFY(same(values({p.mirrored(true, false)}), {v.A, QPointF(v.c.x(), -v.c.y()), v.Ix, v.Iy, -v.Ixy}));
        QVERIFY(same(values({p.mirrored(false, true)}), {v.A, QPointF(-v.c.x(), v.c.y()), v.Ix, v.Iy, -v.Ixy}));
        QVERIFY(same(values({p.mirrored(true, true)}), {v.A, -v.c, v.Ix, v.Iy, v.Ixy}));
        QCOMPARE(symmetric({p}, true, true).images().size(), 4);
    }

    // a quarter has one corner to round, the images are rounded too
    section quarter = symmetric({rect(0, 0, 2, 1)}, true, true);
    const QList<corner> corners = findCorners(quarter);
    QCOMPARE(corners.size(), 1);
    QVERIFY(near(maxRadius(corners), 1, 1e-3));
    quarter.parts += rounding(corners[0], 0.5);
    QVERIFY(near(quarter.values().A, 8 - (4 - M_PI) * 0.25));

    // the rounding of the tip on the axis would be counted twice
    const section roof = symmetric({polygon({{0, 0}, {2, 0}, {0, 2}})}, false, true);
    QCOMPARE(findCorners(roof).size(), 1);

    // belongs to the file and can be undone
    document doc;
    doc.change(h, "a");
    QTemporaryDir folder;
    QVERIFY(doc.save(folder.filePath("a.colin-cs")));
    document opened;
    QVERIFY(opened.open(folder.filePath("a.colin-cs")));
    QVERIFY(opened.current() == h);
    doc.undoStack()->undo();
    QVERIFY(!doc.current().symmetricY);
}

void tst_section::undo()
{
    document doc;
    const section one{{rect(0, 0, 1, 1)}}, two{{rect(0, 0, 1, 1), rect(1, 0, 1, 1)}};
    doc.change(one, "a");
    doc.change(two, "b", {1});
    QCOMPARE(doc.selection(), QList<int>{1});
    doc.switchHoles();
    QVERIFY(doc.current().parts[1].isHole());
    QCOMPARE(doc.selection(), QList<int>{1});
    doc.deleteSelection();
    QCOMPARE(doc.current(), one);
    doc.undoStack()->undo();
    doc.undoStack()->undo();
    QCOMPARE(doc.current(), two);
    doc.undoStack()->undo();
    QCOMPARE(doc.current(), one);
}

void tst_section::files()
{
    QTemporaryDir dir;
    const QString path = dir.filePath("a.colin-cs");
    document doc;
    section s{{rect(0.1, 0.2, 1 / 3., 1), part::sector(true, {1, 1}, 2, 10, 60), polygon({{0, 0}, {1, 0}, {0, 1}})}};
    doc.change(s, "a");
    QVERIFY(doc.save(path));
    QVERIFY(doc.undoStack()->isClean());
    document other;
    QVERIFY(other.open(path));
    QCOMPARE(other.current(), s);

    QFile broken(dir.filePath("broken"));
    QVERIFY(broken.open(QIODevice::WriteOnly));
    broken.write(R"({"colin-cs": 1, "parts": [{"type": "circle", "points": [[1, 1]]}]})");
    broken.close();
    QVERIFY(!other.open(broken.fileName()));
    QCOMPARE(other.current(), s); // nothing is lost
}

void tst_section::clipboard()
{
    document doc;
    doc.change(section{{rect(0, 0, 2, 1)}}, "a", {0});
    QVERIFY(doc.paste(doc.selectionToText()));
    QCOMPARE(doc.current().parts[1].bounds(), QRectF(2, 0, 2, 1));
    QCOMPARE(doc.selection(), QList<int>{1});
    QVERIFY(!doc.paste("something else"));
}

void tst_section::colin()
{
    document doc;
    doc.change(section{{rect(0, 0, 0.5, 0.25)}}, "a");
    QXmlStreamReader xml(doc.forColin());
    QVERIFY(xml.readNextStartElement() && xml.name() == u"ColinClipboard" && xml.attributes().value("version") == u"0.02");
    QVERIFY(xml.readNextStartElement() && xml.name() == u"crossSection");
    QCOMPARE(xml.attributes().value("A").toDouble(), 0.125);
    QCOMPARE(xml.attributes().value("I").toDouble(), 0.5 * 0.25 * 0.25 * 0.25 / 12);
    QCOMPARE(xml.attributes().value("h").toDouble(), 0.25);
}

void tst_section::numbers()
{
    QCOMPARE(unit::all()[0].text(1.126e-4, 4), "1.126·10⁸");
    QCOMPARE(unit::all()[1].text(1.126e-4, 4), "11260");
    QCOMPARE(unit::all()[2].text(-1.5e-7), "−1.5·10⁻⁷");
    QCOMPARE(unit::all()[1].powerName(4), "cm⁴");
    QCOMPARE(editText(0.1 + 0.2), "0.3");
    bool ok;
    QCOMPARE(fromText("−2,5", &ok), -2.5);
    QVERIFY(ok);
    fromText("abc", &ok);
    QVERIFY(!ok);
}

void tst_section::reports()
{
    // a quarter of a circle has formulas of its own
    for(const double from : {0., 90., 180., 270., 30.})
    {
        const part quarter = part::sector(false, QPointF(3, 5), 2, from, from + 90);
        const bool alongAxes = from != 30;
        QCOMPARE(report(section{{quarter}}, unit::all()[0], "").contains("A quarter of a circle"), alongAxes);
        if(!alongAxes)
            continue;
        const double x = from == 0 || from == 270 ? 1 : -1, y = from < 180 ? 1 : -1, s = 4 * 2 / (3 * M_PI);
        const double I = 16 * (M_PI / 16 - 4 / (9 * M_PI));
        QVERIFY(same(values({quarter}), {M_PI, QPointF(3 + x * s, 5 + y * s), I, I, x * y * 16 * (1. / 8 - 4 / (9 * M_PI))}));
    }
    QVERIFY(!report(section{{part::sector(false, QPointF(), 2, 0, 180)}}, unit::all()[0], "").contains("A quarter"));

    for(const double angle : {180, 360})
        QVERIFY(!report(section{{part::sector(false, QPointF(), 0.1, 0, angle)}}, unit::all()[1], "").contains("⁻")); // rounding errors

    const section s{{rect(0, 0, 0.05, 0.01), polygon({{0, 0.01}, {0.01, 0.01}, {0, 0.09}}),
                     part::sector(true, {0.02, 0.005}, 0.002, 0, 90), part(part::Circle, true, {{0.03, 0.005}, {0.03, 0.007}})}};
    const QString html = wholeReport(s, unit::all()[1], "#ff0000", {0});
    QVERIFY(html.contains("triangle #2.1") && html.contains("#ff0000") && html.contains("Axis 1"));
    QVERIFY(!html.contains("nan") && !html.contains("%"));
    QVERIFY(report(section{{part(part::Circle, false, {{0.09, 0.21}, {0.1, 0.21}})}}, unit::all()[1], "").contains("= <b>21 cm</b>"));
    QVERIFY(report(section(), unit::all()[0], "").contains("Draw"));
    QCOMPARE(describeMistakes(section{{rect(0, 0, 2, 2), rect(1, 0, 2, 2), rect(2, 1, 2, 1, true)}}),
             QStringList({"The areas #1, #2 overlap, this is counted more than once.", "The hole #3 is not fully covered by an area."}));
    QCOMPARE(describeMistakes(section{{rect(0, 0, 9, 9), rect(20, 0, 2, 2), rect(22, 0, 2, 2), rect(10, 0, 1, 1)}}),
             QStringList("Not connected with the rest: #2, #3 / #4"));
    QVERIFY(mainResults(s, unit::all()[1]).contains("cm⁴"));
    if(qEnvironmentVariableIsSet("PRINT_REPORT"))
        qInfo().noquote() << html;
}

void tst_section::printedEquations()
{
    const section all{{rect(1, -2, 2, 3),
                       part(part::Rectangle, false, {{0, 0}, polar(4, 30) + polar(2, 120)}, 30),
                       part(part::Circle, false, {{3, 4}, {5, 4}}),
                       part::sector(false, {1, 2}, 3, 0, 120),
                       part::sector(true, {3, 5}, 2, 90, 180),
                       polygon({{0, 0}, {4, 1}, {1, 3}})}};
    QCOMPARE(equations(all), QStringList({"A = b·h = 2·3 = 6 m²",
                                          "x = {x1 + x2}{2} = {1 + 3}{2} = 2 m",
                                          "y = {y1 + y2}{2} = {(−2) + 1}{2} = −0.5 m",
                                          "Ix = {b·h³}{12} = {2·3³}{12} = 4.5 m⁴",
                                          "Iy = {h·b³}{12} = {3·2³}{12} = 2 m⁴",
                                          "A = b·h = 4·2 = 8 m²",
                                          "x = {x1 + x2}{2} = {0 + 2.4641}{2} = 1.2321 m",
                                          "y = {y1 + y2}{2} = {0 + 3.7321}{2} = 1.866 m",
                                          "Iu = {b·h³}{12} = {4·2³}{12} = 2.6667 m⁴",
                                          "Iv = {h·b³}{12} = {2·4³}{12} = 10.667 m⁴",
                                          "Ix = Iu·cos² φ + Iv·sin² φ = 2.6667·cos² 30° + 10.667·sin² 30° = 4.6667 m⁴",
                                          "Iy = Iu·sin² φ + Iv·cos² φ = 2.6667·sin² 30° + 10.667·cos² 30° = 8.6667 m⁴",
                                          "Ixy = (Iv − Iu)·sin φ·cos φ = (10.667 − 2.6667)·sin 30°·cos 30° = 3.4641 m⁴",
                                          "A = π·r² = π·2² = 12.566 m²",
                                          "x = xM = 3 m",
                                          "y = yM = 4 m",
                                          "Ix = Iy = {π·r⁴}{4} = {π·2⁴}{4} = 12.566 m⁴",
                                          "A = α·r² = 1.0472·3² = 9.4248 m²",
                                          "s = {2·r·sin α}{3·α} = {2·3·0.86603}{3·1.0472} = 1.654 m",
                                          "x = xM + s·cos φ = 1 + 1.654·cos 60° = 1.827 m",
                                          "y = yM + s·sin φ = 2 + 1.654·sin 60° = 3.4324 m",
                                          "Iu = {r⁴}{4}·(α − sin α·cos α) = {3⁴}{4}·(1.0472 − 0.43301) = 12.437 m⁴",
                                          "Iv = {r⁴}{4}·(α + sin α·cos α) − A·s² = {3⁴}{4}·(1.0472 + 0.43301) − 9.4248·1.654² = 4.1912 m⁴",
                                          "Ix = Iu·cos² φ + Iv·sin² φ = 12.437·cos² 60° + 4.1912·sin² 60° = 6.2527 m⁴",
                                          "Iy = Iu·sin² φ + Iv·cos² φ = 12.437·sin² 60° + 4.1912·cos² 60° = 10.376 m⁴",
                                          "Ixy = (Iv − Iu)·sin φ·cos φ = (4.1912 − 12.437)·sin 60°·cos 60° = −3.5707 m⁴",
                                          "A = {π·r²}{4} = {π·2²}{4} = 3.1416 m²",
                                          "x = xM − {4·r}{3·π} = 3 − {4·2}{3·π} = 2.1512 m",
                                          "y = yM + {4·r}{3·π} = 5 + {4·2}{3·π} = 5.8488 m",
                                          "Ix = Iy = ({π}{16} − {4}{9·π})·r⁴ = 0.054878·2⁴ = 0.87806 m⁴",
                                          "Ixy = ({4}{9·π} − {1}{8})·r⁴ = 0.016471·2⁴ = 0.26354 m⁴",
                                          "A = {|Δx12·Δy13 − Δy12·Δx13|}{2} = {|(−1)·(−2) − (−3)·3|}{2} = 5.5 m²",
                                          "x = {x1 + x2 + x3}{3} = {1 + 0 + 4}{3} = 1.6667 m",
                                          "y = {y1 + y2 + y3}{3} = {3 + 0 + 1}{3} = 1.3333 m",
                                          "Ix = {A}{36}·Σ Δy² = {5.5}{36}·((−3)² + 1² + 2²) = 2.1389 m⁴",
                                          "Iy = {A}{36}·Σ Δx² = {5.5}{36}·((−1)² + 4² + (−3)²) = 3.9722 m⁴",
                                          "Ixy = {A}{36}·Σ Δx·Δy = {5.5}{36}·((−1)·(−3) + 4·1 + (−3)·2) = 0.15278 m⁴",
                                          "xS = {Σ(A·x)}{ΣA} = {79.183}{38.35} = 2.0648 m",
                                          "yS = {Σ(A·y)}{ΣA} = {83.502}{38.35} = 2.1774 m",
                                          "dx = x − xS",
                                          "dy = y − yS",
                                          "Ix = ΣIx + Σ(A·dy²) = 29.247 + 61.946 = 91.193 m⁴",
                                          "Iy = ΣIy + Σ(A·dx²) = 36.703 + 17.945 = 54.648 m⁴",
                                          "Ixy = ΣIxy + Σ(A·dx·dy) = −0.21732 + 22.574 = 22.357 m⁴",
                                          "I1,2 = {Ix + Iy}{2} ± {1}{2}·√((Ix − Iy)² + 4·Ixy²)",
                                          " = {91.193 + 54.648}{2} ± {1}{2}·√((91.193 − 54.648)² + 4·22.357²)",
                                          "I1 = 101.79 m⁴",
                                          "I2 = 44.046 m⁴",
                                          "tan 2α = −{2·Ixy}{Ix − Iy} = −{2·22.357}{91.193 − 54.648}"}));

    // only the upper half is drawn
    const section symmetric{{rect(1, 2, 2, 1), rect(0, 0, 1, 2)}, true, false};
    QCOMPARE(equations(symmetric).last(7), QStringList({"xS = {Σ(n·A·x)}{Σ(n·A)} = {10}{8} = 1.25 m",
                                                        "yS = 0 because of the symmetry",
                                                        "dx = x − xS",
                                                        "dy = y − yS",
                                                        "Ix = Σ(n·Ix) + Σ(n·A·dy²) = 1.6667 + 29 = 30.667 m⁴",
                                                        "Iy = Σ(n·Iy) + Σ(n·A·dx²) = 1.6667 + 4.5 = 6.1667 m⁴",
                                                        "Ixy = 0 because of the symmetry"}));
}

QTEST_GUILESS_MAIN(tst_section)
#include "tst_section.moc"
