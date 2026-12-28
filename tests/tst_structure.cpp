// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests of the solver Solver.
 *
 * The expected values are closed-form solutions of beam theory. Every
 * structure is described in its own coordinate system (x along the beam, z
 * down) and is solved in several orientations, so the transformations between
 * beam, node and global system are tested as well.
 *
 * Signs: N > 0 is tension, M > 0 is tension at the bottom, a node turns and a
 * moment acts with phi = -dw/dx. Reactions act on the structure.
 */

#include <QtTest>
#include <QSettings>
#include <QTemporaryDir>
#include <QUndoStack>

#include <cmath>
#include <cstdio>

#include "document.h"
#include "loadvalue.h"
#include "matrix.h"
#include "undocommandmaker.h"
#include "unitsettings.h"
#include "solver.h"
#include "structure.h"
#include "xmlreader.h"
#include "xmlwriter.h"

static const double E = 2.1e11, A = 5e-3, I = 8e-5, aT = 1.2e-5, rho = 7850;
static const double EA = E * A, EI = E * I;

static const double l = 5;   // m
static const double q = 4e3; // N/m
static const double P = 7e3; // N
static const double M = 3e3; // Nm
static const double dT = 30; // K
static const double gT = 15; // K/m

// a deviation of 1e-8 of these is accepted
static const double LENGTH = 1e-3;
static const double FORCE = 1e4;

#define NEAR(actual, expected, scale)                                                                                \
    do                                                                                                               \
    {                                                                                                                \
        const double a_ = (actual), e_ = (expected);                                                                 \
        QVERIFY2(std::fabs(a_ - e_) <= 1e-8 * (scale),                                                               \
                 qPrintable(QString("%1 is %2, expected %3").arg(#actual).arg(a_, 0, 'g', 12).arg(e_, 0, 'g', 12))); \
    } while(0)

struct vec
{
    vec(double x_ = 0, double z_ = 0, double phi_ = 0) :
        x(x_), z(z_), phi(phi_) {}
    double x, z, phi;

    // to a system that is turned by angle and back
    vec to(double angle) const { return vec(cos(angle) * x + sin(angle) * z, -sin(angle) * x + cos(angle) * z, phi); }
    vec from(double angle) const { return to(-angle); }
    vec operator+(const vec &v) const { return vec(x + v.x, z + v.z, phi + v.phi); }
    vec operator-(const vec &v) const { return vec(x - v.x, z - v.z, phi - v.phi); }
};

// N, Q, M, u, w and phi along a beam
static QVector<double> functions(const BeamResult &b, double length)
{
    QVector<double> r;
    for(int k = 0; k <= 4; k++)
    {
        const double x = length * k / 4;
        r << b.N(x) / FORCE << b.Q(x) / FORCE << b.M(x) / FORCE
          << b.u(x) / LENGTH << b.w(x) / LENGTH << b.phi(x) / LENGTH;
    }
    return r;
}

/* A structure in its own coordinate system, turned by rot as a whole. */
class structure
{
public:
    explicit structure(double rot_ = 0) :
        commander(&tw, &stack), rot(rot_)
    {
        QObject::connect(&tw, &Structure::beginS, &stack, &QUndoStack::beginMacro);
        QObject::connect(&tw, &Structure::endS, &stack, &QUndoStack::endMacro);
    }

    int node(double x, double z)
    {
        const vec p = vec(x, z).from(rot);
        return tw.addNode(Node(p.x, p.z));
    }
    void support(int n, Support b, double angle = 0)
    {
        b.setAngle(angle + rot);
        tw.setSupport(n, b);
    }
    void support(int n, bool x, bool z, bool phi, double angle = 0)
    {
        Support b;
        b.setX(x);
        b.setZ(z);
        b.setPhi(phi);
        support(n, b, angle);
    }
    void clamp(int n, double angle = 0) { support(n, true, true, true, angle); }

    // joint: position 0..5 (-1 for none), c: its spring
    int beam(int from, int to, int joint = -1, double c = 0)
    {
        Beam b(&tw, from, to, LIB.IndexFromMaterialByName("steel"), LIB.IndexFromCrossSectionByName("profile"));
        if(joint >= 0 && c == 0)
            b.setJoint(joint, true);
        else if(joint >= 0)
            b.setSpring(joint, c);
        return tw.addBeam(b);
    }

    void load(Load::form typ, int at, vec p, int set = -1)
    {
        // double loads and temperatures belong to the beam, all others to the global system
        if(typ == Load::nodeLoad ||
           typ == Load::forcedDisplacement ||
           typ == Load::uniformlyDistibutedLoad ||
           typ == Load::increasingLinearLoad ||
           typ == Load::decreasingLinearLoad)
            p = p.from(rot);
        tw.addLoad(Load(typ, at, p.x, p.z, p.phi, set));
    }

    bool solve()
    {
        Solver *w = new Solver(&tw); // deleted by writeBack() or with tw
        w->run();
        w->writeBack();
        return tw.isCalculated();
    }

    // of the first active combination
    const NodeResult &nodeResult(int n) const { return tw.activeResults().first()->nodes.at(n); }
    const BeamResult &beamResult(int n) const { return tw.activeResults().first()->beams.at(n); }
    vec displacement(int n) const { return vec(nodeResult(n).u, nodeResult(n).w, nodeResult(n).phi).to(rot); }
    vec reaction(int n) const { return vec(nodeResult(n).ax, nodeResult(n).az, nodeResult(n).am).to(rot); }
    QVector<double> functions(int beam) const { return ::functions(beamResult(beam), tw.beam(beam).l()); }

    // all of them
    QVector<double> results() const
    {
        QVector<double> r;
        for(int i = 0; i < tw.node_n(); i++)
        {
            const vec d = displacement(i);
            r << d.x / LENGTH << d.z / LENGTH << d.phi / LENGTH;
            if(tw.node(i).hasSupport())
            {
                const vec a = reaction(i);
                r << a.x / FORCE << a.z / FORCE << a.phi / FORCE;
            }
        }
        for(int i = 0; i < tw.beam_n(); i++)
            r << functions(i);
        return r;
    }

    Structure tw;
    QUndoStack stack;
    UndoCommander commander;
    const double rot;
};

static double difference(const QVector<double> &a, const QVector<double> &b)
{
    if(a.size() != b.size())
        return INFINITY;
    double d = 0;
    for(int i = 0; i < a.size(); i++)
    {
        if(!(std::fabs(a.at(i) - b.at(i)) <= d)) // also true for nan
            d = std::fabs(a.at(i) - b.at(i));
        if(std::isnan(d))
            return d;
    }
    return d;
}

static QByteArray save(const Structure &tw)
{
    QByteArray data;
    XmlWriter(&data).writeTw(tw);
    return data;
}

static bool open(Structure *tw, QByteArray data)
{
    QBuffer file(&data);
    file.open(QIODevice::ReadOnly);
    return XmlReader(tw).read(&file);
}

static void addSets(structure &s);
static Combination combination(const QString &name, double f0, double f1, double f2);

static const double rotations[] = {0, 0.5, M_PI / 2, 2.5, -1.1};

class tst_structure : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase();

    // matrix.h
    void solveSwapsRows();
    void solveSeveralRightSides();
    void solveRejectsSingularMatrix();

    // one beam
    void cantilever_data();
    void cantilever();
    void clampedBeam_data();
    void clampedBeam();
    void joint_data();
    void joint();
    void jointSpring_data();
    void jointSpring();
    void doubleLoad_data();
    void doubleLoad();
    void doubleLoadWithoutJoint();
    void jointsAndSupports_data();
    void jointsAndSupports();
    void supportSprings_data();
    void supportSprings();
    void inclinedRoller_data();
    void inclinedRoller();
    void settlement_data();
    void settlement();
    void forcedDisplacementAsLoad();
    void largestForce();
    void largestMoment();
    void largestMomentInside_data();
    void largestMomentInside();

    // a structure with everything in it
    void equilibrium_data();
    void equilibrium();
    void materials();
    void rotatedStructure_data();
    void rotatedStructure();
    void reciprocity();

    // load combinations
    void withoutCombinationsAllLoadsAct();
    void combinationsAreSuperpositions();
    void loadsWithoutSetAreIgnored();
    void setTwiceInCombination();
    void emptyCombination();
    void gravity();
    void severalActiveCombinations();
    void steps();
    void springMatrix();
    void activeCombinationsFollowTheList();

    // editing
    void undoOfRemovedNode();
    void undoSteps();
    void pasteSupportOnSupport();
    void pasteOnNodeAtZero();
    void splitBeams();
    void loadShapes();
    void typeOfLoad();
    void hingeForDoubleLoad();
    void supportForDisplacement();
    void nearestBeam();
    void crossingBeams();
    void nearestLoad();
    void removeWhileDrawing();
    void undoWhileDrawing();

    // library and files
    void loadWithoutLoadSet();
    void editLibrary();
    void openWithOtherLibrary();
    void openWithoutDensity();
    void openOldDoubleLoad();
    void openGivesTheSameNumbers();
    void copySelection();
    void deleteSelection();
    void undoKeepsSelection();
    void savedFileIsUnchanged();
    void units();

    // running
    void mechanism();
    void turnedMechanisms_data();
    void turnedMechanisms();
    void almostMechanisms_data();
    void almostMechanisms();
    void examples_data();
    void examples();
    void damagedFiles_data();
    void damagedFiles();
    void unknownMaterial();
    void oldNames();
    void beamWithoutLength();
    void runsAsThread();
    void replacedCalculationIsIgnored();
    void closedWhileCalculating();
    void newCalculationStopsTheOldOne();
    void needsCalculationAfterAChange();

private:
    static void compareJointsAndSupports(Load::form typ, vec load, int joints, double c);
    static void everyLoad(structure &s, int set0, int set1, int set2, int only = -1);
    static void frame(structure &s);
    static void checkResults(const Structure &tw);
};

void tst_structure::initTestCase()
{
    // a saved library with more crossSections than materials
    QSettings settings("clazzes.org", "Colin");
    settings.setValue("lib/matCount", 1);
    settings.setValue("lib/mat0_name", "steel");
    settings.setValue("lib/mat0_E", E);
    settings.setValue("lib/mat0_alphaT", aT);
    settings.setValue("lib/mat0_rho", rho);
    settings.setValue("lib/profileCount", 2);
    settings.setValue("lib/profile0_name", "other");
    settings.setValue("lib/profile1_name", "profile");
    settings.setValue("lib/profile1_A", A);
    settings.setValue("lib/profile1_I", I);
    settings.setValue("lib/profile1_h", 0.2);

    QCOMPARE(LIB.material_n(), 1);
    QCOMPARE(LIB.crossSection_n(), 2);
    QCOMPARE(LIB.material(LIB.IndexFromMaterialByName("steel")).E(), E);
    QCOMPARE(LIB.crossSection(LIB.IndexFromCrossSectionByName("profile")).I(), I);

    LIB.addMaterial(Material(1.1e10, 5e-6, 500, "timber"));
    LIB.addMaterial(Material(3.1e10, 1e-5, 2500, "concrete"));
    LIB.addCrossSection(CrossSection(8e-2, 1.07e-3, 0.4, "20/40"));
    LIB.addCrossSection(CrossSection(0.12, 9e-4, 0.3, "30/40"));
}

/**************
 *   matrix   *
 **************/

static void fill(quadmatrix<double> &m, const double *values)
{
    for(int i = 0; i < m.fullSize(); i++)
        for(int j = 0; j < m.fullSize(); j++)
            m[i][j] = values[i * m.fullSize() + j];
}

void tst_structure::solveSwapsRows()
{
    // the first pivot is 0
    const double values[] = {0, 2, 1,
                             1, 0, 3,
                             4, 1, 0};
    quadmatrix<double> a(3);
    fill(a, values);
    std::vector<std::vector<double>> b = {{7, 10, 6}}, x; // x = 1, 2, 3
    QVERIFY(solve(a, b, x, 1e-10));
    QCOMPARE(int(x[0].size()), 3);
    for(int i = 0; i < 3; i++)
        NEAR(x[0][i], i + 1, 1e-4);
}

void tst_structure::solveSeveralRightSides()
{
    const double values[] = {1, 2, 0,
                             5, 1, 2,
                             0, 3, 4};
    quadmatrix<double> a(3);
    fill(a, values);
    std::vector<std::vector<double>> b(4, std::vector<double>(3)), x;
    for(int c = 0; c < 4; c++)
        for(int i = 0; i < 3; i++)
            for(int j = 0; j < 3; j++)
                b[c][i] += a[i][j] * (c == 3 ? 0 : (j + 1) * (c + 1) - c * c);
    QVERIFY(solve(a, b, x, 1e-10));
    for(int c = 0; c < 4; c++)
        for(int j = 0; j < 3; j++)
            NEAR(x[c][j], (c == 3 ? 0 : (j + 1) * (c + 1) - c * c), 1e-4);
}

void tst_structure::solveRejectsSingularMatrix()
{
    const double values[] = {1, 2, 3,
                             2, 4, 6,
                             1, 0, 1};
    quadmatrix<double> a(3);
    fill(a, values);
    std::vector<std::vector<double>> b(1, std::vector<double>(3)), x;
    QVERIFY(!solve(a, b, x, 1e-10));
}

/****************
 *   one beam   *
 ****************/

Q_DECLARE_METATYPE(vec)

static void addRotations(const char *name, const QList<QVariant> &values)
{
    for(unsigned i = 0; i < sizeof(rotations) / sizeof(rotations[0]); i++)
    {
        QTestData &row = QTest::newRow(qPrintable(QString("%1, turned by %2").arg(name).arg(rotations[i])));
        row << rotations[i];
        foreach(const QVariant &v, values)
        {
            if(v.userType() == qMetaTypeId<vec>())
                row << v.value<vec>();
            else if(v.userType() == QMetaType::Int)
                row << v.toInt();
            else
                row << v.toDouble();
        }
    }
}
#define V(x, z, phi) QVariant::fromValue(vec(x, z, phi))

void tst_structure::cantilever_data()
{
    QTest::addColumn<double>("rot");
    QTest::addColumn<int>("typ");
    QTest::addColumn<vec>("load");
    QTest::addColumn<vec>("tip"); // displacement of the free end
    QTest::addColumn<vec>("reaction");

    addRotations("uniform, along the beam", QList<QVariant>() << int(Load::uniformlyDistibutedLoad)
                                                              << V(q, 0, 0) << V(q * l * l / 2 / EA, 0, 0) << V(-q * l, 0, 0));
    addRotations("uniform, across", QList<QVariant>() << int(Load::uniformlyDistibutedLoad)
                                                      << V(0, q, 0) << V(0, q * pow(l, 4) / 8 / EI, -q * pow(l, 3) / 6 / EI) << V(0, -q * l, q * l * l / 2));
    addRotations("increasing, along the beam", QList<QVariant>() << int(Load::increasingLinearLoad)
                                                                 << V(q, 0, 0) << V(q * l * l / 3 / EA, 0, 0) << V(-q * l / 2, 0, 0));
    addRotations("increasing, across", QList<QVariant>() << int(Load::increasingLinearLoad)
                                                         << V(0, q, 0) << V(0, 11 * q * pow(l, 4) / 120 / EI, -q * pow(l, 3) / 8 / EI) << V(0, -q * l / 2, q * l * l / 3));
    addRotations("decreasing, along the beam", QList<QVariant>() << int(Load::decreasingLinearLoad)
                                                                 << V(q, 0, 0) << V(q * l * l / 6 / EA, 0, 0) << V(-q * l / 2, 0, 0));
    addRotations("decreasing, across", QList<QVariant>() << int(Load::decreasingLinearLoad)
                                                         << V(0, q, 0) << V(0, q * pow(l, 4) / 30 / EI, -q * pow(l, 3) / 24 / EI) << V(0, -q * l / 2, q * l * l / 6));
    addRotations("force at the end, along the beam", QList<QVariant>() << int(Load::nodeLoad)
                                                                       << V(P, 0, 0) << V(P * l / EA, 0, 0) << V(-P, 0, 0));
    addRotations("force at the end, across", QList<QVariant>() << int(Load::nodeLoad)
                                                               << V(0, P, 0) << V(0, P * pow(l, 3) / 3 / EI, -P * l * l / 2 / EI) << V(0, -P, P * l));
    addRotations("moment at the end", QList<QVariant>() << int(Load::moment)
                                                        << V(0, 0, M) << V(0, -M * l * l / 2 / EI, M * l / EI) << V(0, 0, -M));
    addRotations("temperature", QList<QVariant>() << int(Load::tempChange)
                                                  << V(dT, 0, 0) << V(aT * dT * l, 0, 0) << V(0, 0, 0));
    addRotations("temperature gradient", QList<QVariant>() << int(Load::tempDiffrence)
                                                           << V(0, gT, 0) << V(0, -aT * gT * l * l / 2, aT * gT * l) << V(0, 0, 0));
}

void tst_structure::cantilever()
{
    QFETCH(double, rot);
    QFETCH(int, typ);
    QFETCH(vec, load);
    QFETCH(vec, tip);
    QFETCH(vec, reaction);

    for(int reversed = 0; reversed < 2; reversed++)
    {
        // reversed: the same structure, but the beam starts at the free end
        structure s(rot);
        const int a = s.node(0, 0), b = s.node(l, 0);
        s.clamp(a, 0.7 * rot); // the angle of a clamped support doesn't matter
        const int n = reversed ? s.beam(b, a) : s.beam(a, b);

        Load::form form = Load::form(typ);
        vec p(load);
        if(reversed && form == Load::increasingLinearLoad)
            form = Load::decreasingLinearLoad;
        else if(reversed && form == Load::decreasingLinearLoad)
            form = Load::increasingLinearLoad;
        else if(reversed && form == Load::tempDiffrence)
            p.z = -p.z; // top and bottom of the beam are swapped
        s.load(form, (form == Load::nodeLoad || form == Load::moment) ? b : n, p);
        QVERIFY(s.solve());

        NEAR(s.displacement(a).x, 0, LENGTH);
        NEAR(s.displacement(a).z, 0, LENGTH);
        NEAR(s.displacement(a).phi, 0, LENGTH);
        NEAR(s.displacement(b).x, tip.x, LENGTH);
        NEAR(s.displacement(b).z, tip.z, LENGTH);
        NEAR(s.displacement(b).phi, tip.phi, LENGTH);
        NEAR(s.reaction(a).x, reaction.x, FORCE);
        NEAR(s.reaction(a).z, reaction.z, FORCE);
        NEAR(s.reaction(a).phi, reaction.phi, FORCE);

        // the functions along the beam end in the same values
        const BeamResult &beam = s.beamResult(n);
        const double xa = reversed ? l : 0, xb = reversed ? 0 : l;
        const double sign = reversed ? -1 : 1;
        NEAR(beam.u(xb), sign * tip.x, LENGTH);
        NEAR(beam.w(xb), sign * tip.z, LENGTH);
        NEAR(beam.phi(xb), -tip.phi, LENGTH);
        NEAR(beam.u(xa), 0, LENGTH);
        NEAR(beam.w(xa), 0, LENGTH);
        NEAR(beam.phi(xa), 0, LENGTH);
        NEAR(beam.N(xa), -reaction.x, FORCE);
        NEAR(beam.Q(xa), -reaction.z, FORCE);
        NEAR(beam.M(xa), -sign * reaction.phi, FORCE);
        const bool atEnd = (form == Load::nodeLoad || form == Load::moment);
        NEAR(beam.N(xb), atEnd ? load.x : 0, FORCE);
        NEAR(beam.Q(xb), atEnd ? load.z : 0, FORCE);
        NEAR(beam.M(xb), atEnd ? sign * load.phi : 0, FORCE);
    }
}

void tst_structure::clampedBeam_data()
{
    // both ends clamped: these are the fixed-end forces of make_s0()
    QTest::addColumn<double>("rot");
    QTest::addColumn<int>("typ");
    QTest::addColumn<vec>("load");
    QTest::addColumn<vec>("left"); // N, Q, M
    QTest::addColumn<vec>("right");
    QTest::addColumn<double>("middle"); // w(l/2)

    addRotations("uniform", QList<QVariant>() << int(Load::uniformlyDistibutedLoad) << V(P, q, 0)
                                              << V(P * l / 2, q * l / 2, -q * l * l / 12) << V(-P * l / 2, -q * l / 2, -q * l * l / 12) << q * pow(l, 4) / 384 / EI);
    addRotations("increasing", QList<QVariant>() << int(Load::increasingLinearLoad) << V(P, q, 0)
                                                 << V(P * l / 6, 3 * q * l / 20, -q * l * l / 30) << V(-P * l / 3, -7 * q * l / 20, -q * l * l / 20) << q * pow(l, 4) / 768 / EI);
    addRotations("decreasing", QList<QVariant>() << int(Load::decreasingLinearLoad) << V(P, q, 0)
                                                 << V(P * l / 3, 7 * q * l / 20, -q * l * l / 20) << V(-P * l / 6, -3 * q * l / 20, -q * l * l / 30) << q * pow(l, 4) / 768 / EI);
    addRotations("temperature", QList<QVariant>() << int(Load::tempChange) << V(dT, 0, 0)
                                                  << V(-EA * aT * dT, 0, 0) << V(-EA * aT * dT, 0, 0) << 0.);
    addRotations("temperature gradient", QList<QVariant>() << int(Load::tempDiffrence) << V(0, gT, 0)
                                                           << V(0, 0, -EI * aT * gT) << V(0, 0, -EI * aT * gT) << 0.);
}

void tst_structure::clampedBeam()
{
    QFETCH(double, rot);
    QFETCH(int, typ);
    QFETCH(vec, load);
    QFETCH(vec, left);
    QFETCH(vec, right);
    QFETCH(double, middle);

    structure s(rot);
    const int a = s.node(0, 0), b = s.node(l, 0);
    s.clamp(a, 0.3 * rot);
    s.clamp(b, -0.6 * rot);
    s.beam(a, b);
    // two loads of one half each have to add up
    s.load(Load::form(typ), 0, vec(load.x / 2, load.z / 2));
    s.load(Load::form(typ), 0, vec(load.x / 2, load.z / 2));
    QVERIFY(s.solve());
    const BeamResult &beam = s.beamResult(0);

    NEAR(beam.N(0), left.x, FORCE);
    NEAR(beam.Q(0), left.z, FORCE);
    NEAR(beam.M(0), left.phi, FORCE);
    NEAR(beam.N(l), right.x, FORCE);
    NEAR(beam.Q(l), right.z, FORCE);
    NEAR(beam.M(l), right.phi, FORCE);
    NEAR(beam.w(l / 2), middle, LENGTH);
    NEAR(beam.u(l), 0, LENGTH);
    NEAR(beam.w(l), 0, LENGTH);
    NEAR(beam.phi(l), 0, LENGTH);
}

void tst_structure::joint_data()
{
    // both ends clamped, one joint, uniform load P along and q across the beam
    QTest::addColumn<double>("rot");
    QTest::addColumn<int>("joint");
    QTest::addColumn<vec>("left");
    QTest::addColumn<vec>("right");

    const double c = q * l * l / 12;
    addRotations("left, N", QList<QVariant>() << 0 << V(0, q * l / 2, -c) << V(-P * l, -q * l / 2, -c));
    addRotations("left, Q", QList<QVariant>() << 1 << V(P * l / 2, 0, q * l * l / 6) << V(-P * l / 2, -q * l, -q * l * l / 3));
    addRotations("left, M", QList<QVariant>() << 2 << V(P * l / 2, 3 * q * l / 8, 0) << V(-P * l / 2, -5 * q * l / 8, -q * l * l / 8));
    addRotations("right, N", QList<QVariant>() << 3 << V(P * l, q * l / 2, -c) << V(0, -q * l / 2, -c));
    addRotations("right, Q", QList<QVariant>() << 4 << V(P * l / 2, q * l, -q * l * l / 3) << V(-P * l / 2, 0, q * l * l / 6));
    addRotations("right, M", QList<QVariant>() << 5 << V(P * l / 2, 5 * q * l / 8, -q * l * l / 8) << V(-P * l / 2, -3 * q * l / 8, 0));
}

void tst_structure::joint()
{
    QFETCH(double, rot);
    QFETCH(int, joint);
    QFETCH(vec, left);
    QFETCH(vec, right);

    structure s(rot);
    const int a = s.node(0, 0), b = s.node(l, 0);
    s.clamp(a, 0.4 * rot);
    s.clamp(b, -0.2 * rot);
    s.beam(a, b, joint);
    s.load(Load::uniformlyDistibutedLoad, 0, vec(P, q));
    QVERIFY(s.solve());
    const BeamResult &beam = s.beamResult(0);

    NEAR(beam.N(0), left.x, FORCE);
    NEAR(beam.Q(0), left.z, FORCE);
    NEAR(beam.M(0), left.phi, FORCE);
    NEAR(beam.N(l), right.x, FORCE);
    NEAR(beam.Q(l), right.z, FORCE);
    NEAR(beam.M(l), right.phi, FORCE);

    // only the released displacement may differ from the clamped ends
    const double v[6] = {beam.u(0), beam.w(0), beam.phi(0), beam.u(l), beam.w(l), beam.phi(l)};
    for(int j = 0; j < 6; j++)
    {
        if(j == joint)
            QVERIFY(std::fabs(v[j]) > 1e-6);
        else
            NEAR(v[j], 0, LENGTH);
    }
}

void tst_structure::jointSpring_data()
{
    // cantilever with P along, P across and M at the free end: displacement
    // of the free end caused by the spring in the joint
    QTest::addColumn<double>("rot");
    QTest::addColumn<int>("joint");
    QTest::addColumn<double>("c");
    QTest::addColumn<vec>("additional");

    const double c = 3e6;
    const double turn = (M - P * l) / c; // of the spring at the clamped end
    addRotations("left, N", QList<QVariant>() << 0 << c << V(P / c, 0, 0));
    addRotations("left, Q", QList<QVariant>() << 1 << c << V(0, P / c, 0));
    addRotations("left, M", QList<QVariant>() << 2 << c << V(0, -turn * l, turn));
    addRotations("right, N", QList<QVariant>() << 3 << c << V(P / c, 0, 0));
    addRotations("right, Q", QList<QVariant>() << 4 << c << V(0, P / c, 0));
    addRotations("right, M", QList<QVariant>() << 5 << c << V(0, 0, M / c));
}

void tst_structure::jointSpring()
{
    QFETCH(double, rot);
    QFETCH(int, joint);
    QFETCH(double, c);
    QFETCH(vec, additional);

    vec tip[2];
    for(int spring = 0; spring < 2; spring++)
    {
        structure s(rot);
        const int a = s.node(0, 0), b = s.node(l, 0);
        s.clamp(a, 0.5 * rot);
        s.beam(a, b, spring ? joint : -1, c);
        s.load(Load::nodeLoad, b, vec(P, P));
        s.load(Load::moment, b, vec(0, 0, M));
        QVERIFY(s.solve());
        tip[spring] = s.displacement(b);
        NEAR(s.reaction(a).x, -P, FORCE);
        NEAR(s.reaction(a).z, -P, FORCE);
        NEAR(s.reaction(a).phi, P * l - M, FORCE);
    }
    NEAR(tip[1].x - tip[0].x, additional.x, LENGTH);
    NEAR(tip[1].z - tip[0].z, additional.z, LENGTH);
    NEAR(tip[1].phi - tip[0].phi, additional.phi, LENGTH);
}

void tst_structure::doubleLoad_data()
{
    // both ends clamped, a pair of forces in a joint
    QTest::addColumn<double>("rot");
    QTest::addColumn<int>("joint");
    QTest::addColumn<vec>("left");
    QTest::addColumn<vec>("right");

    addRotations("left, N", QList<QVariant>() << 0 << V(P, 0, 0) << V(P, 0, 0));
    addRotations("left, Q", QList<QVariant>() << 1 << V(0, P, -P * l / 2) << V(0, P, P * l / 2));
    addRotations("left, M", QList<QVariant>() << 2 << V(0, -3 * M / 2 / l, M) << V(0, -3 * M / 2 / l, -M / 2));
    addRotations("right, N", QList<QVariant>() << 3 << V(P, 0, 0) << V(P, 0, 0));
    addRotations("right, Q", QList<QVariant>() << 4 << V(0, P, -P * l / 2) << V(0, P, P * l / 2));
    // unlike N and Q, M has the opposite sign at the right end
    addRotations("right, M", QList<QVariant>() << 5 << V(0, -3 * M / 2 / l, M / 2) << V(0, -3 * M / 2 / l, -M));
}

void tst_structure::doubleLoad()
{
    QFETCH(double, rot);
    QFETCH(int, joint);
    QFETCH(vec, left);
    QFETCH(vec, right);

    structure s(rot);
    const int a = s.node(0, 0), b = s.node(l, 0);
    s.clamp(a, 0.4 * rot);
    s.clamp(b, -0.2 * rot);
    s.beam(a, b, joint);
    // the two components without a joint have no effect
    s.load(joint < 3 ? Load::doubleLoadLeft : Load::doubleLoadRight, 0, vec(P, P, M));
    QVERIFY(s.solve());
    const BeamResult &beam = s.beamResult(0);

    NEAR(beam.N(0), left.x, FORCE);
    NEAR(beam.Q(0), left.z, FORCE);
    NEAR(beam.M(0), left.phi, FORCE);
    NEAR(beam.N(l), right.x, FORCE);
    NEAR(beam.Q(l), right.z, FORCE);
    NEAR(beam.M(l), right.phi, FORCE);
    NEAR(s.reaction(a).x + s.reaction(b).x, 0, FORCE);
    NEAR(s.reaction(a).z + s.reaction(b).z, 0, FORCE);
}

void tst_structure::doubleLoadWithoutJoint()
{
    structure s(0.5);
    const int a = s.node(0, 0), b = s.node(l, 0);
    s.clamp(a);
    s.beam(a, b);
    s.load(Load::doubleLoadLeft, 0, vec(P, P, M));
    s.load(Load::doubleLoadRight, 0, vec(P, P, M));
    QVERIFY(s.solve());
    QVERIFY(difference(s.results(), QVector<double>(s.results().size(), 0)) < 1e-8);
}

void tst_structure::jointsAndSupports_data()
{
    // everything that can act on a beam, see make_s0() and make_loads()
    QTest::addColumn<int>("typ");
    QTest::addColumn<vec>("load");

    QTest::newRow("uniform") << int(Load::uniformlyDistibutedLoad) << vec(P, q);
    QTest::newRow("increasing") << int(Load::increasingLinearLoad) << vec(P, q);
    QTest::newRow("decreasing") << int(Load::decreasingLinearLoad) << vec(P, q);
    QTest::newRow("temperature") << int(Load::tempChange) << vec(dT, 0);
    QTest::newRow("temperature gradient") << int(Load::tempDiffrence) << vec(0, gT);
    QTest::newRow("double load, left") << int(Load::doubleLoadLeft) << vec(P, P, M);
    QTest::newRow("double load, right") << int(Load::doubleLoadRight) << vec(P, P, M);
}

void tst_structure::jointsAndSupports()
{
    QFETCH(int, typ);
    QFETCH(vec, load);

    for(int joints = 0; joints < 64; joints++) // bit 0..5: a joint at position 0..5
    {
        for(const double c : {0., 3e6})
        {
            compareJointsAndSupports(Load::form(typ), load, joints, c);
            QVERIFY2(!QTest::currentTestFailed(),
                     qPrintable(QString("joints Mr Qr Nr Ml Ql Nl: %1, springs: %2").arg(joints, 6, 2, QChar('0')).arg(c)));
        }
    }
}

void tst_structure::compareJointsAndSupports(Load::form typ, vec load, int joints, double c)
{
    // A joint between the beam and a clamped node does the same as a support
    // that does not hold the beam in the direction of the joint. A double load
    // in the joint is then a load at the node, only one of its two forces acts
    // on the beam.
    structure withJoints(0.5), withSupports(0.5);
    for(structure *s : {&withJoints, &withSupports})
    {
        const int a = s->node(0, 0), b = s->node(l, 0);
        s->beam(a, b);
        s->load(typ, 0, load);
    }
    Support support[2];
    const double pair[6] = {-load.x, -load.z, -load.phi, load.x, load.z, -load.phi};
    double force[6] = {0, 0, 0, 0, 0, 0}; // of the double load on the ends of the beam
    bool free[6];
    for(int j = 0; j < 6; j++)
    {
        const bool joint = joints & (1 << j);
        free[j] = joint && c == 0;
        if(joint)
        {
            withJoints.tw.setSpring(0, j, c);
            support[j / 3].setC(j % 3, c);
            if(typ == (j < 3 ? Load::doubleLoadLeft : Load::doubleLoadRight))
                force[j] = pair[j];
        }
        else
            support[j / 3].setFixed(j % 3, true);
    }
    for(int n = 0; n < 2; n++)
    {
        withJoints.clamp(n, 0.2); // the angle of a clamped support doesn't matter
        withSupports.support(n, support[n]);
        withSupports.load(Load::nodeLoad, n, vec(force[3 * n], force[3 * n + 1]));
        withSupports.load(Load::moment, n, vec(0, 0, force[3 * n + 2]));
    }

    // a beam that can move without a force is rejected
    const bool mechanism = (free[0] && free[3]) || (free[1] && free[4]) || free[1] + free[2] + free[4] + free[5] > 2;
    QCOMPARE(withJoints.solve(), !mechanism);
    QCOMPARE(withSupports.solve(), !mechanism);
    if(mechanism)
        return;

    const BeamResult &b = withJoints.beamResult(0);
    QVERIFY(difference(withJoints.functions(0), withSupports.functions(0)) < 1e-8);

    // Both could be wrong in the same way. The results are the exact solution if
    // they fulfil the conditions at the ends ...
    const vec left = withJoints.reaction(0), right = withJoints.reaction(1);
    const double reaction[6] = {left.x, left.z, left.phi, right.x, right.z, right.phi};
    const double s[6] = {-b.N(0), -b.Q(0), -b.M(0), b.N(l), b.Q(l), b.M(l)};
    const double v[6] = {b.u(0), b.w(0), -b.phi(0), b.u(l), b.w(l), -b.phi(l)};
    for(int j = 0; j < 6; j++)
    {
        NEAR(s[j], reaction[j], FORCE);
        if(joints & (1 << j))
            NEAR(s[j], force[j] - c * v[j], FORCE);
        else
            NEAR(v[j], 0, LENGTH);
    }
    // ... and the differential equations of the beam
    const double eps = typ == Load::tempChange ? aT * load.x : 0;
    const double kappa = typ == Load::tempDiffrence ? aT * load.z : 0;
    const Load shape(typ, 0, 0, 0, 0);
    for(const double x : {0., l / 2, l})
    {
        NEAR((b.N / DiffOp::dx)(x), -load.x * shape.p(x / l), FORCE);
        NEAR((b.Q / DiffOp::dx)(x), -load.z * shape.p(x / l), FORCE);
        NEAR((b.M / DiffOp::dx)(x), b.Q(x), FORCE);
        NEAR((b.u / DiffOp::dx)(x), b.N(x) / EA + eps, LENGTH);
        NEAR((b.phi / DiffOp::dx)(x), -b.M(x) / EI - kappa, LENGTH);
        NEAR((b.w / DiffOp::dx)(x), b.phi(x), LENGTH);
    }
}

void tst_structure::supportSprings_data()
{
    QTest::addColumn<double>("rot");
    addRotations("springs", QList<QVariant>());
}

void tst_structure::supportSprings()
{
    // cantilever on three springs, the two linear ones are inclined
    QFETCH(double, rot);
    const double angle = 0.4, cx = 2e6, cz = 5e6, cphi = 3e6;

    vec tip[2];
    for(int spring = 0; spring < 2; spring++)
    {
        structure s(rot);
        const int a = s.node(0, 0), b = s.node(l, 0);
        Support springs;
        springs.setCx(cx);
        springs.setCz(cz);
        springs.setCphi(cphi);
        if(spring)
            s.support(a, springs, angle);
        else
            s.clamp(a);
        s.beam(a, b);
        s.load(Load::nodeLoad, b, vec(P, 2 * P));
        QVERIFY(s.solve());
        tip[spring] = s.displacement(b);

        NEAR(s.reaction(a).x, -P, FORCE);
        NEAR(s.reaction(a).z, -2 * P, FORCE);
        NEAR(s.reaction(a).phi, 2 * P * l, FORCE);
        if(!spring)
            continue;

        vec d = vec(P, 2 * P).to(angle);
        d = vec(d.x / cx, d.z / cz).from(angle);
        const double phi = -2 * P * l / cphi;
        NEAR(s.displacement(a).x, d.x, LENGTH);
        NEAR(s.displacement(a).z, d.z, LENGTH);
        NEAR(s.displacement(a).phi, phi, LENGTH);
        NEAR(tip[1].x - tip[0].x, d.x, LENGTH);
        NEAR(tip[1].z - tip[0].z, d.z - phi * l, LENGTH);
        NEAR(tip[1].phi - tip[0].phi, phi, LENGTH);
    }
}

void tst_structure::inclinedRoller_data()
{
    QTest::addColumn<double>("rot");
    addRotations("roller", QList<QVariant>());
}

void tst_structure::inclinedRoller()
{
    // simple beam, the right support slides on an inclined plane
    QFETCH(double, rot);
    const double angle = 0.35;

    structure s(rot);
    const int a = s.node(0, 0), b = s.node(l, 0);
    s.support(a, true, true, false, -0.8);
    s.support(b, false, true, false, angle);
    s.beam(a, b);
    s.load(Load::uniformlyDistibutedLoad, 0, vec(0, q));
    QVERIFY(s.solve());
    const BeamResult &beam = s.beamResult(0);

    const double H = q * l / 2 * tan(angle);
    NEAR(s.reaction(a).x, -H, FORCE);
    NEAR(s.reaction(a).z, -q * l / 2, FORCE);
    NEAR(s.reaction(a).phi, 0, FORCE);
    NEAR(s.reaction(b).x, H, FORCE);
    NEAR(s.reaction(b).z, -q * l / 2, FORCE);
    NEAR(s.displacement(b).x, H * l / EA, LENGTH);
    NEAR(s.displacement(b).z, H * l / EA * tan(angle), LENGTH);
    NEAR(beam.N(l / 2), H, FORCE);
    NEAR(beam.M(l / 2), q * l * l / 8, FORCE);
    // deflection below the line between the two ends
    NEAR(beam.w(l / 2) - beam.w(l) / 2, 5 * q * pow(l, 4) / 384 / EI, LENGTH);
}

void tst_structure::settlement_data()
{
    // a clamped beam, its right end moves
    QTest::addColumn<double>("rot");
    QTest::addColumn<vec>("forced");
    QTest::addColumn<vec>("reaction");

    const double d = LENGTH;
    addRotations("x", QList<QVariant>() << V(d, 0, 0) << V(EA * d / l, 0, 0));
    addRotations("z", QList<QVariant>() << V(0, d, 0) << V(0, 12 * EI * d / l / l / l, 6 * EI * d / l / l));
    addRotations("phi", QList<QVariant>() << V(0, 0, d) << V(0, 6 * EI * d / l / l, 4 * EI * d / l));
}

void tst_structure::settlement()
{
    QFETCH(double, rot);
    QFETCH(vec, forced);
    QFETCH(vec, reaction);

    structure s(rot);
    const int a = s.node(0, 0), b = s.node(l, 0);
    s.clamp(a);
    s.clamp(b, 0.3);
    s.beam(a, b);
    s.load(Load::forcedDisplacement, b, vec(forced.x, forced.z));
    s.load(Load::forcedRotation, b, vec(0, 0, forced.phi));
    QVERIFY(s.solve());

    NEAR(s.displacement(b).x, forced.x, LENGTH);
    NEAR(s.displacement(b).z, forced.z, LENGTH);
    NEAR(s.displacement(b).phi, forced.phi, LENGTH);
    NEAR(s.beamResult(0).u(l), forced.x, LENGTH);
    NEAR(s.beamResult(0).w(l), forced.z, LENGTH);
    NEAR(s.reaction(b).x, reaction.x, FORCE);
    NEAR(s.reaction(b).z, reaction.z, FORCE);
    NEAR(s.reaction(b).phi, reaction.phi, FORCE);
    NEAR(s.reaction(a).x, -reaction.x, FORCE);
    NEAR(s.reaction(a).z, -reaction.z, FORCE);
}

void tst_structure::forcedDisplacementAsLoad()
{
    // a support that moves does the same as its reaction without the support
    for(const double rot : rotations)
    {
        for(int locked = 1; locked < 8; locked++) // the other directions have springs
        {
            structure s(rot);
            frame(s);
            const int n = s.node(20, 3);
            s.beam(2, n);
            Support b;
            for(int i = 0; i < 3; i++)
            {
                if(locked & (1 << i))
                    b.setFixed(i, true);
                else
                    b.setC(i, 3e6);
            }
            s.support(n, b, 0.7);
            addSets(s);
            everyLoad(s, 0, 0, 0);
            s.load(Load::forcedDisplacement, n, vec(3 * LENGTH, -2 * LENGTH), 1);
            s.load(Load::forcedRotation, n, vec(0, 0, LENGTH), 1);
            s.tw.addCombination(combination("moved", 1.5, 2, 0));
            s.tw.addCombination(combination("held", 1.5, 0, 0));
            QVERIFY(s.solve());

            s.tw.setActiveCombination(0);
            const vec d = s.displacement(n), A = s.reaction(n);
            const vec moved = d.to(0.7), forced = vec(6 * LENGTH, -4 * LENGTH, 2 * LENGTH).to(0.7);
            if(locked & 1)
                NEAR(moved.x, forced.x, LENGTH);
            if(locked & 2)
                NEAR(moved.z, forced.z, LENGTH);
            if(locked & 4)
                NEAR(moved.phi, forced.phi, LENGTH);
            QVector<double> beams;
            for(int i = 0; i < s.tw.beam_n(); i++)
                beams << s.functions(i);

            // K * u = p + r, the displacements of the supports are in u
            const Steps &steps = s.tw.steps();
            const Result &res = *s.tw.activeResults().at(0);
            for(int i = 0; i < int(steps.dofs.size()); i++)
            {
                double sum = 0;
                for(int j = 0; j < int(steps.dofs.size()); j++)
                    sum += steps.K[i].value(j) * res.u[j];
                NEAR(sum, res.p[i] + res.r[i], FORCE);
            }

            // the support still holds without the displacement
            s.tw.setActiveCombination(1);
            if(locked == 7)
                NEAR(std::hypot(s.displacement(n).x, s.displacement(n).z), 0, LENGTH);

            s.tw.setActiveCombination(0);
            s.tw.setSupport(n, Support());
            QCOMPARE(s.tw.load(s.tw.load_n() - 1).isDisplacement(), false);
            s.load(Load::nodeLoad, n, vec(A.x / 2, A.z / 2), 1);
            s.load(Load::moment, n, vec(0, 0, A.phi / 2), 1);
            QVERIFY(s.solve());
            s.tw.setActiveCombination(0);
            QVector<double> withLoad;
            for(int i = 0; i < s.tw.beam_n(); i++)
                withLoad << s.functions(i);
            QVERIFY2(difference(beams, withLoad) < 1e-6, qPrintable(QString("rot %1, locked %2: %3").arg(rot).arg(locked).arg(difference(beams, withLoad))));
        }
    }
}

void tst_structure::largestForce()
{
    // two spans, the support in the middle carries more than one beam
    structure s;
    for(int i = 0; i < 3; i++)
        s.support(s.node(i * l, 0), i == 0, true, false);
    for(int i = 0; i < 2; i++)
        s.load(Load::uniformlyDistibutedLoad, s.beam(i, i + 1), vec(0, q));
    QVERIFY(s.solve());
    NEAR(s.reaction(1).z, -1.25 * q * l, FORCE);
    NEAR(s.tw.pMax(), 1.25 * q * l, FORCE);
    QCOMPARE(s.tw.lineLoadMax(), q);
}

void tst_structure::largestMoment()
{
    // the parabola of the moment has its vertex far away from the beam
    const double small = 1; // N/m
    structure s;
    s.clamp(s.node(0, 0));
    s.node(l, 0);
    s.load(Load::uniformlyDistibutedLoad, s.beam(0, 1), vec(0, small));
    s.load(Load::nodeLoad, 1, vec(0, P));
    QVERIFY(s.solve());
    NEAR(s.tw.mMax(), P * l + small * l * l / 2, FORCE);
}

void tst_structure::largestMomentInside_data()
{
    QTest::addColumn<double>("rot");
    QTest::addColumn<bool>("reversed");
    for(int i = 0; i < 24; i++)
        for(bool reversed : {false, true})
            QTest::newRow(qPrintable(QString("turned by %1 degrees%2").arg(15 * i).arg(reversed ? ", drawn from right to left" : "")))
                << i * M_PI / 12 << reversed;
}

void tst_structure::largestMomentInside()
{
    QFETCH(double, rot);
    QFETCH(bool, reversed);
    const auto largest = [&](const QList<Load::form> &typs, const vec &load, bool uniform)
    {
        structure s(rot);
        s.support(s.node(0, 0), true, true, false);
        s.support(s.node(l, 0), false, true, false);
        s.beam(reversed, !reversed);
        for(const Load::form &typ : typs)
            s.load(typ, 0, load);
        if(uniform)
            s.load(Load::uniformlyDistibutedLoad, 0, vec(0, q));
        return s.solve() ? s.tw.mMax() : NAN;
    };
    const Load::form more = Load::increasingLinearLoad, less = Load::decreasingLinearLoad;
    for(const Load::form &typ : {more, less})
    {
        // the load along the beam only adds a rounding error to the moment
        NEAR(largest({typ}, vec(q, 0), true), q * l * l / 8, FORCE);
        NEAR(largest({typ}, vec(0, q), false), q * l * l / 9 / sqrt(3), FORCE);
        NEAR(largest({typ}, vec(0, -q), false), q * l * l / 9 / sqrt(3), FORCE);
    }
    NEAR(largest({more, less}, vec(0, q), false), q * l * l / 8, FORCE);
}

/*************************************
 *   a structure with everything     *
 *************************************/

void tst_structure::frame(structure &s)
{
    const int n0 = s.node(0, 0), n1 = s.node(-3, -4), n2 = s.node(2, -6), n3 = s.node(6, -2), n4 = s.node(5, 3);
    s.clamp(n0, 0.7);
    s.support(n2, false, true, false, 2.0);
    Support b;
    b.setX(true);
    b.setCz(4e7);
    s.support(n4, b, -1.1);
    s.beam(n1, n0, 4, 4e7);
    s.beam(n1, n2, 0);
    s.beam(n3, n2, 5);
    s.beam(n4, n3, 2, 3e6);
    s.beam(n1, n3);
    for(int i : {1, 2})
    {
        s.tw.setMaterial(i, "timber");
        s.tw.setCrossSection(i, "20/40");
    }
    s.tw.setMaterial(3, "concrete");
    s.tw.setCrossSection(3, "30/40");
}

void tst_structure::everyLoad(structure &s, int set0, int set1, int set2, int only)
{
    // loads for frame() in three groups, only one of them if only >= 0
    if(only < 0 || only == 0)
    {
        s.load(Load::uniformlyDistibutedLoad, 0, vec(2e3, -1e3), set0);
        s.load(Load::increasingLinearLoad, 1, vec(-1e3, 4e3), set0);
        s.load(Load::decreasingLinearLoad, 2, vec(2.5e3, 1e3), set0);
    }
    if(only < 0 || only == 1)
    {
        s.load(Load::nodeLoad, 3, vec(4e3, 7e3), set1);
        s.load(Load::nodeLoad, 2, vec(-3e3, 5e3), set1);
        s.load(Load::moment, 2, vec(0, 0, -2e3), set1);
        s.load(Load::doubleLoadRight, 0, vec(0, 1e3, 0), set1);
        s.load(Load::doubleMomentLeft, 3, vec(0, 0, 4e2), set1);
    }
    if(only < 0 || only == 2)
    {
        s.load(Load::tempChange, 3, vec(-20, 0), set2);
        s.load(Load::tempDiffrence, 4, vec(0, -15), set2);
    }
}

void tst_structure::equilibrium_data()
{
    QTest::addColumn<int>("first");
    QTest::addColumn<int>("last");
    for(int typ = 0; typ <= int(Load::forcedRotation); typ++)
        QTest::newRow(qPrintable(QString("load type %1").arg(typ))) << typ << typ;
    QTest::newRow("all loads") << 0 << int(Load::forcedRotation);
}

void tst_structure::equilibrium()
{
    // the loads are at all beams, nodes or supports
    QFETCH(int, first);
    QFETCH(int, last);
    for(const double rot : rotations)
    {
        structure s(rot);
        frame(s);
        for(int typ = first; typ <= last; typ++)
        {
            const Load load(Load::form(typ), 0, 0, 0, 0);
            const vec p = load.isDisplacement() ? vec(3e-3, -2e-3, 1e-3) : load.isTemperature() ? vec(dT, gT)
                                                                                                : vec(P, -2 * P, M);
            const bool turns = QList{Load::moment, Load::doubleMomentLeft, Load::doubleMomentRight, Load::forcedRotation}.contains(load.typ());
            for(int i = 0; i < (load.isOnBeam() ? s.tw.beam_n() : s.tw.node_n()); i++)
                if(!load.isDisplacement() || s.tw.node(i).hasSupport())
                    s.load(load.typ(), i, turns ? vec(0, 0, p.phi) : vec(p.x, p.z));
        }
        QVERIFY(s.solve());
        const QVector<double> results = s.results();
        QVERIFY(difference(results, QVector<double>(results.size(), 0)) > 1e-3);
        checkResults(s.tw);
        QVERIFY2(!QTest::currentTestFailed(), qPrintable(QString::number(rot)));
    }
}

void tst_structure::materials()
{
    // cantilevers of every material with every cross section
    for(const QString m : {"steel", "timber", "concrete"})
    {
        for(const QString p : {"profile", "20/40", "30/40"})
        {
            structure s;
            s.clamp(s.node(0, 0));
            s.node(l, 0);
            s.beam(0, 1);
            s.tw.setMaterial(0, m);
            s.tw.setCrossSection(0, p);
            s.load(Load::nodeLoad, 1, vec(P, P));
            s.load(Load::tempChange, 0, vec(dT, 0));
            QVERIFY(s.solve());
            const Material &material = LIB.material(LIB.IndexFromMaterialByName(m));
            const CrossSection &crossSection = LIB.crossSection(LIB.IndexFromCrossSectionByName(p));
            NEAR(s.displacement(1).x, P * l / material.E() / crossSection.A() + material.alphaT() * dT * l, LENGTH);
            NEAR(s.displacement(1).z, P * pow(l, 3) / 3 / material.E() / crossSection.I(), LENGTH);
        }
    }
}

// what every result has to fulfill, without the matrices of the solver
void tst_structure::checkResults(const Structure &tw)
{
    const Result &results = *tw.activeResults().first();
    vec whole; // loads and reactions, the moment is about the origin
    QVector<vec> nodes(tw.node_n());
    QVector<vec> forced(tw.node_n());       // displacements of the supports
    QVector<vec> atHinges(2 * tw.beam_n()); // double loads at the left and right ends
    const auto addToWhole = [&](const QPointF &at, const vec &f)
    { whole = whole + vec(f.x, f.z, f.phi + at.y() * f.x - at.x() * f.z); };

    for(int i = 0; i < tw.load_n(); i++)
    {
        const Load &ld = tw.load(i);
        const vec f(ld.Px(), ld.Pz(), ld.M());
        if(ld.isDisplacement())
            forced[ld.at()] = forced[ld.at()] + f;
        else if(!ld.isOnBeam())
        {
            nodes[ld.at()] = nodes[ld.at()] + f;
            addToWhole(tw.node(ld.at()).toQPointF(), f);
        }
        else if(ld.isDouble())
        {
            vec &end = atHinges[2 * ld.at() + !ld.isLeft()];
            end = end + f;
        }
        else if(ld.isDistributed()) // temperatures are no forces
        {
            const bool uniform = ld.typ() == Load::uniformlyDistibutedLoad;
            const double centre = uniform ? 1 / 2. : ld.typ() == Load::increasingLinearLoad ? 2 / 3.
                                                                                            : 1 / 3.;
            const double length = tw.beam(ld.at()).l() * (uniform ? 1 : 0.5);
            const QPointF left = tw.node(tw.beam(ld.at()).leftNodeI()).toQPointF();
            const QPointF right = tw.node(tw.beam(ld.at()).rightNodeI()).toQPointF();
            addToWhole(left + (right - left) * centre, vec(f.x * length, f.z * length));
        }
    }
    for(int i = 0; i < tw.node_n(); i++)
    {
        const Node &n = tw.node(i);
        if(!n.hasSupport())
            continue;
        const NodeResult &res = results.nodes.at(i);
        const vec reaction(res.ax, res.az, res.am);
        nodes[i] = nodes[i] + reaction;
        addToWhole(n.toQPointF(), reaction);

        // without the forced displacement, in the directions of the support
        const vec moved = (vec(res.u, res.w, res.phi) - forced[i]).to(n.angle());
        const vec held = reaction.to(n.angle());
        const double u[3] = {moved.x, moved.z, moved.phi};
        const double force[3] = {held.x, held.z, held.phi};
        for(int j = 0; j < 3; j++)
        {
            if(n.support().fixed(j))
                NEAR(u[j], 0, LENGTH);
            else // 0 without a spring
                NEAR(force[j], -n.support().c(j) * u[j], FORCE);
        }
    }
    for(int i = 0; i < tw.beam_n(); i++)
    {
        const Beam &b = tw.beam(i);
        const BeamResult &res = results.beams.at(i);
        for(const bool right : {false, true})
        {
            const double x = right ? b.l() : 0, side = right ? -1 : 1;
            const int at = right ? b.rightNodeI() : b.leftNodeI();
            const NodeResult &n = results.nodes.at(at);
            // the section forces act on the nodes
            nodes[at] = nodes[at] + vec(side * res.N(x), side * res.Q(x), side * res.M(x)).from(b.angle());

            // a beam moves with its node, only a hinge can open against its spring
            const vec node = vec(n.u, n.w, n.phi).to(b.angle());
            const double gap[3] = {res.u(x) - node.x, res.w(x) - node.z, -res.phi(x) - node.phi};
            const double force[3] = {res.N(x), res.Q(x), res.M(x)};
            const vec &pair = atHinges.at(2 * i + right);
            const double given[3] = {pair.x, pair.z, side * pair.phi};
            for(int j = 0; j < 3; j++)
            {
                const int joint = right ? 3 + j : j;
                if(!b.joint(joint))
                    NEAR(gap[j], 0, LENGTH);
                else
                    NEAR(force[j], side * b.spring(joint) * gap[j] + given[j], FORCE);
            }
        }
    }
    nodes << whole;
    for(const vec &sum : nodes)
    {
        NEAR(sum.x, 0, FORCE);
        NEAR(sum.z, 0, FORCE);
        NEAR(sum.phi, 0, FORCE);
    }
}

void tst_structure::rotatedStructure_data()
{
    QTest::addColumn<double>("rot");
    addRotations("frame", QList<QVariant>());
}

void tst_structure::rotatedStructure()
{
    // turning structure and loads together only turns the results
    QFETCH(double, rot);
    structure s0, s(rot);
    frame(s0);
    everyLoad(s0, -1, -1, -1);
    QVERIFY(s0.solve());
    frame(s);
    everyLoad(s, -1, -1, -1);
    QVERIFY(s.solve());
    QVERIFY(difference(s0.results(), s.results()) < 1e-8);
}

void tst_structure::reciprocity()
{
    // Maxwell-Betti: the displacement at b from a load at a is the
    // displacement at a from the same load at b, i.e. K is symmetric
    structure s1, s2;
    frame(s1);
    frame(s2);
    s1.load(Load::nodeLoad, 1, vec(P, 0));
    s2.load(Load::nodeLoad, 3, vec(0, P));
    QVERIFY(s1.solve());
    QVERIFY(s2.solve());
    QVERIFY(std::fabs(s1.displacement(3).z) > 1e-6);
    NEAR(s1.displacement(3).z, s2.displacement(1).x, LENGTH);
}

/*************************
 *   load combinations   *
 *************************/

static Combination combination(const QString &name, double f0, double f1, double f2)
{
    Combination c(name);
    if(f0 != 0)
        c.addLoadSet(0, f0);
    if(f1 != 0)
        c.addLoadSet(1, f1);
    if(f2 != 0)
        c.addLoadSet(2, f2);
    return c;
}

static void addSets(structure &s)
{
    for(int i = 0; i < 3; i++)
        s.tw.addLoadSet(LoadSet(QString("set %1").arg(i)));
}

void tst_structure::withoutCombinationsAllLoadsAct()
{
    structure plain, sets;
    frame(plain);
    everyLoad(plain, -1, -1, -1);
    QVERIFY(plain.solve());

    frame(sets);
    addSets(sets);
    everyLoad(sets, 0, 1, -1); // load sets alone change nothing
    QVERIFY(sets.solve());
    QCOMPARE(sets.tw.result_n(), 1);
    QCOMPARE(difference(plain.results(), sets.results()), 0.);
}

void tst_structure::combinationsAreSuperpositions()
{
    QVector<double> single[3];
    for(int i = 0; i < 3; i++)
    {
        structure s;
        frame(s);
        everyLoad(s, -1, -1, -1, i);
        QVERIFY(s.solve());
        single[i] = s.results();
    }

    const double factors[4][3] = {{1.35, 1.5, 0}, {1, 1, 0.6}, {0, 0, 1}, {-1, 0, 2}};
    structure s;
    frame(s);
    addSets(s);
    everyLoad(s, 0, 1, 2);
    for(int c = 0; c < 4; c++)
        s.tw.addCombination(combination(QString("combination %1").arg(c), factors[c][0], factors[c][1], factors[c][2]));
    QVERIFY(s.solve());
    QCOMPARE(s.tw.result_n(), 4);

    const int order[] = {2, 0, 3, 1, 0}; // switching doesn't need a new calculation
    for(int k = 0; k < 5; k++)
    {
        const int c = order[k];
        s.tw.setActiveCombination(c);
        QVERIFY(s.tw.isCalculated());
        QVector<double> sum(single[0].size(), 0);
        for(int i = 0; i < 3; i++)
            for(int j = 0; j < sum.size(); j++)
                sum[j] += factors[c][i] * single[i].at(j);
        QVERIFY2(difference(s.results(), sum) < 1e-8, qPrintable(QString("combination %1").arg(c)));
    }

    // the factors are not written into the loads of the user
    QCOMPARE(s.tw.load(3).Px(), 4e3);
}

void tst_structure::loadsWithoutSetAreIgnored()
{
    structure with, without;
    frame(with);
    frame(without);
    addSets(with);
    addSets(without);
    everyLoad(with, 0, -1, -1);
    everyLoad(without, 0, 1, 2, 0);
    with.tw.addCombination(combination("c", 1, 1, 1));
    without.tw.addCombination(combination("c", 1, 1, 1));
    QVERIFY(with.solve());
    QVERIFY(without.solve());
    QCOMPARE(difference(with.results(), without.results()), 0.);
}

void tst_structure::setTwiceInCombination()
{
    structure s;
    frame(s);
    addSets(s);
    everyLoad(s, 0, 1, 2);
    Combination twice("twice");
    twice.addLoadSet(0, 0.5);
    twice.addLoadSet(0, 1.5);
    s.tw.addCombination(twice);
    s.tw.addCombination(combination("once", 2, 0, 0));
    QVERIFY(s.solve());
    s.tw.setActiveCombination(0);
    const QVector<double> r = s.results();
    s.tw.setActiveCombination(1);
    QVERIFY(difference(r, s.results()) < 1e-8);
}

void tst_structure::emptyCombination()
{
    structure s;
    frame(s);
    addSets(s);
    everyLoad(s, 0, 1, 2);
    s.tw.addCombination(Combination("empty"));
    QVERIFY(s.solve());
    QCOMPARE(difference(s.results(), QVector<double>(s.results().size(), 0)), 0.);
}

void tst_structure::gravity()
{
    // the same as line loads with the weight of the beams, also in a file
    structure s;
    frame(s);
    s.tw.addLoadSet(LoadSet("weight"));
    for(int i = 0; i < s.tw.beam_n(); i++)
        s.load(Load::uniformlyDistibutedLoad, i, vec(0, s.tw.beam(i).material().rho() * 9.81 * s.tw.beam(i).A()), 0);
    s.tw.addCombination(combination("loads", 1.35, 0, 0));
    s.tw.addCombination(Combination("gravity"));
    s.tw.addLoadSetToCombination(1, LoadSet::gravity, 1.35);
    s.tw.addLoadSet(LoadSet("gravity"));
    QCOMPARE(s.tw.loadSet(1).name(), QString("gravity (2)")); // the name is taken

    structure opened;
    QVERIFY(open(&opened.tw, save(s.tw)));
    QCOMPARE(opened.tw.combination(1).loadSet(0), int(LoadSet::gravity));
    QCOMPARE(opened.tw.activeCombination_n(), 2);
    QVERIFY(opened.solve());
    const QVector<double> loads = opened.results();
    opened.tw.setActiveCombination(1);
    QVERIFY(difference(loads, QVector<double>(loads.size(), 0)) > 1e-3);
    QVERIFY(difference(loads, opened.results()) < 1e-8);
}

// the numbers of the calculation page fulfil the equations written there
void tst_structure::steps()
{
    for(int test = 0; test < 2 * int(std::size(rotations)); test++)
    {
        structure s(rotations[test / 2]);
        frame(s);
        const bool inHinges = test % 2 == 0;
        everyLoad(s, -1, -1, -1, inHinges ? -1 : 0);
        QVERIFY(s.solve());
        const Steps &steps = s.tw.steps();
        const Result &res = *s.tw.activeResults().at(0);

        // K * u = p + r
        const int size = steps.dofs.size();
        QCOMPARE(int(steps.K.size()), size);
        for(int i = 0; i < size; i++)
        {
            double sum = 0;
            for(int j = 0; j < size; j++)
            {
                NEAR(steps.K[i].value(j), steps.K[j].value(i), FORCE / LENGTH);
                sum += steps.K[i].value(j) * res.u[j];
            }
            NEAR(sum, res.p[i] + res.r[i], FORCE);
            QCOMPARE(i < steps.free_n ? res.r[i] : res.u[i], 0.);

            const Dof &d = steps.dofs[i];
            if(d.beam < 0 && d.direction == 2)
                NEAR(res.u[i], s.nodeResult(d.node).phi, LENGTH);
        }

        // p is the sum of all loads, and the ones on beams are -A^T * s0
        std::vector<double> p(size, 0), onBeams(size, 0);
        const QList<Load> loads = s.tw.loadsAndWeight();
        QCOMPARE(int(steps.loads.size()), loads.size());
        for(int n = 0; n < loads.size(); n++)
        {
            for(const auto &[row, value] : steps.loads[n].asKeyValueRange())
            {
                p[row] += value;
                if(loads.at(n).isOnBeam() && !loads.at(n).isDouble())
                    onBeams[row] += value;
            }
        }
        for(int n = 0; n < s.tw.beam_n(); n++)
            for(int a = 0; a < 12; a++)
                for(int j = 0; j < 6 && steps.beams[n].dof[a] >= 0; j++)
                    onBeams[steps.beams[n].dof[a]] += steps.beams[n].A[j][a] * res.beams.at(n).s0[j];
        for(int i = 0; i < size; i++)
            NEAR(onBeams[i], 0, FORCE);
        for(int i = 0; i < size; i++)
            NEAR(p[i], res.p[i], FORCE);

        // s is in balance with the section forces at both ends
        for(int n = 0; n < s.tw.beam_n(); n++)
        {
            const Beam &b = s.tw.beam(n);
            const BeamResult &r = res.beams.at(n);
            const double ends[] = {-r.N(0), -r.Q(0), -r.M(0), r.N(b.l()), r.Q(b.l()), r.M(b.l())};
            const double displacements[] = {r.u(0), r.w(0), -r.phi(0), r.u(b.l()), r.w(b.l()), -r.phi(b.l())}; // it is the slope of w
            for(int i = 0; i < 6; i++)
            {
                NEAR(r.s[i], ends[i], FORCE);
                NEAR(r.v[i], displacements[i], LENGTH);
                double sum = r.s0[i];
                for(int j = 0; j < 6; j++)
                    sum += steps.beams[n].k[i][j] * r.v[j];
                NEAR(sum, r.s[i], FORCE);
            }

            // the loads one by one
            double sum[6] = {};
            for(const Load &ld : s.tw.loadsAndWeight())
                if(ld.isOnBeam() && ld.at() == n)
                    addClampedForces(b, ld, sum);
            for(int i = 0; i < 6; i++)
                NEAR(sum[i], r.s0[i], FORCE);
        }
    }
}

// Ks = As^T * ks * As, and the force of a spring is c * (node - end of the beam)
void tst_structure::springMatrix()
{
    const double angle = 0.3;
    structure s(0.6);
    const int a = s.node(0, 0), b = s.node(l, 0);
    s.clamp(a, angle);
    s.beam(a, b);
    s.load(Load::uniformlyDistibutedLoad, 0, vec(P / l, q));
    s.load(Load::nodeLoad, b, vec(P, P));
    s.load(Load::moment, b, vec(0, 0, M));
    for(int j = 0; j < 6; j++)
    {
        s.tw.setJoint(0, j, true);
        s.tw.setSpring(0, j, (j + 1) * 1e6);
    }
    QVERIFY(s.solve());

    const Beam &beam = s.tw.beam(0);
    const BeamSteps &e = s.tw.steps().beams[0];
    const BeamResult &r = s.tw.activeResults().at(0)->beams.at(0);
    double Ks[12][12] = {};
    for(int j = 0; j < 6; j++)
    {
        const Node &n = s.tw.node(j < 3 ? a : b);
        const double alpha = beam.angle() - (n.hasSupport() ? n.angle() : 0);
        const double turn[3][3] = {{cos(alpha), sin(alpha), 0}, {-sin(alpha), cos(alpha), 0}, {0, 0, 1}};
        double As[2][12] = {}; // the node and the end of the beam
        for(int i = 0; i < 3; i++)
            As[0][j / 3 * 3 + i] = turn[j % 3][i];
        As[1][6 + j] = 1;
        const double c = beam.spring(j), ks[2][2] = {{c, -c}, {-c, c}};
        for(int x = 0; x < 12; x++)
            for(int y = 0; y < 12; y++)
                for(int m = 0; m < 2; m++)
                    for(int o = 0; o < 2; o++)
                        Ks[x][y] += As[m][x] * ks[m][o] * As[o][y];

        // straight from the global displacements
        const double sn = sin(beam.angle()), cs = cos(beam.angle());
        const NodeResult &d = s.nodeResult(j < 3 ? a : b);
        const double ofNode[] = {cs * d.u + sn * d.w, -sn * d.u + cs * d.w, d.phi};
        NEAR(r.s[j], c * (ofNode[j % 3] - r.v[j]), FORCE);
        QVERIFY(fabs(r.s[j]) > 1);
    }
    for(int x = 0; x < 12; x++)
        for(int y = 0; y < 12; y++)
            NEAR(e.Ks[x][y], Ks[x][y], FORCE / LENGTH);
}

void tst_structure::severalActiveCombinations()
{
    structure s;
    frame(s);
    addSets(s);
    everyLoad(s, 0, 1, 2);
    s.tw.addCombination(combination("a", 1, 0, 0));
    s.tw.addCombination(combination("b", 0, 1, 0));
    s.tw.addCombination(combination("c", 0, 0, 1));
    QVERIFY(s.tw.activeResults().isEmpty()); // nothing calculated
    QVERIFY(s.solve());

    QVector<double> single[3];
    for(int c = 0; c < 3; c++)
    {
        s.tw.setActiveCombination(c);
        QCOMPARE(s.tw.activeCombination_n(), 1);
        single[c] = s.results();
    }

    QSignalSpy changed(&s.tw, &Structure::changedActiveCombination);
    s.tw.setActiveCombination(1, true);
    QCOMPARE(s.tw.activeResults().size(), 2);
    QCOMPARE(difference(s.results(), single[1]), 0.);
    s.tw.setActiveCombination(1, true); // no change
    QCOMPARE(changed.count(), 1);
    s.tw.setActiveCombination(1, false);
    QCOMPARE(difference(s.results(), single[2]), 0.);
    QVERIFY(s.tw.isCalculated());

    // loads are drawn faded if they act in none of the active ones
    const int last = 3; // see everyLoad(): a load of set 1 or 2
    const int set = s.tw.load(last).set();
    s.tw.setActiveCombination(set);
    QVERIFY(s.tw.actsInActiveCombination(s.tw.load(last)));
    s.tw.setActiveCombination((set + 1) % 3);
    QVERIFY(!s.tw.actsInActiveCombination(s.tw.load(last)));
    s.tw.setActiveCombination(set, true);
    QVERIFY(s.tw.actsInActiveCombination(s.tw.load(last)));

    // none is allowed, too
    for(int c = 0; c < 3; c++)
        s.tw.setActiveCombination(c, false);
    QCOMPARE(s.tw.activeCombination_n(), 0);
    QVERIFY(s.tw.activeResults().isEmpty());
    QVERIFY(s.tw.isCalculated());
}

void tst_structure::activeCombinationsFollowTheList()
{
    structure s;
    QCOMPARE(s.tw.activeCombination_n(), 0);
    s.tw.addCombination(Combination("a"));
    QVERIFY(s.tw.isActiveCombination(0)); // the first one is shown at once
    s.tw.addCombination(Combination("b"));
    s.tw.addCombination(Combination("c"));
    QVERIFY(s.tw.isActiveCombination(0) && !s.tw.isActiveCombination(1) && !s.tw.isActiveCombination(2));

    s.tw.setActiveCombination(2);
    s.tw.removeCombination(0);
    QVERIFY(!s.tw.isActiveCombination(0) && s.tw.isActiveCombination(1));
    s.tw.removeCombination(1); // its neighbour is shown instead
    QCOMPARE(s.tw.combination_n(), 1);
    QVERIFY(s.tw.isActiveCombination(0));
    s.tw.removeCombination(0);
    QCOMPARE(s.tw.activeCombination_n(), 0);
}

/***************
 *   editing   *
 ***************/

void tst_structure::undoOfRemovedNode()
{
    structure s;
    for(int i = 0; i < 4; i++)
        s.node(i, 0);
    s.load(Load::nodeLoad, 0, vec(0, P));
    s.load(Load::nodeLoad, 3, vec(0, P));
    s.tw.removeNode(2);
    QCOMPARE(s.tw.load(1).at(), 2);
    s.stack.undo();
    QCOMPARE(s.tw.load(0).at(), 0);
    QCOMPARE(s.tw.load(1).at(), 3);
}

void tst_structure::undoSteps()
{
    structure s;
    const int a = s.node(0, 0), b = s.node(1, 0);
    s.load(Load::nodeLoad, a, vec(0, P));
    const int start = s.stack.index();
    int steps = start;

    // moving a node with the mouse is one step, moving it again is another one
    for(int i = 0; i < 2; i++)
    {
        s.tw.beginMove();
        s.tw.moveNode(a, QPointF(1, i));
        s.tw.beginMove();
        s.tw.moveNode(a, QPointF(2, 3 + i));
        s.tw.endMove();
        QCOMPARE(s.stack.index(), ++steps);
    }
    s.tw.endMove(); // nothing was moved
    QCOMPARE(s.stack.index(), steps);
    s.stack.undo();
    QCOMPARE(s.tw.node(a).z(), 3.);
    s.stack.redo();

    // also if the node gets a support for its displacement
    s.load(Load::forcedDisplacement, b, vec(0, 0));
    ++steps;
    const int l = s.tw.load_n() - 1;
    for(const double u : {0.01, 0.02})
    {
        Load moved = s.tw.load(l);
        moved.setPx(u);
        s.tw.beginMove();
        s.tw.editLoad(l, moved);
    }
    s.tw.prepareFor(s.tw.load(l));
    s.tw.endMove();
    QCOMPARE(s.stack.index(), ++steps);
    QVERIFY(s.tw.node(b).hasSupport());
    s.stack.undo();
    QVERIFY(!s.tw.node(b).hasSupport());
    QCOMPARE(s.tw.load(l).Px(), 0.);
    s.stack.undo();
    steps -= 2;

    // everything else is a step of its own
    s.tw.setX(b, 4);
    QCOMPARE(s.stack.index(), ++steps);

    s.support(b, true, true, true);
    QCOMPARE(s.stack.index(), ++steps);
    s.support(b, true, false, true);
    QCOMPARE(s.stack.index(), ++steps);
    s.tw.setX(b, 5);
    QCOMPARE(s.stack.index(), ++steps);

    s.tw.setLoadValue(0, Load::X, P);
    QCOMPARE(s.stack.index(), ++steps);
    s.tw.setLoadValue(0, Load::Z, 2 * P);
    QCOMPARE(s.stack.index(), ++steps);
    s.tw.setPos(0, b);
    QCOMPARE(s.stack.index(), ++steps);
    s.tw.setLoadTyp(0, Load::moment);
    QCOMPARE(s.stack.index(), ++steps);

    s.stack.setIndex(start);
    QCOMPARE(s.tw.node(a).x(), 0.);
    QCOMPARE(s.tw.node(a).z(), 0.);
    QCOMPARE(s.tw.node(b).x(), 1.);
    QVERIFY(!s.tw.node(b).hasSupport());
    QCOMPARE(s.tw.load(0).at(), a);
    QCOMPARE(s.tw.load(0).Pz(), P);
    s.stack.setIndex(steps);
    QCOMPARE(s.tw.node(a).z(), 4.);
    QCOMPARE(s.tw.node(b).x(), 5.);
    QCOMPARE(s.tw.load(0).at(), b);
}

void tst_structure::pasteSupportOnSupport()
{
    // the pasted support replaces the old one
    structure s, pasted;
    s.support(s.node(1, 1), false, true, true);
    pasted.support(pasted.node(1, 1), true, false, false, 0.5);

    s.tw.mergeWith(&pasted.tw);
    QCOMPARE(s.tw.node_n(), 1);
    const Support &b = s.tw.node(0).support();
    QVERIFY(b.x() && !b.z() && !b.phi());
    QCOMPARE(b.angle(), 0.5);
}

void tst_structure::pasteOnNodeAtZero()
{
    structure s, pasted;
    s.node(0, 0);
    pasted.beam(pasted.node(-0.3, 0.3), pasted.node(1, 1));
    const double d = 0.1 + 0.2; // not exactly 0.3
    s.tw.mergeWith(&pasted.tw, QPointF(d, -d));
    QCOMPARE(s.tw.node_n(), 2);
    QCOMPARE(s.tw.beam(0).leftNodeI(), 0);
}

void tst_structure::splitBeams()
{
    // nodes in the beams change nothing, the new nodes and beams are the last ones
    structure s;
    frame(s);
    everyLoad(s, -1, -1, -1);
    QVERIFY(s.solve());
    const QVector<double> before = s.results();

    const int steps = s.stack.index(), beams = s.tw.beam_n();
    for(int i = 0; i < beams; i++)
        s.tw.splitBeams({i}, s.tw.beam(i).toQLineF().pointAt(0.3));
    QCOMPARE(s.tw.beam_n(), 2 * beams);
    QVERIFY(s.solve());
    const int nodes = 5 * 3 + 3 * 3; // displacements and reactions of frame()
    QVERIFY(difference(s.results().mid(0, nodes), before.mid(0, nodes)) < 1e-8);

    s.stack.setIndex(steps);
    QVERIFY(s.solve());
    QCOMPARE(difference(s.results(), before), 0.);
}

/*************************
 *   library and files   *
 *************************/

void tst_structure::loadShapes()
{
    // loads on the same beam are stacked
    structure s;
    const int left = s.node(0, 0), right = s.node(4, 0);
    s.beam(left, right);
    s.tw.setScaleLineLoad(1e-3);
    s.tw.setScaleP(2e-3);
    s.load(Load::uniformlyDistibutedLoad, 0, vec(0, 1000));
    s.load(Load::increasingLinearLoad, 0, vec(0, 2000));
    s.load(Load::decreasingLinearLoad, 0, vec(1000, 0));
    s.load(Load::nodeLoad, right, vec(0, 1000));
    s.tw.calculateShapes();

    QCOMPARE(s.tw.load(0).shape(), QPolygonF({{0, 0}, {0, -1}, {4, -1}, {4, 0}}));
    QCOMPARE(s.tw.load(1).shape(), QPolygonF({{0, -1}, {0, -1}, {4, -3}, {4, -1}}));
    QCOMPARE(s.tw.load(2).shape(), QPolygonF({{0, -1}, {-1, -1}, {4, -3}, {4, -3}}));
    QCOMPARE(s.tw.load(3).shape(), QPolygonF({QPointF(4, 0), QPointF(4, -2)}));

    QCOMPARE(s.tw.load(0).hotSpot(), QPointF(2, -1));
    QCOMPARE(s.tw.load(1).hotSpot(), QPointF(4, -3));
    QCOMPARE(s.tw.load(2).hotSpot(), QPointF(-1, -1));
    QCOMPARE(s.tw.load(3).hotSpot(), QPointF(4, -2));
}

void tst_structure::typeOfLoad()
{
    structure s;
    s.node(0, 0);
    s.node(4, 0);
    for(int i = 0; i < 3; i++)
        s.beam(0, 1);
    s.load(Load::uniformlyDistibutedLoad, 2, vec(1, 2));
    s.load(Load::uniformlyDistibutedLoad, 1, vec(1, 2));
    const auto check = [&](int i, Load::form typ, double Px, double Pz)
    {
        const Load &l = s.tw.load(i);
        return l.typ() == typ && l.Px() == Px && l.Pz() == Pz && l.M() == 0;
    };

    // there is no node 2
    s.tw.setLoadTyp(0, Load::nodeLoad);
    QVERIFY(check(0, Load::uniformlyDistibutedLoad, 1, 2));

    s.tw.setLoadTyp(1, Load::nodeLoad);
    QVERIFY(check(1, Load::nodeLoad, 1, 2));

    // the values the new type does not have are lost, they would still act
    s.tw.setLoadTyp(1, Load::moment);
    QVERIFY(check(1, Load::moment, 0, 0));
    s.stack.undo();
    QVERIFY(check(1, Load::nodeLoad, 1, 2));

    // the two temperatures keep their value
    s.load(Load::tempChange, 1, vec(30, 0));
    s.tw.setLoadTyp(2, Load::tempDiffrence);
    QVERIFY(check(2, Load::tempDiffrence, 0, 30));
    s.tw.setLoadTyp(2, Load::tempChange);
    QVERIFY(check(2, Load::tempChange, 30, 0));
}

void tst_structure::hingeForDoubleLoad()
{
    structure s;
    s.beam(s.node(0, 0), s.node(4, 0));
    s.load(Load::doubleLoadLeft, 0, vec(0, 0));
    const auto hinges = [&]()
    {
        QString h;
        for(int j = 0; j < 6; j++)
            h += s.tw.beam(0).joint(j) ? '1' : '0';
        return h;
    };
    // only where there is a force, and in one step with it
    s.tw.setLoadValue(0, Load::Z, P);
    QCOMPARE(hinges(), QString("010000"));
    s.stack.undo();
    QCOMPARE(hinges(), QString("000000"));
    QCOMPARE(s.tw.load(0).Pz(), 0.);
    s.stack.redo();
    s.tw.setLoadTyp(0, Load::doubleLoadRight);
    QCOMPARE(hinges(), QString("010010"));

    // a spring stays
    s.tw.setSpring(0, 5, 3e6);
    s.tw.setLoadTyp(0, Load::doubleMomentRight);
    s.tw.setLoadValue(0, Load::Phi, M);
    QCOMPARE(s.tw.beam(0).spring(5), 3e6);
}

void tst_structure::supportForDisplacement()
{
    structure s;
    s.beam(s.node(0, 0), s.node(4, 0));
    const auto form = [&]()
    { return s.tw.node(1).hasSupport() ? int(s.tw.node(1).support().form()) : 0; };

    // only the direction of the displacement is locked, in one step with it
    s.load(Load::forcedDisplacement, 1, vec(0, 0));
    s.tw.setLoadValue(0, Load::Z, LENGTH);
    QCOMPARE(form(), int(Support::Z));
    s.stack.undo();
    QCOMPARE(form(), 0);
    QCOMPARE(s.tw.load(0).Pz(), 0.);
    s.stack.redo();
    s.tw.setLoadValue(0, Load::X, LENGTH);
    QCOMPARE(form(), int(Support::XZ));

    // a direction that is not held any more loses its displacement
    s.support(1, true, false, false);
    QCOMPARE(s.tw.load(0).Px(), LENGTH);
    QCOMPARE(s.tw.load(0).Pz(), 0.);
    s.tw.setSupport(1, Support());
    QCOMPARE(s.tw.load_n(), 0);
    s.stack.undo();
    QCOMPARE(s.tw.load_n(), 1);
    QCOMPARE(form(), int(Support::X));

    // a spring is enough
    Support spring;
    spring.setCx(3e6);
    s.support(1, spring);
    QCOMPARE(s.tw.load_n(), 1);
    s.tw.setLoadValue(0, Load::X, 2 * LENGTH);
    QCOMPARE(form(), int(Support::fx));

    // in the directions of the support
    s.support(1, false, true, false, M_PI / 2);
    QCOMPARE(s.tw.load_n(), 1);
    s.support(1, true, false, false, M_PI / 2);
    QCOMPARE(s.tw.load_n(), 0);

    // only the part in the held direction stays if the support is rotated
    s.support(1, false, true, false);
    s.load(Load::forcedDisplacement, 1, vec(0, LENGTH));
    s.tw.setAngle(1, M_PI / 4);
    NEAR(std::hypot(s.tw.load(0).Px(), s.tw.load(0).Pz()), LENGTH / M_SQRT2, LENGTH);
    s.stack.undo();
    QCOMPARE(s.tw.load(0).Pz(), LENGTH);
    QCOMPARE(s.tw.node(1).angle(), 0.);
}

void tst_structure::nearestBeam()
{
    // nodes that are drawn on the same x differ by a rounding error
    for(const double x : {3., std::nextafter(3., 4.)})
    {
        structure s;
        s.beam(s.node(3, 0), s.node(x, 4));

        QPointF n;
        QCOMPARE(s.tw.nearestBeam(QPointF(3.1, 1), 0.15, &n), 0);
        QCOMPARE(n, QPointF(3, 1));
        QCOMPARE(s.tw.nearestBeam(QPointF(3.2, 1), 0.15), -1);
        QCOMPARE(s.tw.nearestBeam(QPointF(3, 4.2), 0.15), -1);
        QCOMPARE(s.tw.nearestBeam(QPointF(3.1, 4.1), 0.15), -1);

        // the nearest one of several
        s.beam(s.node(3.1, 0), s.node(3.1, 4));
        QCOMPARE(s.tw.nearestBeam(QPointF(3.01, 1), 0.15), 0);
        QCOMPARE(s.tw.nearestBeam(QPointF(3.09, 1), 0.15), 1);
        QCOMPARE(s.tw.nearestNode(QPointF(3.01, 0), 0.15), 0);
        QCOMPARE(s.tw.nearestNode(QPointF(3.09, 0), 0.15), 2);
    }
}

void tst_structure::crossingBeams()
{
    structure s;
    s.beam(s.node(0, 0), s.node(4, 0));
    s.beam(s.node(1, -1), s.node(1, 1));
    s.beam(s.node(3, 0.1), s.node(3, 1)); // ends just before the first one

    int first, second;
    QPointF n;
    s.tw.crossingBeams(QPointF(1.05, 0.05), 0.15, &first, &second, &n);
    QCOMPARE(first, 0);
    QCOMPARE(second, 1);
    QCOMPARE(n, QPointF(1, 0));
    s.tw.crossingBeams(QPointF(3, 0.05), 0.15, &first, &second);
    QCOMPARE(first, -1);
}

void tst_structure::nearestLoad()
{
    // forces to the right, downwards and in between, each 1 m long
    for(const double angle : {0., M_PI / 2, 0.5})
    {
        structure s(angle);
        s.node(0, 0);
        s.tw.setScaleP(1e-4);
        s.load(Load::nodeLoad, 0, vec(1e4, 0));
        s.tw.calculateShapes();
        const auto find = [&](double x, double z)
        {
            const vec p = vec(x, z).from(angle);
            return s.tw.nearestLoad(QPointF(p.x, p.z), 0.1);
        };
        QCOMPARE(find(-0.5, 0.05), 0);
        QCOMPARE(find(-0.5, -0.05), 0);
        QCOMPARE(find(-0.5, 0.2), -1);
        QCOMPARE(find(-0.5, -5), -1);
        QCOMPARE(find(-1.5, 0), -1);
        QCOMPARE(find(0.5, 0), -1);
    }

    // a moment has no shape, it must not be found at the origin
    structure s;
    s.node(5, 5);
    s.load(Load::moment, 0, vec(0, 0, 1e4));
    s.tw.calculateShapes();
    QCOMPARE(s.tw.nearestLoad(QPointF(0, 0), 0.1), -1);
}

void tst_structure::removeWhileDrawing()
{
    structure s;
    for(int i = 0; i < 4; i++)
        s.node(i, 0);
    for(int i = 0; i < 3; i++)
        s.beam(i, i + 1);

    s.tw.setlastObjectNode(3);
    s.tw.setlastObjectBeam(1);
    s.tw.removeNode(0); // with beam 0
    QCOMPARE(s.tw.lastObjectNode(), 2);
    QCOMPARE(s.tw.lastObjectBeam(), 0);
    s.tw.removeNode(2); // with beam 1
    QCOMPARE(s.tw.lastObjectNode(), -1);
    QCOMPARE(s.tw.lastObjectBeam(), 0);
    s.tw.removeBeam(0);
    QCOMPARE(s.tw.lastObjectBeam(), -1);

    s.tw.addLoad(Load(Load::nodeLoad, 0, 0, 1, 0));
    s.tw.addLoad(Load(Load::nodeLoad, 0, 0, 2, 0));
    s.tw.setlastObjectLoad(1);
    s.tw.removeLoad(0);
    QCOMPARE(s.tw.lastObjectLoad(), 0);
    s.tw.removeLoad(0);
    QCOMPARE(s.tw.lastObjectLoad(), -1);
}

void tst_structure::undoWhileDrawing()
{
    structure s;
    for(int i = 0; i < 4; i++)
        s.node(i, 0);
    for(int i = 0; i < 3; i++)
        s.beam(i, i + 1);

    s.tw.addLoad(Load(Load::nodeLoad, 0, 0, 1, 0));
    s.tw.addLoad(Load(Load::nodeLoad, 3, 0, 1, 0));

    s.tw.removeNode(0); // with beam 0 and load 0
    s.tw.setlastObjectNode(1);
    s.tw.setlastObjectBeam(0);
    s.tw.setlastObjectLoad(0);
    while(s.tw.load_n() < 2) // the node, the beam and the load
        s.stack.undo();
    QCOMPARE(s.tw.lastObjectNode(), 2);
    QCOMPARE(s.tw.lastObjectBeam(), 1);
    QCOMPARE(s.tw.lastObjectLoad(), 1);
    s.tw.addNode(Node(9, 0)); // behind it
    QCOMPARE(s.tw.lastObjectNode(), 2);
}

void tst_structure::loadWithoutLoadSet()
{
    structure s;
    s.node(0, 0);
    s.node(1, 0);
    s.clamp(0);
    s.beam(0, 1);
    s.load(Load::nodeLoad, 1, vec(0, 1));
    s.load(Load::nodeLoad, 1, vec(0, 1));
    QVERIFY(s.tw.warnings().isEmpty()); // without combinations all loads act

    s.tw.addLoadSet(LoadSet("set"));
    s.tw.addCombination(Combination("combination"));
    s.tw.addLoadSetToCombination(0, 0, 1);
    QVERIFY(s.tw.warnings().value(0).contains("#0 and 1 more"));
    s.tw.setLoadSet(0, 0);
    QVERIFY(s.tw.warnings().value(0).contains("#1 has"));
    s.tw.setLoadSet(1, 0);
    QVERIFY(s.tw.warnings().isEmpty());
    s.tw.addLoadSet(LoadSet("other"));
    QVERIFY(s.tw.warnings().isEmpty()); // it has no loads
    s.tw.setLoadSet(1, 1);
    QVERIFY(s.tw.warnings().value(0).contains("other"));
    s.tw.setLoadSet(1, 0);
    s.tw.removeLoadSet(0);
    QCOMPARE(s.tw.warnings().size(), 1);
}

void tst_structure::editLibrary()
{
    // more materials than crossSections
    const int old = LIB.material_n();
    while(LIB.material_n() <= LIB.crossSection_n())
        LIB.addMaterial(Material(E, aT, rho, "new"));
    LIB.editMaterial(LIB.material_n() - 1, Material(E, aT, rho, "edited"));
    QCOMPARE(LIB.material(LIB.material_n() - 1).name(), QString("edited"));
    LIB.setCurrentMaterial(LIB.material_n() - 1);
    while(LIB.material_n() > old)
        LIB.removeMaterial(LIB.material_n() - 1);
    QCOMPARE(LIB.currentMaterial(), old - 1); // the one of new beams exists
}

void tst_structure::openWithOtherLibrary()
{
    // the names are used for something else when the file is opened
    structure s;
    s.beam(s.node(0, 0), s.node(1, 0));
    const QByteArray file = save(s.tw);
    const int m = LIB.IndexFromMaterialByName("steel"), p = LIB.IndexFromCrossSectionByName("profile");
    LIB.editMaterial(m, Material(1, 2, 3, "steel"));
    LIB.editCrossSection(p, CrossSection(1, 2, 3, "profile"));

    Structure opened;
    QVERIFY(open(&opened, file));
    QCOMPARE(opened.beam(0).E(), E);
    QCOMPARE(opened.beam(0).A(), A);
    QCOMPARE(opened.beam(0).material().name(), QString("steel(1)"));
    QCOMPARE(opened.beam(0).crossSection().name(), QString("profile(1)"));

    LIB.editMaterial(m, Material(E, aT, rho, "steel"));
    LIB.editCrossSection(p, CrossSection(A, I, 0.2, "profile"));
}

void tst_structure::openWithoutDensity()
{
    // files of older versions: the material of the library is used, not a second one
    structure s;
    s.beam(s.node(0, 0), s.node(1, 0));
    QByteArray file = save(s.tw);
    file.replace(" rho=\"7850\"", "");
    QVERIFY(!file.contains("rho"));

    Structure opened;
    QVERIFY(open(&opened, file));
    QCOMPARE(opened.beam(0).material().name(), QString("steel"));
    QCOMPARE(opened.beam(0).material().rho(), rho);
}

void tst_structure::openOldDoubleLoad()
{
    // one load with forces and a moment, it is a double force and a double moment now
    structure s(0.3);
    const int a = s.node(0, 0), b = s.node(l, 0);
    s.clamp(a);
    s.clamp(b);
    s.beam(a, b, 1);
    s.tw.setJoint(0, 5, true);
    s.load(Load::doubleLoadLeft, 0, vec(0, P, 0));
    s.load(Load::doubleLoadRight, 0, vec(0, 0, M));
    s.load(Load::doubleLoadLeft, 0, vec(P, 2 * P, M));
    QVERIFY(s.solve());

    structure opened(0.3);
    QVERIFY(open(&opened.tw, save(s.tw)));
    const Load::form types[] = {Load::doubleLoadLeft, Load::doubleMomentRight, Load::doubleLoadLeft, Load::doubleMomentLeft};
    QCOMPARE(opened.tw.load_n(), 4);
    for(int i = 0; i < 4; i++)
    {
        QVERIFY(opened.tw.load(i).typ() == types[i]);
        for(const Load::component c : {Load::X, Load::Z, Load::Phi})
            QVERIFY(opened.tw.load(i).has(c) || opened.tw.load(i).value(c) == 0);
    }
    QVERIFY(opened.solve());
    QVERIFY(difference(opened.results(), s.results()) < 1e-8);
}

void tst_structure::openGivesTheSameNumbers()
{
    structure s(0.3); // gives numbers with many digits
    frame(s);
    everyLoad(s, -1, -1, -1);
    QVERIFY(s.solve());

    structure opened(0.3);
    QVERIFY(open(&opened.tw, save(s.tw)));
    QCOMPARE(save(opened.tw), save(s.tw));
    QVERIFY(opened.solve());
    QCOMPARE(difference(opened.results(), s.results()), 0.);
}

void tst_structure::copySelection()
{
    // a beam, a load on another beam and one on a node take along what they need
    structure s;
    frame(s);
    s.tw.addLoadSet(LoadSet("unused"));
    s.tw.addLoadSet(LoadSet("set"));
    s.load(Load::uniformlyDistibutedLoad, 3, vec(1e3, 2e3), 1);
    s.load(Load::nodeLoad, 0, vec(3e3, 4e3));
    s.load(Load::nodeLoad, 2, vec(5e3, 6e3));
    s.tw.selectBeam(1, true); // from node 1 to 2
    s.tw.selectLoad(0, true);
    s.tw.selectLoad(1, true);

    QByteArray data;
    XmlWriter(&data).writeSelection(s.tw, s.tw.node(1).toQPointF());
    Structure copy;
    QVERIFY(XmlReader(&copy).read(data));
    QCOMPARE(copy.node_n(), 5);
    QCOMPARE(copy.beam_n(), 2);
    QCOMPARE(copy.load_n(), 2);
    QCOMPARE(copy.loadSet_n(), 1);
    QCOMPARE(copy.beam(0).leftNode().toQPointF(), QPointF(0, 0));
    QCOMPARE(copy.beam(0).rightNode().toQPointF(), QPointF(5, -2));
    QVERIFY(copy.beam(0).rightNode().hasSupport());
    QCOMPARE(copy.load(0).at(), 1);
    QCOMPARE(copy.load(0).Pz(), 2e3);
    QCOMPARE(copy.loadSet(copy.load(0).set()).name(), QString("set"));
    QCOMPARE(copy.beam(1).leftNode().toQPointF(), QPointF(8, 7));
    QCOMPARE(copy.beam(1).spring(2), 3e6);
    QCOMPARE(copy.node(copy.load(1).at()).toQPointF(), QPointF(3, 4));
    QCOMPARE(copy.load(1).Px(), 3e3);

    // a single load
    data.clear();
    XmlWriter(&data).writeLoad(s.tw, 0);
    Structure load;
    QVERIFY(XmlReader(&load).read(data));
    QCOMPARE(load.node_n(), 0);
    QCOMPARE(load.load_n(), 1);
    QCOMPARE(load.load(0).Pz(), 2e3);
    QCOMPARE(load.load(0).set(), 0);
    QCOMPARE(load.loadSet(0).name(), QString("set"));
}

void tst_structure::undoKeepsSelection()
{
    structure s;
    const int a = s.node(0, 0), b = s.node(1, 0);
    s.clamp(a);
    s.clamp(b);
    s.beam(a, b);
    s.load(Load::nodeLoad, b, vec(0, P));
    s.tw.selectNode(a, true);
    s.tw.selectLoad(0, true);
    s.tw.setX(a, -1);
    s.tw.setAngle(a, 0.5);
    s.tw.setLoadValue(0, Load::Z, 2 * P);
    QVERIFY(s.tw.node(a).isSelected() && s.tw.node(a).support().isSelected() && s.tw.load(0).isSelected());

    s.tw.deselectAll();
    for(int i = 0; i < 3; i++)
        s.stack.undo();
    QCOMPARE(s.tw.node(a).x(), 0.);
    QVERIFY(s.tw.isSelectionEmpty());

    // the others stay selected when one is removed
    s.tw.selectNode(b, true);
    s.tw.removeNode(a);
    QVERIFY(s.tw.node(0).isSelected() && s.tw.node(0).support().isSelected());
}

void tst_structure::deleteSelection()
{
    // four beams from the node in the middle, the rectangle only touches one of them
    structure s;
    s.node(0, 0);
    s.node(1, 0);
    s.node(0, 1);
    s.node(-1, 0);
    s.node(0, -1);
    for(int i = 1; i < 5; i++)
        s.beam(0, i);
    s.tw.selectRect(QRectF(-0.1, 0.4, 0.2, 0.2), false, true);
    for(int i = 0; i < 5; i++)
        QVERIFY(!s.tw.node(i).isSelected());
    for(int i = 0; i < 4; i++)
        QCOMPARE(s.tw.beam(i).isSelected(), i == 1);

    s.tw.deleteSelection();
    QCOMPARE(s.tw.node_n(), 5);
    QCOMPARE(s.tw.beam_n(), 3);
    QVERIFY(s.tw.isSelectionEmpty());

    for(int i = 0; i < 4; i++)
        s.load(Load::nodeLoad, 0, vec(i, 0));
    s.tw.selectLoad(1, true);
    s.tw.deleteSelection();
    QCOMPARE(s.tw.load_n(), 3);
    QCOMPARE(s.tw.load(1).Px(), 2.);
    QVERIFY(s.tw.isSelectionEmpty());

    // a load that is not shown is not selected, but stays it
    const QRectF all(-2, -2, 4, 4);
    s.tw.selectRect(all, false, false);
    QVERIFY(s.tw.node(0).isSelected());
    QVERIFY(!s.tw.load(0).isSelected());
    s.tw.selectLoad(0, true);
    s.tw.selectRect(all, true, false);
    QVERIFY(s.tw.load(0).isSelected());
    QVERIFY(!s.tw.load(1).isSelected());
    s.tw.selectRect(all, false, true);
    QVERIFY(s.tw.load(1).isSelected());
    s.tw.deselectAll();

    // without a selection there is nothing to undo
    const int steps = s.stack.count();
    s.tw.deleteSelection();
    QCOMPARE(s.stack.count(), steps);

    // a node takes along only its own beam
    s.tw.selectNode(2, true);
    s.tw.selectNode(3, true);
    s.tw.deleteSelection();
    QCOMPARE(s.tw.node_n(), 3);
    QCOMPARE(s.tw.beam_n(), 2);
    QVERIFY(s.tw.isSelectionEmpty());
}

void tst_structure::savedFileIsUnchanged()
{
    QTemporaryDir dir;
    document file("untitled");
    QVERIFY(file.isNew());
    QVERIFY(!file.isChanged());
    file.structure()->addNode(Node(1, 2));
    QVERIFY(!file.isNew());
    QVERIFY(file.isChanged());
    QVERIFY(!file.save(dir.filePath("missing/test.xcs")));
    QVERIFY(file.path().isEmpty());
    QVERIFY(file.isChanged());
    QVERIFY(file.save(dir.filePath("test.xcs")));
    QCOMPARE(file.name(), QString("test.xcs"));
    QVERIFY(!file.isChanged());
    file.undoStack()->undo();
    QVERIFY(file.isChanged());

    document opened;
    QVERIFY(!opened.open(dir.filePath("missing.xcs")));
    QVERIFY(opened.open(dir.filePath("test.xcs")));
    QCOMPARE(opened.structure()->node_n(), 1);
    QVERIFY(!opened.isChanged());
    QVERIFY(!opened.isNew());

    // it contains the materials and cross sections of its beams
    document withBeam;
    Structure *tw = withBeam.structure();
    tw->addNode(Node(0, 0));
    tw->addNode(Node(1, 0));
    tw->addBeam(Beam(tw, 0, 1, 0, 0));
    QVERIFY(withBeam.save(dir.filePath("beam.xcs")));
    LIB.addMaterial(LIB.material(0));
    LIB.editMaterial(1, LIB.material(1));
    QVERIFY(!withBeam.isChanged());
    LIB.editMaterial(0, LIB.material(0));
    QVERIFY(withBeam.isChanged());
    QVERIFY(withBeam.save(dir.filePath("beam.xcs")));
    LIB.editCrossSection(0, LIB.crossSection(0));
    QVERIFY(withBeam.isChanged());
    QVERIFY(!opened.isChanged());
    LIB.removeMaterial(1);
}

void tst_structure::units()
{
    // the factors turn SI units into the shown ones
    unitSettings &u = unitSettings::instance();
    const double m2 = 1e4, m4 = 1e8; // in cm2 and cm4
    u.choose(unitSettings::Materials, 2);
    QCOMPARE(u.stress().name, QString("kN/cm\u00b2"));
    QCOMPARE(u.stress().factor, 1e-3 / m2);
    QCOMPARE(u.spring(0).factor, 1e-3 / 100);
    QCOMPARE(u.spring(2).factor, 1e-3);
    u.choose(unitSettings::Materials, 3);
    QCOMPARE(u.stress().name, QString("N/cm\u00b2"));
    QCOMPARE(u.stress().factor, 1 / m2);
    QCOMPARE(u.spring(4).factor, 1. / 100);
    u.choose(unitSettings::Forces, 1);
    QCOMPARE(u.moment().text(2), QString("200.0 Ncm"));
    QCOMPARE(u.force().text(2), QString("2.000 N"));
    u.choose(unitSettings::Forces, 3);
    QCOMPARE(u.moment().text(2), QString("0.200 kNcm"));
    QCOMPARE(u.force().with("/m").text(-12500), QString("-12.50 kN/m"));
    QVERIFY(u.force().isZero(0.1));
    QVERIFY(!u.force().isZero(1));
    u.choose(unitSettings::CrossSections, 1);
    QCOMPARE(u.area().factor, m2);
    QCOMPARE(u.inertia().factor, m4);
    QCOMPARE(u.inertia().name, QString("cm\u2074"));
    const Load moved(Load::forcedDisplacement, 0, 0.002, 0, 0);
    QCOMPARE(loadText(moved), QString("2.000 mm, 0 mm"));
    u.choose(unitSettings::Displacements, 1);
    QCOMPARE(loadText(moved), QString("0.200 cm, 0 cm"));
    const Load rotated(Load::forcedRotation, 0, 0, 0, 0.002);
    QCOMPARE(loadText(rotated), QString("0.115 \u00b0"));
    u.choose(unitSettings::Rotations, 1);
    QCOMPARE(loadText(rotated), QString("0.002 rad"));
    u.choose(unitSettings::Rotations, 2);
    QCOMPARE(loadText(rotated), QString("2.000 mrad"));

    QCOMPARE(u.text(0.12345), QString("0.123"));
    QCOMPARE(u.text(-12.5), QString("-12.50"));
    QCOMPARE(u.text(12345.678), QString("12346"));
    QCOMPARE(u.text(2e7), QString("20000000"));
    QCOMPARE(u.text(-1e-9), QString("0"));
    QCOMPARE(u.text(2e-5, 'g'), QString("2e-05"));
    QCOMPARE(u.text(1e-19, 'g'), QString("0"));

    QCOMPARE(u.shortText(-12.5), QString("-12.5"));
    QCOMPARE(u.shortText(4. / 3), QString("1.333"));
    QCOMPARE(u.shortText(12345.6789), QString("12345.679"));
    QCOMPARE(u.shortText(1e6), QString("1000000"));
    QCOMPARE(u.shortText(2.1e11), QString("2.1e+11"));
    QCOMPARE(u.shortText(1.9432e-5), QString("1.943e-05"));
    QCOMPARE(u.shortText(-0.), QString("0"));
    QCOMPARE(u.shortText(1e-15), QString("0"));
}

/***************
 *   running   *
 ***************/

void tst_structure::mechanism()
{
    // nothing holds the beam in its own direction
    structure s;
    const int a = s.node(0, 0), b = s.node(l, 0);
    s.support(a, false, true, false);
    s.support(b, false, true, false);
    s.beam(a, b);
    s.load(Load::uniformlyDistibutedLoad, 0, vec(0, q));
    QVERIFY(!s.solve());

    // the solver knows what can move, until the structure is changed
    const Steps &steps = s.tw.steps();
    QVERIFY(steps.movable >= 0);
    const Dof u = {b, -1, 0};
    QCOMPARE(steps.dofs[steps.movable], u);
    s.support(a, true, true, false);
    QCOMPARE(steps.movable, -1);
    QVERIFY(s.solve());
    QCOMPARE(steps.movable, -1);
}

void tst_structure::turnedMechanisms_data()
{
    QTest::addColumn<double>("stiffness");
    QTest::newRow("thin") << 1e-4;
    QTest::newRow("normal") << 1.;
    QTest::newRow("thick") << 1e2;
}

void tst_structure::turnedMechanisms()
{
    // at most angles the stiffness against the movement is not 0, but a rounding error
    QFETCH(double, stiffness);
    const QString name = QTest::currentDataTag();
    LIB.addCrossSection(CrossSection(A * stiffness, I * stiffness * stiffness, 0.2, name));
    const int crossSection = LIB.IndexFromCrossSectionByName(name);
    const auto beam = [&](structure &s, int from, int to, bool hinges)
    {
        Beam b(&s.tw, from, to, LIB.IndexFromMaterialByName("steel"), crossSection);
        b.setJoint(Beam::Ml, hinges);
        b.setJoint(Beam::Mr, hinges);
        s.tw.addBeam(b);
    };

    for(int i = 0; i < 500; i++)
    {
        const double rot = 0.0123 + i * 2 * M_PI / 500;

        // slides on its supports
        structure slides(rot);
        for(int j = 0; j < 4; j++)
        {
            slides.support(slides.node(j * (1 + 0.01 * i), 0), false, true, false);
            if(j > 0)
                beam(slides, j - 1, j, false);
        }
        slides.load(Load::nodeLoad, 1, vec(P, P));

        // turns about the point in which the directions of all supports meet
        structure turns(rot);
        for(int j = 0; j < 3; j++)
        {
            const double x = j * (1 + 0.01 * i);
            turns.support(turns.node(x, 0), false, true, false, atan2(5, 2 - x) - M_PI / 2);
            if(j > 0)
                beam(turns, j - 1, j, false);
        }
        turns.load(Load::nodeLoad, 1, vec(P, P));

        // the columns of the lower storey are hinged at both ends
        structure sways(rot);
        for(int j = 0; j < 9; j++)
        {
            sways.node(j % 3 * 5, j / 3 * -3);
            if(j < 3)
                sways.clamp(j);
            else
                beam(sways, j - 3, j, j < 6);
            if(j % 3 > 0 && j > 3)
                beam(sways, j - 1, j, false);
        }
        sways.load(Load::nodeLoad, 8, vec(P, P));

        for(structure *s : {&slides, &turns, &sways})
        {
            QVERIFY2(s->tw.indeterminacy() >= 0, qPrintable(QString::number(rot)));
            QVERIFY2(!s->solve(), qPrintable(QString("rot = %1, u = %2 m").arg(rot).arg(s->tw.uMax())));
            QVERIFY(s->tw.steps().movable >= 0);
        }
    }
}

void tst_structure::almostMechanisms_data()
{
    QTest::addColumn<double>("spring");
    for(double c : {1e-1, 1., 1e3, 1e9, 1e12, 1e20})
        QTest::newRow(qPrintable(QString::number(c))) << c;
}

void tst_structure::almostMechanisms()
{
    // weak springs are enough to hold a structure, and very stiff ones are like a support
    QFETCH(double, spring);
    for(const double &rot : rotations)
    {
        structure s(rot);
        for(int j = 0; j < 3; j++)
            s.node(j * l, 0);
        s.beam(0, 1);
        s.beam(1, 2);
        Support b;
        b.setCx(spring);
        b.setZ(true);
        s.support(0, b);
        s.support(1, false, true, false);
        s.support(2, false, true, false);
        s.load(Load::nodeLoad, 0, vec(P, 0));
        QVERIFY(s.solve());
        const double u = s.displacement(0).x; // the stiffness of the beam has rounding errors
        QVERIFY2(fabs(u * spring / P - 1) < 1e-5, qPrintable(QString("u = %1, expected %2").arg(u).arg(P / spring)));
        NEAR(s.reaction(0).x, -P, 1e3 * FORCE);
    }
}

void tst_structure::examples_data()
{
    QTest::addColumn<QString>("path");
    QTest::addColumn<bool>("stable");
    for(const QString folder : {"stable", "unstable"})
        for(const QFileInfo &file : QDir(EXAMPLES "/" + folder).entryInfoList({"*.xcs"}))
            QTest::newRow(qPrintable(folder + "/" + file.baseName())) << file.filePath() << (folder == "stable");
}

void tst_structure::examples()
{
    QFETCH(QString, path);
    QFETCH(bool, stable);
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    structure s;
    QVERIFY(open(&s.tw, file.readAll()));
    QCOMPARE(s.solve(), stable);
    QCOMPARE(s.tw.steps().movable >= 0, !stable);
    QCOMPARE(s.tw.warnings().isEmpty(), stable);
    if(stable)
        checkResults(s.tw);
}

void tst_structure::damagedFiles_data()
{
    QTest::addColumn<QByteArray>("value");
    for(const char *value : {"", "-1", "1", "7", "1000000", "1e300", "nan", "inf", "x"})
        QTest::newRow(value) << QByteArray(value);
}

// each value of a file is replaced, it is opened and calculated or refused, but does not crash
void tst_structure::damagedFiles()
{
    QFETCH(QByteArray, value);
    QFile file(EXAMPLES "/stable/materials-and-loads.xcs");
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QString data = file.readAll();
    static const QRegularExpression attribute("=\"([^\"]*)\"");
    for(QRegularExpressionMatchIterator i = attribute.globalMatch(data); i.hasNext();)
    {
        const QRegularExpressionMatch m = i.next();
        QString damaged = data;
        damaged.replace(m.capturedStart(1), m.capturedLength(1), value);
        structure s;
        if(open(&s.tw, damaged.toUtf8()))
            s.solve();
    }
}

void tst_structure::unknownMaterial()
{
    structure s;
    s.beam(s.node(0, 0), s.node(1, 0));
    const QByteArray data = save(s.tw);
    structure copy;
    QVERIFY(open(&copy.tw, data));
    for(const QByteArray name : {"material=\"", "crossSection=\""})
    {
        structure damaged;
        QVERIFY(!open(&damaged.tw, QByteArray(data).replace(name, name + "not ")));
    }
}

void tst_structure::oldNames()
{
    // files before version 0.02
    structure s;
    frame(s);
    addSets(s);
    s.tw.addCombination(combination("all", 1, 1.5, 0));
    const QByteArray data = save(s.tw);
    QString old = data;
    const QList<std::pair<QString, QString>> names = {
        {"\"0.02\"", "\"0.01\""},
        {"<loadSet name=\"", "<lschild blsName=\""},
        {"<combination", "<cls"},
        {"</combination", "</cls"},
        {"<support", "<bearing"},
        {"</support", "</bearing"},
        {"<crossSection", "<profile"},
        {" crossSection=", " profile="}};
    for(const auto &[now, before] : names)
    {
        QVERIFY(old.contains(now));
        old.replace(now, before);
    }
    // a load set outside of a combination has a color
    old.replace(QRegularExpression("<lschild blsName=(\"[^\"]*\" color)"), "<bls name=\\1");
    structure copy;
    QVERIFY(open(&copy.tw, old.toUtf8()));
    QCOMPARE(save(copy.tw), data);
}

void tst_structure::beamWithoutLength()
{
    // one node was moved onto the other one
    structure s;
    const int a = s.node(0, 0), b = s.node(l, 0), c = s.node(l, 0);
    s.clamp(a);
    s.beam(a, b);
    s.beam(b, c);
    s.load(Load::nodeLoad, b, vec(0, P));
    QVERIFY(!s.solve());
}

void tst_structure::runsAsThread()
{
    // the way the program uses it
    structure s;
    frame(s);
    everyLoad(s, -1, -1, -1);
    QVERIFY(s.solve());
    const QVector<double> expected = s.results();

    structure t;
    frame(t);
    everyLoad(t, -1, -1, -1);
    Solver *w = new Solver(&t.tw);
    QSignalSpy finished(w, &Solver::calcFinished);
    w->start();
    QVERIFY(finished.wait(10000));
    QVERIFY(t.tw.isCalculated());
    QCOMPARE(difference(t.results(), expected), 0.);
}

void tst_structure::replacedCalculationIsIgnored()
{
    structure s;
    const int a = s.node(0, 0), b = s.node(l, 0);
    s.clamp(a);
    s.beam(a, b);
    s.load(Load::nodeLoad, b, vec(0, P));
    Solver *first = new Solver(&s.tw);
    Solver *second = new Solver(&s.tw);
    first->run();
    first->writeBack();
    QVERIFY(!s.tw.isCalculated());
    second->run();
    second->writeBack();
    QVERIFY(s.tw.isCalculated());
    NEAR(s.displacement(b).z, P * pow(l, 3) / 3 / EI, LENGTH);
}

void tst_structure::closedWhileCalculating()
{
    structure s;
    for(int i = 0; i < 100; i++)
        s.node(i, 0);
    for(int i = 1; i < 100; i++)
        s.beam(i - 1, i);
    s.clamp(0);
    (new Solver(&s.tw))->start(); // deleted with s.tw, a running thread would abort the program
}

void tst_structure::newCalculationStopsTheOldOne()
{
    structure s;
    for(int i = 0; i < 100; i++)
        s.node(i, 0);
    for(int i = 1; i < 100; i++)
        s.beam(i - 1, i);
    s.clamp(0);
    Solver *old = new Solver(&s.tw);
    old->start();
    new Solver(&s.tw);
    QVERIFY(old->isInterruptionRequested() || old->isFinished());

    bool solved = true;
    QScopedPointer<QThread> thread(QThread::create([&]()
                                                   {
        while(!QThread::currentThread()->isInterruptionRequested())
            QThread::yieldCurrentThread();
        quadmatrix<double> a(2);
        a[0][0] = a[1][1] = 1;
        std::vector<std::vector<double>> b(1, std::vector<double>(2)), x;
        solved = solve(a, b, x, 1e-10); }));
    thread->start();
    thread->requestInterruption();
    QVERIFY(thread->wait(10000));
    QVERIFY(!solved);
}

void tst_structure::needsCalculationAfterAChange()
{
    structure s;
    QSignalSpy outdated(&s.tw, &Structure::outdated);
    const auto changed = [&]()
    { return s.tw.needsCalculation() && !outdated.isEmpty(); };
    const auto solve = [&]()
    {
        const bool solved = s.solve();
        outdated.clear();
        return solved;
    };
    frame(s);
    everyLoad(s, -1, -1, -1);
    QVERIFY(changed());
    QVERIFY(solve());
    QVERIFY(!s.tw.needsCalculation());

    s.stack.undo();
    QVERIFY(changed());
    QVERIFY(solve());
    LIB.editMaterial(0, LIB.material(0)); // the library changes the results, too
    QVERIFY(changed());

    for(int i = 0; i < s.tw.node_n(); i++)
        s.support(i, false, false, false);
    QVERIFY(!solve());
    QVERIFY(!s.tw.needsCalculation()); // it would fail again
}

int main(int argc, char **argv)
{
    // the library of materials is saved in the settings: keep away from those of the user
    QTemporaryDir settings;
    qputenv("XDG_CONFIG_HOME", settings.path().toLocal8Bit());
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, settings.path());
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings.path());

    QCoreApplication app(argc, argv);
    if(!settings.isValid() || !QSettings("clazzes.org", "Colin").fileName().startsWith(settings.path()))
    {
        fprintf(stderr, "can't redirect the settings\n");
        return 1;
    }
    tst_structure test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_structure.moc"
