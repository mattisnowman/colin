// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef STRUCTURETEST_H
#define STRUCTURETEST_H

#include <QtTest>
#include <QSettings>
#include <QTemporaryDir>
#include <QUndoStack>

#include <cmath>
#include <cstdio>

#include "secondordersolver.h"
#include "structure.h"
#include "undocommandmaker.h"

/* To describe structures and to calculate them, for all tests of the solver */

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
    vec operator*(double f) const { return vec(x * f, z * f, phi * f); }
};

// N, Q, M, u, w and phi along a beam
inline QVector<double> functions(const BeamResult &b, double length)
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
        Solver *w = newSolver(&tw); // deleted by writeBack() or with tw
        w->run();
        w->writeBack();
        return tw.isCalculated();
    }

    // of the first active combination
    const NodeResult &nodeResult(int n) const { return tw.activeResults().first()->nodes.at(n); }
    const BeamResult &beamResult(int n) const { return *tw.activeResults().first()->beams.at(n); }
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

inline double difference(const QVector<double> &a, const QVector<double> &b)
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

inline Combination combination(const QString &name, double f0, double f1, double f2)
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

inline void addSets(structure &s)
{
    for(int i = 0; i < 3; i++)
        s.tw.addLoadSet(LoadSet(QString("set %1").arg(i)));
}

inline void openLibrary()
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

    LIB.addMaterial(Material(1.1e10, 5e-6, 500, "timber"));
    LIB.addMaterial(Material(3.1e10, 1e-5, 2500, "concrete"));
    LIB.addCrossSection(CrossSection(8e-2, 1.07e-3, 0.4, "20/40"));
    LIB.addCrossSection(CrossSection(0.12, 9e-4, 0.3, "30/40"));
}

inline int runTest(QObject *test, int argc, char **argv)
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
    return QTest::qExec(test, argc, argv);
}

#endif // STRUCTURETEST_H
