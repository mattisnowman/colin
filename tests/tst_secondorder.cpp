// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests of SecondOrderSolver, the equilibrium of the displaced structure.
 * See tst_structure.cpp for the signs.
 */

#include <QRandomGenerator>

#include "structuretest.h"

class tst_secondorder : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase();
    void criticalLoad_data();
    void criticalLoad();
    void columnUnderItsOwnWeight();
    void rigidColumn();
    void slenderTie();
    void normalForceAndLineLoad_data();
    void normalForceAndLineLoad();
    void splitBeams();
    void displacedShape_data();
    void displacedShape();
    void combinations();
};

void tst_secondorder::initTestCase()
{
    openLibrary();
    LIB.addCrossSection(CrossSection(200, 8e-5, 0.4, "stiff 1"));
    LIB.addCrossSection(CrossSection(200, 8e-4, 0.4, "stiff 2"));
    LIB.addCrossSection(CrossSection(1e4, 1e3, 0.4, "rigid"));
}

void tst_secondorder::criticalLoad_data()
{
    QTest::addColumn<int>("right"); // Support::form of the right end, the left one is clamped
    QTest::addColumn<bool>("clamped");
    QTest::addColumn<double>("factor"); // Ncr = factor * EI / l^2, negative for tension
    QTest::addColumn<QList<int>>("joints");
    QTest::newRow("free end") << 0 << true << M_PI * M_PI / 4 << QList<int>();
    QTest::newRow("pinned at both ends") << int(Support::Z) << false << M_PI * M_PI << QList<int>();
    QTest::newRow("clamped and pinned") << int(Support::Z) << true << 20.190728556 << QList<int>();
    QTest::newRow("clamped at both ends") << int(Support::ZPhi) << true << 4 * M_PI * M_PI << QList<int>();
    QTest::newRow("the clamped end can move") << int(Support::Phi) << true << M_PI * M_PI << QList<int>();
    // eps * tan(eps) = -1 and eps * tanh(eps) = 1, it also buckles in tension
    QTest::newRow("shear hinge, compression") << int(Support::Z) << true << 7.83096446124 << QList<int>({Beam::Qr});
    QTest::newRow("shear hinge, tension") << int(Support::Z) << true << -1.43922883989 << QList<int>({Beam::Qr});
    QTest::newRow("both hinges are like a free end") << int(Support::ZPhi) << true << M_PI * M_PI / 4 << QList<int>({Beam::Qr, Beam::Mr});
}

void tst_secondorder::criticalLoad()
{
    QFETCH(int, right);
    QFETCH(bool, clamped);
    QFETCH(double, factor);
    QFETCH(QList<int>, joints);
    const double Ncr = factor * EI / l / l;
    for(const double &alpha : {0.9, 2., 4.})
    {
        structure s;
        s.support(s.node(0, 0), true, true, clamped);
        s.support(s.node(l, 0), false, right & Support::Z, right & Support::Phi);
        s.beam(0, 1);
        for(int joint : joints)
            s.tw.setJoint(0, joint, true);
        s.load(Load::nodeLoad, 1, vec(-Ncr / alpha, 0));
        s.tw.setSecondOrder(true);
        QCOMPARE(s.solve(), alpha > 1);
        NEAR(s.tw.steps().alphaCr, alpha, 1e4);
    }
}

// the normal force changes along the beams, Greenhill: q * l^3 / EI = 7.8373
void tst_secondorder::columnUnderItsOwnWeight()
{
    const int parts = 10;
    structure s;
    s.clamp(s.node(0, 0));
    for(int i = 0; i < parts; i++)
    {
        s.node(0, -l * (i + 1) / parts);
        s.beam(i, i + 1);
        s.load(Load::uniformlyDistibutedLoad, i, vec(0, 7.8373 * EI / l / l / l / 2));
    }
    s.tw.setSecondOrder(true);
    QVERIFY(s.solve());
    QVERIFY(fabs(s.tw.steps().alphaCr - 2) < 0.01);
}

// the spring at its foot is so soft that the column does not bend: Ncr = c / l
void tst_secondorder::rigidColumn()
{
    const double c = 1e-6 * EI / l;
    structure s;
    Support foot;
    foot.setFixed(Load::X, true);
    foot.setFixed(Load::Z, true);
    foot.setC(Load::Phi, c);
    s.support(s.node(0, 0), foot, 0);
    s.node(0, -l);
    s.beam(0, 1);
    s.load(Load::nodeLoad, 1, vec(1, c / l / 2));
    s.tw.setSecondOrder(true);
    QVERIFY(s.solve());
    NEAR(s.tw.steps().alphaCr, 2, 1e4);
    NEAR(fabs(s.reaction(0).phi), 2 * l, 1e4); // twice the moment of first-order theory
}

// with 100 times the loads its cosh is too big for a double
void tst_secondorder::slenderTie()
{
    structure s;
    s.clamp(s.node(0, 0));
    s.node(l, 0);
    s.beam(0, 1);
    const double N = 1e6 * EI / l / l;
    s.load(Load::nodeLoad, 1, vec(N, 0));
    s.load(Load::uniformlyDistibutedLoad, 0, vec(0, q));
    s.tw.setSecondOrder(true);
    QVERIFY(s.solve());
    QVERIFY(std::isinf(s.tw.steps().alphaCr));

    // the equilibrium of the whole beam
    const BeamResult &b = s.beamResult(0);
    NEAR(b.Q(0), q * l, FORCE);
    NEAR(b.M(0), N * b.w(l) - q * l * l / 2, FORCE);
    NEAR(b.M(l), 0, FORCE);
}

void tst_secondorder::normalForceAndLineLoad_data()
{
    QTest::addColumn<double>("eps"); // l * sqrt(|N| / EI)
    QTest::addColumn<bool>("tension");
    for(const double &eps : {0.01, 0.5, 2., 3.1})
        for(bool tension : {false, true})
            QTest::addRow("%s, eps = %g", tension ? "tension" : "compression", eps) << eps << tension;
    QTest::newRow("a cable") << 60. << true;
}

void tst_secondorder::normalForceAndLineLoad()
{
    QFETCH(double, eps);
    QFETCH(bool, tension);
    const double N = (tension ? 1 : -1) * eps * eps * EI / l / l;
    structure s;
    s.support(s.node(0, 0), true, true, false);
    s.support(s.node(l, 0), false, true, false);
    s.beam(0, 1);
    s.load(Load::uniformlyDistibutedLoad, 0, vec(0, q));
    s.load(Load::nodeLoad, 1, vec(N, 0));
    s.tw.setSecondOrder(true);
    QVERIFY(s.solve());

    const double c = tension ? 1 / cosh(eps / 2) : 1 / cos(eps / 2);
    const double M = q * EI / N * (1 - c), w = (q * l * l / 8 - M) / N;
    const double accuracy = eps < 0.1 ? 1e4 : 1; // of the formula, not of Colin
    const BeamResult &b = s.beamResult(0);
    NEAR(b.M(l / 2), M, accuracy * fabs(M));
    NEAR(b.w(l / 2), w, accuracy * fabs(w));
    NEAR(s.tw.mMax(), fabs(M), accuracy * fabs(M));
    NEAR(s.reaction(0).z, -q * l / 2, FORCE);
}

// the solution is exact, so nodes in the middle of the beams change nothing
void tst_secondorder::splitBeams()
{
    QVector<double> results[2];
    for(int split = 0; split < 2; split++)
    {
        structure s;
        const QPointF corners[] = {{0, 0}, {0, -4}, {6, -4}, {6, 0}};
        for(const QPointF &p : corners)
            s.node(p.x(), p.y());
        s.clamp(0);
        s.support(3, true, true, false);
        QList<QList<int>> parts;
        for(int i = 0; i < 3; i++)
        {
            const QPointF m = (corners[i] + corners[i + 1]) / 2;
            const int middle = split ? s.node(m.x(), m.y()) : i + 1;
            parts.append({s.beam(i, middle, i == 1 ? int(Beam::Ml) : -1, i == 1 ? 1e7 : 0)});
            if(split)
                parts.last().append(s.beam(middle, i + 1));
        }
        s.load(Load::nodeLoad, 1, vec(-2e5, 1e6));
        s.load(Load::nodeLoad, 2, vec(2e5, 5e5));
        // linear loads on the horizontal beam, which is in tension, and on the right column
        for(int i : {1, 2})
        {
            const vec load = i == 1 ? vec(0, 1e4) : vec(1e4, 0);
            s.load(Load::increasingLinearLoad, parts[i][0], split ? load : load * 2);
            if(split)
            {
                s.load(Load::uniformlyDistibutedLoad, parts[i][1], load);
                s.load(Load::increasingLinearLoad, parts[i][1], load);
            }
        }
        for(const int &b : parts[0])
        {
            s.load(Load::uniformlyDistibutedLoad, b, vec(5e3, 0));
            s.load(Load::tempDiffrence, b, vec(0, gT));
        }
        s.tw.setSecondOrder(true);
        QVERIFY(s.solve());
        results[split] << s.tw.steps().alphaCr / 100;
        for(int i = 0; i < 4; i++)
            results[split] << s.displacement(i).x / LENGTH << s.displacement(i).phi / LENGTH;
        for(int i = 0; i < 3; i++)
        {
            const double length = QLineF(corners[i], corners[i + 1]).length();
            for(int k = 0; k <= 8; k++)
            {
                const bool second = split && k > 4;
                const BeamResult &b = s.beamResult(parts[i][second ? 1 : 0]);
                const double x = length * k / 8 - (second ? length / 2 : 0);
                results[split] << b.M(x) / FORCE << b.Q(x) / FORCE << b.w(x) / LENGTH << b.phi(x) / LENGTH;
            }
        }
    }
    QVERIFY2(difference(results[0], results[1]) < 1e-6, qPrintable(QString::number(difference(results[0], results[1]))));
}

/* First-order theory for the displaced structure: the shape that a calculation
 * gives is drawn and calculated again until it stays the same. This needs
 * neither the formulas nor the matrices of second-order theory.
 *
 * Both are only equal for small displacements, but the normal forces have to be
 * large. So set 0 has loads that only cause normal forces, in beams that are very
 * stiff along their axis, and set 1 small ones of every kind, without a scale. */
static void randomStructure(structure &s, int seed)
{
    QRandomGenerator random(seed);
    const auto between = [&](double from, double to)
    { return from + (to - from) * random.generateDouble(); };
    const auto oneOf = [&](int n)
    { return random.bounded(n) == 0; };

    addSets(s);
    const int nodes = 3 + random.bounded(3);
    for(int n = 0; n < nodes; n++)
        s.node(n / 2 * l + between(-1, 1), n % 2 * -l + between(-1, 1));
    for(int n = 0; n < nodes; n++)
    {
        Support b;
        for(int i = 0; i < 3; i++)
            if(oneOf(n == 0 ? 1 : 3) && !(i == Load::Phi && oneOf(2)))
                b.setFixed(i, true);
            else if(oneOf(6))
                b.setC(i, between(1, 10) * (i == Load::Phi ? EI / l : EI / l / l / l));
        if(b.form() == Support::NoBear)
            continue;
        s.support(n, b, oneOf(2) ? between(-3, 3) : 0);
        s.load(Load::forcedDisplacement, n, vec(between(-l, l), between(-l, l)), 1);
        s.load(Load::forcedRotation, n, vec(0, 0, between(-1, 1)), 1);
    }

    const char *materials[] = {"steel", "timber", "concrete"}, *crossSections[] = {"stiff 1", "stiff 2", "stiff 2"};
    for(int right = 1; right < nodes; right++)
        for(int left = qMax(0, right - 2); left < right; left++)
        {
            if(left < right - 1 && oneOf(2))
                continue;
            const int i = random.bounded(3);
            const bool turned = oneOf(2);
            Beam b(&s.tw, turned ? right : left, turned ? left : right, LIB.IndexFromMaterialByName(materials[i]), LIB.IndexFromCrossSectionByName(crossSections[i]));
            const double EI = b.E() * b.I();
            double N = between(-1, 1) * EI / l / l;
            const double stiffness[] = {b.E() * b.A() / l, 10 * EI / l / l / l, 10 * EI / l};
            for(int j = 0; j < 6; j++)
            {
                // with both, the shear hinge would turn with the beam in the displaced shape, but with the node in Colin
                if(!oneOf(6) || (j % 3 == Beam::Ml && b.joint(j - 1)))
                    continue;
                b.setJoint(j, true);
                if(oneOf(2))
                    b.setSpring(j, between(0.1, 1) * stiffness[j % 3]);
                else if(j % 3 == Beam::Nl)
                    N = 0;
            }
            const int n = s.tw.addBeam(b);

            // in balance with the normal force
            const vec p = vec(N, 0).from(s.tw.beam(n).angle());
            s.load(Load::nodeLoad, b.leftNodeI(), vec(-p.x, -p.z), 0);
            s.load(Load::nodeLoad, b.rightNodeI(), p, 0);

            for(const auto typ : {Load::uniformlyDistibutedLoad, Load::increasingLinearLoad, Load::decreasingLinearLoad})
                if(oneOf(3))
                    s.load(typ, n, vec(between(-1, 1), between(-1, 1)) * (20 * EI / l / l), 1);
            for(const auto typ : {Load::doubleLoadLeft, Load::doubleLoadRight})
                s.load(typ, n, vec(between(-1, 1), between(-1, 1)) * (EI / l), 1);
            for(const auto typ : {Load::doubleMomentLeft, Load::doubleMomentRight})
                s.load(typ, n, vec(0, 0, between(-1, 1) * EI), 1);
            if(oneOf(3))
                s.load(Load::tempDiffrence, n, vec(0, between(-1, 1) / b.aT()), 1);
            if(oneOf(3))
                s.load(Load::tempChange, n, vec(between(-1, 1) / b.aT(), 0), 1);
        }
    for(int n = 0; n < nodes; n++)
    {
        s.load(Load::nodeLoad, n, vec(between(-1, 1), between(-1, 1)) * (EI / l), 1);
        s.load(Load::moment, n, vec(0, 0, between(-1, 1) * EI), 1);
    }
}

// the points of a beam where the results are compared, more at its ends
static QList<double> cuts(double length)
{
    const int pieces = 12;
    QList<double> x;
    for(int i = 0; i <= pieces; i++)
        x << length * (1 - cos(M_PI * i / pieces)) / 2;
    return x;
}

void tst_secondorder::displacedShape_data()
{
    QTest::addColumn<int>("seed");
    for(int seed = 0; seed < 60; seed++)
    {
        structure s;
        randomStructure(s, seed);
        s.tw.addCombination(combination("small", 0, 1, 0));
        if(s.solve())
            QTest::addRow("structure %d", seed) << seed;
    }
}

void tst_secondorder::displacedShape()
{
    QFETCH(int, seed);
    // the factors of the sets
    double critical, small;
    {
        structure s;
        randomStructure(s, seed);
        s.tw.addCombination(combination("small", 0, 1, 0));
        QVERIFY(s.solve());
        small = 3e-8 * l / s.tw.uMax();
        s.tw.removeCombination(0);
        s.tw.addCombination(combination("tension and compression", 100, 0, 0));
        s.tw.addCombination(combination("the other way round", -100, 0, 0));
        s.tw.setSecondOrder(true);
        s.solve();
        critical = 100 * s.tw.steps(s.tw.criticalCombination()).alphaCr;
    }
    for(double factor : {critical / 4, -critical / 4})
    {
        structure s, d;
        for(structure *x : {&s, &d})
        {
            randomStructure(*x, seed);
            x->tw.addCombination(combination("c", factor, small, 0));
        }
        s.tw.setSecondOrder(true);
        QVERIFY(s.solve());

        // the same structure with short beams
        QList<QList<int>> parts;
        for(int b = 0; b < s.tw.beam_n(); b++)
        {
            const QLineF line = s.tw.beam(b).toQLineF();
            QList<double> xs = cuts(1);
            parts.append({b});
            for(int i = xs.size() - 2; i > 0; i--)
            {
                d.tw.splitBeams({b}, line.pointAt(xs[i]));
                parts.last().insert(1, d.tw.beam_n() - 1);
            }
        }
        // A shear hinge moves the end of the beam away from its node. It gets another
        // node there, connected by two rigid beams along a detour.
        QList<QPair<int, int>> moving; // short beam and joint
        for(int b = 0; b < s.tw.beam_n(); b++)
            for(int j : {Beam::Ql, Beam::Qr})
            {
                if(!s.tw.beam(b).joint(j))
                    continue;
                const bool left = j == Beam::Ql;
                Beam part(d.tw.beam(left ? parts.at(b).first() : parts.at(b).last()));
                const int node = left ? part.leftNodeI() : part.rightNodeI();
                const QLineF line = s.tw.beam(b).toQLineF();
                const QPointF at = left ? line.p1() : line.p2(), far = line.pointAt(left ? -1 : 2);
                const int detour = d.node(far.x(), far.y()), end = d.node(at.x(), at.y());
                for(int from : {node, end})
                    d.tw.addBeam(Beam(&d.tw, from, detour, LIB.IndexFromMaterialByName("steel"), LIB.IndexFromCrossSectionByName("rigid")));
                left ? part.setLeftNode(end) : part.setRightNode(end);
                moving.append({left ? parts.at(b).first() : parts.at(b).last(), j});
                d.tw.editBeam(moving.last().first, part);
            }
        QPolygonF straight;
        for(int n = 0; n < d.tw.node_n(); n++)
            straight << d.tw.node(n).toQPointF();

        int step = 0;
        for(double moved = INFINITY; moved > 1e-10 * l;)
        {
            QVERIFY(d.solve() && step++ < 50);
            QPolygonF displaced = straight;
            for(int n = 0; n < straight.size(); n++)
                displaced[n] += QPointF(d.nodeResult(n).u, d.nodeResult(n).w);
            for(const auto &[part, joint] : moving)
            {
                const Beam &beam = d.tw.beam(part);
                const bool left = joint == Beam::Ql;
                const double x = left ? 0 : beam.l();
                const int n = left ? beam.leftNodeI() : beam.rightNodeI();
                const vec v = vec(d.beamResult(part).u(x), d.beamResult(part).w(x)).from(beam.angle());
                displaced[n] = straight.at(n) + QPointF(v.x, v.z);
            }
            moved = 0;
            for(int n = 0; n < straight.size(); n++)
            {
                Node node(d.tw.node(n));
                moved = qMax(moved, QLineF(node.toQPointF(), displaced.at(n)).length());
                node.setX(displaced.at(n).x());
                node.setZ(displaced.at(n).y());
                d.tw.editNode(n, node);
            }
        }
        QVERIFY(d.solve());

        // N, Q, M, the displacements and the rotation in the middle of all short beams
        double difference[5] = {}, biggest[5] = {};
        for(int b = 0; b < parts.size(); b++)
        {
            const Beam &beam = s.tw.beam(b);
            const QList<double> xs = cuts(beam.l());
            for(int i = 0; i < parts.at(b).size(); i++)
            {
                const double x = (xs[i] + xs[i + 1]) / 2;
                const Beam &part = d.tw.beam(parts.at(b).at(i));
                const BeamResult &r = s.beamResult(b), &e = d.beamResult(parts.at(b).at(i));
                const double m = part.l() / 2;
                // nothing is bigger than the maximum
                QVERIFY(fabs(r.Q(x)) < 1.000001 * r.maxAbs(&BeamResult::Q, r.extremesQ, beam.l()));
                QVERIFY(fabs(r.M(x)) < 1.000001 * r.maxAbs(&BeamResult::M, r.extremesM, beam.l()));
                const vec v = vec(e.u(m), e.w(m)).to(beam.angle() - part.angle());
                const double actual[] = {r.N(x), r.Q(x), r.M(x), r.u(x), r.w(x), r.phi(x)}, expected[] = {e.N(m), e.Q(m), e.M(m), v.x, v.z, e.phi(m)};
                for(int f = 0; f < 6; f++)
                {
                    const int kind = f < 4 ? f : f - 1; // u and w belong together
                    difference[kind] = qMax(difference[kind], fabs(actual[f] - expected[f]));
                    biggest[kind] = qMax(biggest[kind], fabs(expected[f]));
                }
            }
        }
        // the single step of second-order theory does not see that the normal forces change a bit
        for(int f = 0; f < 5; f++)
            QVERIFY2(difference[f] < 0.02 * biggest[f], qPrintable(QString("%1 differs by %2 %").arg(QStringList({"N", "Q", "M", "u", "phi"}).at(f)).arg(100 * difference[f] / biggest[f])));
    }
}

// twice the loads are more than twice the moment
void tst_secondorder::combinations()
{
    structure s;
    s.clamp(s.node(0, 0));
    s.node(l, 0);
    s.beam(0, 1);
    s.tw.addLoadSet(LoadSet("G"));
    s.load(Load::nodeLoad, 1, vec(-EI / l / l, 1e3), 0);
    for(int i = 0; i < 4; i++)
    {
        s.tw.addCombination(Combination(QString::number(i)));
        s.tw.addLoadSetToCombination(i, 0, i + 1);
    }
    s.tw.setSecondOrder(true);
    QVERIFY(!s.solve()); // 3 and 4 > pi^2 / 4
    QCOMPARE(s.tw.criticalCombination(), 3);

    s.tw.removeCombination(3);
    s.tw.removeCombination(2);
    QVERIFY(s.solve());
    for(int i = 0; i < 2; i++)
        NEAR(s.tw.result(i)->beams[0]->M(0), -1e3 * (i + 1) * l * tan(sqrt(i + 1)) / sqrt(i + 1), FORCE);
}

int main(int argc, char **argv)
{
    tst_secondorder test;
    return runTest(&test, argc, argv);
}

#include "tst_secondorder.moc"
