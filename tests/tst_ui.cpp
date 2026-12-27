// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Uses the window of Colin like a user: with clicks and keys, and looks at the
 * structure afterwards.
 */

#include <QColorDialog>
#include <QScrollBar>

#include "document.h"
#include "loadvalue.h"
#include "mainwindow.h"
#include "matrixview.h"
#include "shortcutsettings.h"
#include "uitest.h"

// reads one value of the structure, for the tables of the tests
using reader = QVariant (*)(const Structure &);
Q_DECLARE_METATYPE(reader)

class tst_ui : public QObject
{
    Q_OBJECT

public:
    static void initMain() { uiTest::initMain(); }

private:
    enum list // of the tree
    {
        nodes,
        beams,
        loads,
        temperatures,
        displacements,
        loadSets,
        combinations
    };

    MainWindow *window;

    filePage *page() const { return static_cast<filePage *>(static_cast<QStackedWidget *>(window->centralWidget())->currentWidget()); }
    const Structure &structure() const { return *page()->doc()->structure(); }
    viewport *view() const { return page()->viewports()->findChild<viewport *>(); }

    static void trigger(const QString &action) { shortcutSettings::instance().action(action)->trigger(); }

    void click(const QPointF &meters) { QTest::mouseClick(view(), Qt::LeftButton, {}, view()->globalMatrix().map(meters).toPoint()); }

    QAbstractButton *panelButton(const QString &tool, const QString &name) const { return uiTest::panelButton(window, shortcutSettings::instance().action(tool), name); }

    const QStringList snaps = {"grid", "nodes", "crossings", "middle of beams", "beams", "orthogonal", "orthogonal to beams"};
    void setSnap(const QString &to, bool on) const
    {
        QAbstractButton *button = panelButton("snap", to);
        if(button->isChecked() != on)
            button->click();
    }

    void drag(const QPointF &from, const QPointF &to) // meters
    {
        const QTransform toPixels = view()->globalMatrix();
        uiTest::drag(view(), toPixels.map(from).toPoint(), toPixels.map(to).toPoint());
    }

    void draw(const QString &tool, const QList<QPointF> &clicks)
    {
        trigger(tool);
        for(const QPointF &p : clicks)
            click(p);
        trigger("move");
    }

    void drawBeamWithLoads()
    {
        draw("beams", {{0, 2}, {4, 2}});
        draw("supports", {{0, 2}, {4, 2}});
        panelButton("loads", "load on node")->click();
        draw("loads", {{0, 2}, {0, 1}, {4, 2}, {4, 1}});
        QCOMPARE(structure().beam_n(), 1);
        QCOMPARE(structure().load_n(), 2);
    }

    // one object of each kind with all its parts, load i has the type i
    void addEverything()
    {
        Structure *tw = page()->doc()->structure();
        for(const QPointF &p : {QPointF(0, 0), QPointF(5, 0), QPointF(5, 3)})
            tw->addNode(Node(p.x(), p.y()));
        tw->setSupport(0, Support(Colin::drawSupportHVM));
        tw->addBeam(Beam(tw, 0, 1, 0, 0));
        tw->addBeam(Beam(tw, 1, 2, 0, 0));
        tw->addLoadSet(LoadSet("dead"));
        tw->addLoadSet(LoadSet("live"));
        Combination both("both");
        both.addLoadSet(0, 1);
        both.addLoadSet(1, 1.5);
        tw->addCombination(both);
        for(int i = 0; i < loadNames().size(); i++)
        {
            Load l(Load::form(i), 0, 0, 0, 0);
            for(const Load::component c : {Load::X, Load::Z, Load::Phi})
                l.setValue(c, l.has(c) ? 1 : 0);
            tw->addLoad(l);
        }
    }

    // two beams that cross at (12/7, 6/7), and node 4 beside the grid
    void addCrossingBeams()
    {
        Structure *tw = page()->doc()->structure();
        for(const QPointF &p : {QPointF(0, 0), QPointF(5, 2.5), QPointF(0, 2), QPointF(3, 0), QPointF(4.4, 3.3)})
            tw->addNode(Node(p.x(), p.y()));
        tw->addBeam(Beam(tw, 0, 1, 0, 0));
        tw->addBeam(Beam(tw, 2, 3, 0, 0));
    }

    // {list, row, column}, or {list, row, part, column} for the rows below an object
    QModelIndex cell(const QList<int> &path) const
    {
        const QAbstractItemModel *model = page()->tree()->model();
        QModelIndex row;
        for(int i = 0; i < path.size() - 1; i++)
            row = model->index(path.at(i), 0, row);
        return row.siblingAtColumn(path.last());
    }

    // clicks on a cell of the tree
    QWidget *openCell(const QModelIndex &cell)
    {
        uiTest::activate(window);
        treeView *tree = page()->tree();
        tree->scrollTo(cell); // also opens its object
        QTest::mouseClick(tree->viewport(), Qt::LeftButton, {}, tree->visualRect(cell).center());
        return tree->indexWidget(cell);
    }

    // the cell stays open
    void write(const QModelIndex &cell, const QString &text) { uiTest::type(openCell(cell), text); }

    void enter(const QModelIndex &cell, const QString &text) { uiTest::enter(openCell(cell), text); }

    // the list with the loads of this type
    static list listOf(const Load &l) { return l.isTemperature() ? temperatures : (l.isDisplacement() ? displacements : loads); }

    // the new value is one step of undo
    void enterAndUndo(const QModelIndex &cell, const QString &text, reader read, const QVariant &expected)
    {
        const QUndoStack *undo = page()->doc()->undoStack();
        const int steps = undo->index();
        const QVariant before = read(structure());
        QVERIFY(before != expected);
        enter(cell, text);
        QCOMPARE(read(structure()), expected);
        QCOMPARE(undo->index(), steps + 1);
        trigger("undo");
        QCOMPARE(read(structure()), before);
        trigger("redo");
        QCOMPARE(read(structure()), expected);
    }

    // does the action and answers its file dialog
    void withFile(const QString &action, const QString &path)
    {
        uiTest::chooseFile(path);
        trigger(action);
    }

private slots:
    void initTestCase()
    {
        window = new MainWindow;
        window->resize(1280, 800);
        window->show();
        LIB.addMaterial(Material(1.1e10, 5e-6, 420, "timber"));
        LIB.addCrossSection(CrossSection(5.38e-3, 8.356e-5, 0.3, "IPE 300"));
    }

    void cleanupTestCase() { delete window; }

    void cleanup() { window->grab(); } // everything can be painted

    void init()
    {
        uiTest::activate(window);
        for(const QString &to : snaps)
            setSnap(to, true);
        trigger("new");
    }

    void drawStructure()
    {
        drawBeamWithLoads();
        QCOMPARE(structure().node_n(), 2);
        QCOMPARE(structure().node(1).toQPointF(), QPointF(4, 2));
        QVERIFY(structure().node(1).hasSupport());
        QVERIFY(structure().load(0).Pz() > 0);
        QCOMPARE(structure().load(0).Px(), 0.);
    }

    void drawLoad_data()
    {
        QTest::addColumn<QString>("tool");
        QTest::addColumn<QList<QPointF>>("clicks");
        QTest::addColumn<Load::form>("type");
        QTest::addColumn<int>("at");
        QTest::addColumn<Load::component>("component"); // the only one that is not 0

        const QList<QPointF> onNode = {{4, 2}, {4, 1}}, onBeam = {{1, 2}, {1, 1}}, left = {{0.2, 2}, {0, 1}}, right = {{3.8, 2}, {4, 1}};
        const auto add = [](const QString &tool, const QList<QPointF> &clicks, Load::form type, int at, Load::component c)
        { QTest::addRow("%s %g", qPrintable(tool), clicks.first().x()) << tool << clicks << type << at << c; };
        add("load on node", onNode, Load::nodeLoad, 1, Load::Z);
        add("moment", {{4, 2}, {3, 2}}, Load::moment, 1, Load::Phi);
        add("uniform load", onBeam, Load::uniformlyDistibutedLoad, 0, Load::Z);
        add("increasing load", onBeam, Load::increasingLinearLoad, 0, Load::Z);
        add("decreasing load", onBeam, Load::decreasingLinearLoad, 0, Load::Z);
        add("double force", left, Load::doubleLoadLeft, 0, Load::Z);
        add("double force", right, Load::doubleLoadRight, 0, Load::Z);
        add("double moment", left, Load::doubleMomentLeft, 0, Load::Phi);
        add("double moment", right, Load::doubleMomentRight, 0, Load::Phi);
        add("forced displacement", onNode, Load::forcedDisplacement, 1, Load::Z);
        add("forced rotation", onNode, Load::forcedRotation, 1, Load::Phi);
    }

    void drawLoad()
    {
        QFETCH(QString, tool);
        QFETCH(QList<QPointF>, clicks);
        QFETCH(Load::form, type);
        QFETCH(int, at);
        QFETCH(Load::component, component);
        draw("beams", {{0, 2}, {4, 2}});
        const int steps = page()->doc()->undoStack()->index();
        panelButton("loads", tool)->click();
        draw("loads", clicks);
        QCOMPARE(structure().load_n(), 1);
        const Load l = structure().load(0);
        QCOMPARE(l.typ(), type);
        QCOMPARE(l.at(), at);
        for(const Load::component c : {Load::X, Load::Z, Load::Phi})
            QCOMPARE(l.value(c) != 0, c == component);
        if(l.isDouble()) // with a hinge at its end of the beam
            QVERIFY(structure().beam(0).joint(component + (l.isLeft() ? 0 : 3)));
        if(l.isDisplacement()) // with a support
            QVERIFY(structure().node(1).support().fixed(component));
        QCOMPARE(page()->doc()->undoStack()->index(), steps + 1);
        trigger("undo");
        QCOMPARE(structure().load_n(), 0);
        trigger("redo");
        QCOMPARE(structure().load(0).value(component), l.value(component));

        structure().calculateShapes();
        if(structure().load(0).shape().isEmpty()) // no handle for the mouse
            return;
        const QPointF handle = structure().load(0).hotSpot();
        drag(handle, handle + QPointF(0.5, -0.5));
        QCOMPARE(structure().load(0).typ(), type);
        QVERIFY(structure().load(0).value(component) != l.value(component));
        trigger("undo");
        QCOMPARE(structure().load(0).value(component), l.value(component));
    }

    void drawTemperature()
    {
        draw("beams", {{0, 2}, {4, 2}});
        panelButton("loads", "temperature")->click();
        click({1, 2});
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Up);
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Return);
        click({1, 2});
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Right); // the difference
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Down);
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Return);
        QCOMPARE(structure().load_n(), 2);
        QCOMPARE(structure().load(0).typ(), Load::tempChange);
        QCOMPARE(structure().load(0).Px(), 30.);
        QCOMPARE(structure().load(1).typ(), Load::tempDiffrence);
        QCOMPARE(structure().load(1).Pz(), 10.);
        trigger("move");
    }

    void snapNode_data()
    {
        QTest::addColumn<QString>("tool");
        QTest::addColumn<QList<QPointF>>("clicks"); // the last one is beside the expected point
        QTest::addColumn<QPointF>("expected");
        QTest::addColumn<int>("newNodes");
        QTest::addColumn<int>("newBeams");
        QTest::newRow("nodes") << "nodes" << QList<QPointF>{{4.46, 3.24}} << QPointF(4.4, 3.3) << 0 << 0;
        QTest::newRow("crossings") << "nodes" << QList<QPointF>{{1.75, 0.8}} << QPointF(12 / 7., 6 / 7.) << 1 << 2;
        QTest::newRow("middle of beams") << "nodes" << QList<QPointF>{{2.55, 1.2}} << QPointF(2.5, 1.25) << 1 << 1;
        QTest::newRow("beams") << "nodes" << QList<QPointF>{{3.47, 1.81}} << QPointF(3.5, 1.75) << 1 << 1;
        QTest::newRow("grid") << "nodes" << QList<QPointF>{{1.05, 4.06}} << QPointF(1, 4) << 1 << 0;
        QTest::newRow("orthogonal") << "beams" << QList<QPointF>{{4.4, 3.3}, {4.46, 5.25}} << QPointF(4.4, 5.3) << 1 << 1;
        // a beam across the first one, 2 m long
        QTest::newRow("orthogonal to beams") << "beams" << QList<QPointF>{{5, 2.5}, {4.15, 4.33}} << QPointF(5 - 2 / sqrt(5), 2.5 + 4 / sqrt(5)) << 1 << 1;
    }

    void snapNode()
    {
        QFETCH(QString, tool);
        QFETCH(QList<QPointF>, clicks);
        QFETCH(QPointF, expected);
        QFETCH(int, newNodes);
        QFETCH(int, newBeams);
        const QString kind = QTest::currentDataTag();
        addCrossingBeams();
        const int nodes = structure().node_n(), beams = structure().beam_n();
        const double tolerance = kind == "beams" ? 0.02 : 1e-9; // along the beam it is where the mouse is
        const auto snapped = [&]
        {
            draw(tool, clicks);
            const bool ok = structure().node_n() == nodes + newNodes && structure().beam_n() == beams + newBeams &&
                            structure().nearestNode(expected, tolerance) > -1;
            while(structure().node_n() > nodes || structure().beam_n() > beams)
                trigger("undo");
            return ok;
        };
        QVERIFY(snapped());
        setSnap(kind, false);
        QVERIFY(!snapped());
        setSnap(kind, true);
        trigger("snap"); // nothing at all
        const bool off = !snapped();
        trigger("snap");
        QVERIFY(off);
    }

    void snapLoad_data()
    {
        QTest::addColumn<QString>("tool");
        QTest::addColumn<QList<QPointF>>("clicks");
        QTest::addColumn<QPointF>("direction"); // of the force, null for a moment
        // one step of the grid is 2 m on the screen, 1.7 m for a rotation
        const auto add = [](const char *name, const QString &tool, const QPointF &first, const QPointF &second, const QPointF &direction = {})
        { QTest::newRow(name) << tool << QList<QPointF>{first, second} << direction; };
        add("force, vertical", "load on node", {4.4, 3.3}, {4.45, 1.2}, {0, 1});
        add("force, horizontal", "load on node", {4.4, 3.3}, {6.33, 3.35}, {1, 0});
        add("force, at an angle", "load on node", {4.4, 3.3}, {6.45, 1.25}, {-1, 1});
        add("displacement", "forced displacement", {4.4, 3.3}, {4.45, 5.2}, {0, 1});
        add("line load, vertical", "uniform load", {3.5, 1.75}, {3.55, -0.15}, {0, 1});
        add("line load, across", "uniform load", {3.5, 1.75}, {4.38, 0.05}, {-1, 2});
        // along and across the beam
        add("double force, vertical", "double force", {4.8, 2.4}, {5.04, 0.6}, {1, 2});
        add("double force, along", "double force", {4.8, 2.4}, {6.68, 3.4}, {1, 0});
        add("double force, across", "double force", {4.8, 2.4}, {4.18, 4.2}, {0, 1});
        add("moment", "moment", {4.4, 3.3}, {5.7, 4.7});
        add("double moment", "double moment", {4.8, 2.4}, {6.3, 3.7});
        add("rotation", "forced rotation", {4.4, 3.3}, {5.7, 4.2});
    }

    void snapLoad()
    {
        QFETCH(QString, tool);
        QFETCH(QList<QPointF>, clicks);
        QFETCH(QPointF, direction);
        addCrossingBeams();
        panelButton("loads", tool)->click();
        const auto isRound = [](double value)
        { return qAbs(value - QString::number(value, 'g', 2).toDouble()) <= 1e-9 * qAbs(value); };
        const auto snapped = [&](const Load &l)
        {
            const double off = l.Px() * direction.y() - l.Pz() * direction.x();
            if(l.has(Load::Phi))
                return isRound(l.M() * loadValue(l, Load::Phi).factor);
            return qAbs(off) < 1e-9 * std::hypot(l.Px(), l.Pz()) && (isRound(std::hypot(l.Px(), l.Pz())) || (isRound(l.Px()) && isRound(l.Pz())));
        };
        draw("loads", clicks);
        QCOMPARE(structure().load_n(), 1);
        QVERIFY(snapped(structure().load(0)));
        trigger("undo");
        trigger("snap");
        draw("loads", clicks);
        trigger("snap");
        QVERIFY(!snapped(structure().load(0)));
    }

    void drawHinge_data()
    {
        QTest::addColumn<QPointF>("at");
        QTest::addColumn<int>("beam");
        QTest::addColumn<bool>("right"); // end of the beam
        QTest::newRow("left end") << QPointF(0.2, 0.05) << 0 << false;
        QTest::newRow("right end") << QPointF(3.8, 0.05) << 0 << true;
        QTest::newRow("next beam") << QPointF(4.05, 0.2) << 1 << false; // at the same node
        QTest::newRow("on a beam") << QPointF(1, 0.05) << 2 << false;   // which is split there
    }

    void drawHinge()
    {
        QFETCH(QPointF, at);
        QFETCH(int, beam);
        QFETCH(bool, right);
        draw("beams", {{0, 0}, {4, 0}, {4, 3}});
        const QStringList names = {"normal force", "shear force", "moment"};
        for(int i = 0; i < names.size(); i++)
        {
            panelButton("hinges", names[i])->click();
            draw("hinges", {at});
            for(int j = 0; j < structure().beam_n(); j++)
                for(int k = 0; k < 6; k++)
                    QCOMPARE(structure().beam(j).joint(k), j == beam && k == i + 3 * right);
            trigger("undo");
            QCOMPARE(structure().beam_n(), 2);
        }
    }

    void splitBeamWithNode()
    {
        draw("beams", {{0, 2}, {4, 2}});
        draw("nodes", {{1, 2}});
        QCOMPARE(structure().node_n(), 3);
        QCOMPARE(structure().beam_n(), 2);
    }

    void moveNode()
    {
        draw("beams", {{0, 2}, {4, 2}});
        drag({4, 2}, {4.06, 2.95}); // snaps to the grid
        QCOMPARE(structure().node(1).toQPointF(), QPointF(4, 3));
        trigger("undo");
        QCOMPARE(structure().node(1).toQPointF(), QPointF(4, 2));
    }

    void editInTree()
    {
        drawBeamWithLoads();
        enter(cell({loads, 1, 3}), "5000");
        QCOMPARE(structure().load(1).Pz(), 5000.);
        enter(cell({loads, 1, 3}), "wrong");
        QCOMPARE(structure().load(1).Pz(), 5000.);
        enter(cell({loads, 1, 3}), "20,5"); // the comma of the German number pad
        QCOMPARE(structure().load(1).Pz(), 20.5);
        enter(cell({nodes, 1, 1}), "5");
        QCOMPARE(structure().node(1).toQPointF(), QPointF(5, 2));
    }

    void editCell_data()
    {
        QTest::addColumn<QList<int>>("path");
        QTest::addColumn<QString>("text");
        QTest::addColumn<reader>("read");
        QTest::addColumn<QVariant>("expected");
        QTest::addColumn<QString>("wrong"); // empty for a list of choices

        const auto add = [](const char *name, const QList<int> &path, const QString &text, reader read, const QVariant &expected, const QString &wrong = {})
        { QTest::newRow(name) << path << text << read << expected << wrong; };
        add("x", {nodes, 1, 1}, "7", [](const Structure &s) -> QVariant
            { return s.node(1).x(); }, 7., "a");
        add("z", {nodes, 1, 2}, "7", [](const Structure &s) -> QVariant
            { return s.node(1).z(); }, 7., " ");
        add("angle", {nodes, 0, 3}, "180", [](const Structure &s) -> QVariant
            { return s.node(0).angle(); }, -M_PI, "a");
        add("support free", {nodes, 0, 0, 1}, "free", [](const Structure &s) -> QVariant
            { return s.node(0).support().fixed(0); }, false);
        add("support spring", {nodes, 0, 0, 2}, "5000", [](const Structure &s) -> QVariant
            { return s.node(0).support().c(1); }, 5000., "a");
        add("left node", {beams, 0, 1}, "2", [](const Structure &s) -> QVariant
            { return s.beam(0).leftNodeI(); }, 2, "1");
        add("right node", {beams, 0, 2}, "2", [](const Structure &s) -> QVariant
            { return s.beam(0).rightNodeI(); }, 2, "9");
        add("material", {beams, 0, 3}, "timber", [](const Structure &s) -> QVariant
            { return s.beam(0).material().name(); }, "timber");
        add("cross section", {beams, 0, 4}, "IPE 300", [](const Structure &s) -> QVariant
            { return s.beam(0).crossSection().name(); }, "IPE 300");
        add("hinge", {beams, 0, 2, 1}, "free", [](const Structure &s) -> QVariant
            { return s.beam(0).joint(2); }, true);
        add("spring of a hinge", {beams, 0, 5, 1}, "300", [](const Structure &s) -> QVariant
            { return s.beam(0).spring(5); }, 300., "a");
        add("position on node", {loads, 0, 1}, "2", [](const Structure &s) -> QVariant
            { return s.load(0).at(); }, 2, "3");
        add("position on beam", {loads, 2, 1}, "1", [](const Structure &s) -> QVariant
            { return s.load(2).at(); }, 1, "2");
        add("position of a temperature", {temperatures, 5, 1}, "1", [](const Structure &s) -> QVariant
            { return s.load(5).at(); }, 1, "2");
        add("position of a displacement", {displacements, 11, 1}, "2", [](const Structure &s) -> QVariant
            { return s.load(11).at(); }, 2, "3");
        add("name of a load set", {loadSets, 0, 1}, "snow", [](const Structure &s) -> QVariant
            { return s.loadSet(0).name(); }, "snow", " ");
        add("name of a combination", {combinations, 0, 1}, "ULS", [](const Structure &s) -> QVariant
            { return s.combination(0).name(); }, "ULS", " ");
        add("factor", {combinations, 0, 1, 2}, "1.35", [](const Structure &s) -> QVariant
            { return s.combination(0).fac(1); }, 1.35, "a");
        add("combined load set", {combinations, 0, 1, 1}, "gravity", [](const Structure &s) -> QVariant
            { return s.combination(0).loadSet(1); }, int(LoadSet::gravity));
        add("one more load set", {combinations, 0, 2, 1}, "gravity", [](const Structure &s) -> QVariant
            { return s.combination(0).count(); }, 3);
    }

    void editCell()
    {
        QFETCH(QList<int>, path);
        QFETCH(QString, text);
        QFETCH(reader, read);
        QFETCH(QVariant, expected);
        QFETCH(QString, wrong);
        addEverything();
        enterAndUndo(cell(path), text, read, expected);
        if(QTest::currentTestFailed() || wrong.isNull())
            return;
        const int steps = page()->doc()->undoStack()->index();
        enter(cell(path), wrong);
        QCOMPARE(read(structure()), expected);
        QCOMPARE(page()->doc()->undoStack()->index(), steps);
    }

    void editLoads()
    {
        addEverything();
        for(int i = 0; i < structure().load_n(); i++)
        {
            const Load before = structure().load(i);
            for(const Load::component c : {Load::X, Load::Z, Load::Phi})
            {
                if(!before.has(c))
                    continue;
                const QModelIndex value = cell({listOf(before), i, 2 + c});
                enter(value, "7");
                QCOMPARE(structure().load(i).value(c) * loadValue(before, c).factor, 7.);
                enter(value, "a");
                QCOMPARE(structure().load(i).value(c) * loadValue(before, c).factor, 7.);
                trigger("undo");
                QCOMPARE(structure().load(i).value(c), before.value(c));
            }
            enter(cell({listOf(before), i, before.isTemperature() ? 4 : 5}), "live");
            QCOMPARE(structure().load(i).set(), 1);
        }
    }

    void changeTypeOfLoads()
    {
        addEverything();
        for(int i = 0; i < structure().load_n(); i++)
        {
            const Load before = structure().load(i);
            for(int type = 0; type < structure().load_n(); type++)
            {
                if(type == i || listOf(structure().load(type)) != listOf(before))
                    continue;
                enter(cell({listOf(before), i, 0}), loadNames().at(type));
                const Load l = structure().load(i);
                QCOMPARE(l.typ(), Load::form(type));
                for(const Load::component c : {Load::X, Load::Z, Load::Phi})
                    QVERIFY(l.has(c) || l.value(c) == 0);
                trigger("undo");
                QCOMPARE(structure().load(i).typ(), before.typ());
                QCOMPARE(structure().load(i).Px(), before.Px());
            }
        }
    }

    void addInTree_data()
    {
        QTest::addColumn<int>("inList");
        QTest::addColumn<QStringList>("texts"); // of the first columns, a - for none
        QTest::addColumn<reader>("count");

        const reader countNodes = [](const Structure &s) -> QVariant
        { return s.node_n(); };
        const reader countBeams = [](const Structure &s) -> QVariant
        { return s.beam_n(); };
        const reader countLoads = [](const Structure &s) -> QVariant
        { return s.load_n(); };
        QTest::newRow("node") << int(nodes) << QStringList{"-", "7", "1"} << countNodes;
        QTest::newRow("beam") << int(beams) << QStringList{"-", "0", "2"} << countBeams;
        for(int i = 0; i < loadNames().size(); i++)
            QTest::newRow(qPrintable(loadNames().at(i))) << int(listOf(Load(Load::form(i), 0, 0, 0, 0))) << QStringList{loadNames().at(i), "1"} << countLoads;
        QTest::newRow("load set") << int(loadSets) << QStringList{"-", "snow"} << reader([](const Structure &s) -> QVariant
                                                                                         { return s.loadSet_n(); });
        QTest::newRow("combination") << int(combinations) << QStringList{"-", "SLS"} << reader([](const Structure &s) -> QVariant
                                                                                               { return s.combination_n(); });
    }

    void addInTree()
    {
        QFETCH(int, inList);
        QFETCH(QStringList, texts);
        QFETCH(reader, count);
        addEverything();
        const int before = count(structure()).toInt();
        for(int column = 0; column < texts.size(); column++)
        {
            QCOMPARE(count(structure()).toInt(), before); // not before it is complete
            if(texts.at(column) != "-")
                enter(cell({inList, before, column}), texts.at(column));
        }
        QCOMPARE(count(structure()).toInt(), before + 1);
        for(int column = 0; column < texts.size(); column++) // the new row shows the entered values
            if(texts.at(column) != "-")
                QVERIFY(cell({inList, before, column}).data().toString().endsWith(texts.at(column)));
        QVERIFY(cell({inList, before + 1, 0}).isValid()); // and there is a next one, empty
        QVERIFY(!cell({inList, before + 1, 1}).data(Qt::EditRole).toString().contains(texts.last()));
        trigger("undo");
        QCOMPARE(count(structure()).toInt(), before);
        trigger("redo");
        QCOMPARE(count(structure()).toInt(), before + 1);
    }

    void keysInTree()
    {
        drawBeamWithLoads();
        draw("select", {{4, 2}}); // node 1
        QTest::keyClick(view(), Qt::Key_F2);
        QTest::keyClicks(QApplication::focusWidget(), "5"); // x, all is selected
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
        QTest::keyClicks(QApplication::focusWidget(), "3"); // z
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Return);
        QApplication::processEvents();
        QCOMPARE(structure().node(1).toQPointF(), QPointF(5, 3));

        write(cell({loads, 0, 3}), "10");
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Down); // the same column of the next load
        QTest::keyClicks(QApplication::focusWidget(), "20");
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Escape); // not this one
        QCOMPARE(structure().load(0).Pz(), 10.);
        QVERIFY(structure().load(1).Pz() != 20);
    }

    void writesOpenCell()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("beam.xcs");
        drawBeamWithLoads();
        withFile("saveas", path);
        write(cell({nodes, 1, 1}), "5");
        trigger("save");
        document saved;
        QVERIFY(saved.open(path));
        QCOMPARE(saved.structure()->node(1).x(), 5.);
        write(cell({nodes, 1, 1}), "6");
        click({2, 4}); // in the drawing
        QCOMPARE(structure().node(1).x(), 6.);
        write(cell({nodes, 1, 1}), "7");
        uiTest::answer(QMessageBox::Cancel);
        trigger("closetab");
        QCOMPARE(structure().node(1).x(), 7.);
    }

    void tabAfterReturn()
    {
        addEverything();
        treeView *tree = page()->tree();
        enter(cell({loads, 0, 0}), "moment");
        uiTest::activate(window);
        QTest::keyClick(tree, Qt::Key_Tab);
        QVERIFY(tree->indexWidget(cell({loads, 0, 1})));
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Return);
        QApplication::processEvents();
        QTest::keyClick(tree, Qt::Key_Backtab, Qt::ShiftModifier);
        QVERIFY(tree->indexWidget(cell({loads, 0, 0})));
    }

    void f2AfterReturn()
    {
        addEverything();
        enter(cell({loads, 2, 3}), "5");
        QTest::keyClick(page()->tree(), Qt::Key_F2); // the same cell again
        QVERIFY(page()->tree()->indexWidget(cell({loads, 2, 3})));
    }

    void activeCombination()
    {
        addEverything();
        treeView *tree = page()->tree();
        const QModelIndex active = cell({combinations, 0, 2});
        const bool before = structure().isActiveCombination(0);
        tree->scrollTo(active);
        QTest::mouseClick(tree->viewport(), Qt::LeftButton, {}, tree->visualRect(active).topLeft() + QPoint(10, tree->visualRect(active).height() / 2));
        QCOMPARE(structure().isActiveCombination(0), !before);
    }

    void colorOfLoadSet()
    {
        addEverything();
        QTimer::singleShot(0, this, []
                           {
                               QColorDialog *dialog = qobject_cast<QColorDialog *>(QApplication::activeModalWidget());
                               QVERIFY(dialog);
                               dialog->setCurrentColor(Qt::red);
                               dialog->accept(); });
        openCell(cell({loadSets, 0, 2}));
        QCOMPARE(structure().loadSet(0).color(), QColor(Qt::red));
    }

    void contextMenusInTree_data()
    {
        QTest::addColumn<QList<int>>("path");
        QTest::addColumn<reader>("count");
        QTest::newRow("node") << QList<int>{nodes, 2, 0} << reader([](const Structure &s) -> QVariant
                                                                   { return s.node_n(); });
        QTest::newRow("beam") << QList<int>{beams, 1, 0} << reader([](const Structure &s) -> QVariant
                                                                   { return s.beam_n(); });
        QTest::newRow("load") << QList<int>{loads, 0, 0} << reader([](const Structure &s) -> QVariant
                                                                   { return s.load_n(); });
        QTest::newRow("load set") << QList<int>{loadSets, 1, 0} << reader([](const Structure &s) -> QVariant
                                                                          { return s.loadSet_n(); });
        QTest::newRow("combination") << QList<int>{combinations, 0, 0} << reader([](const Structure &s) -> QVariant
                                                                                 { return s.combination_n(); });
        QTest::newRow("combined load set") << QList<int>{combinations, 0, 1, 0} << reader([](const Structure &s) -> QVariant
                                                                                          { return s.combination(0).count(); });
    }

    void contextMenusInTree()
    {
        QFETCH(QList<int>, path);
        QFETCH(reader, count);
        addEverything();
        treeView *tree = page()->tree();
        tree->scrollTo(cell(path));
        const int before = count(structure()).toInt();
        uiTest::chooseInMenu("delete");
        emit tree->customContextMenuRequested(tree->visualRect(cell(path)).center());
        QTRY_COMPARE(count(structure()).toInt(), before - 1);
        trigger("undo");
        QCOMPARE(count(structure()).toInt(), before);
    }

    // the value must not get into another load
    void deleteWithOpenCell()
    {
        drawBeamWithLoads();
        const double before = structure().load(1).Pz();
        write(cell({loads, 0, 3}), "777");
        trigger("delete");
        QCOMPARE(structure().load_n(), 1);
        QCOMPARE(structure().load(0).Pz(), before);
    }

    void deleteLoadSetWithOpenFactor()
    {
        addEverything();
        write(cell({combinations, 0, 0, 2}), "777");
        trigger("delete");
        page()->tree()->viewport()->setFocus(); // an open cell would write its value
        QCOMPARE(structure().combination(0).count(), 1);
        QCOMPARE(structure().combination(0).fac(0), 1.5);
    }

    void undoWithOpenCell()
    {
        drawBeamWithLoads();
        write(cell({loads, 1, 3}), "777");
        trigger("undo");
        trigger("undo");
        QCOMPARE(structure().load_n(), 0);
        trigger("redo");
        trigger("redo");
        QCOMPARE(structure().load_n(), 2);
    }

    void rowsKeepHeight()
    {
        const int height = page()->tree()->visualRect(cell({nodes, 0, 0})).height();
        QScrollBar *bar = page()->tree()->horizontalScrollBar();
        QVERIFY(bar->maximum() > 0);
        bar->setValue(bar->maximum()); // the icons are not visible
        draw("nodes", {{0, 2}});
        QCOMPARE(page()->tree()->visualRect(cell({nodes, 0, 1})).height(), height);
    }

    void undoEverything()
    {
        drawBeamWithLoads();
        QUndoStack *undo = page()->doc()->undoStack();
        const int steps = undo->count();
        while(undo->canUndo())
            trigger("undo");
        QCOMPARE(structure().node_n(), 0);
        for(int i = 0; i < steps; i++)
            trigger("redo");
        QCOMPARE(structure().load_n(), 2);
        QCOMPARE(structure().beam_n(), 1);
    }

    void deleteSelection()
    {
        drawBeamWithLoads();
        draw("select", {{2, 2}});
        QTest::keyClick(view(), Qt::Key_Delete);
        QCOMPARE(structure().beam_n(), 0);
        QCOMPARE(structure().node_n(), 2);
        trigger("selectall");
        QTest::keyClick(view(), Qt::Key_Delete);
        QCOMPARE(structure().node_n(), 0);
    }

    void copyAndPaste()
    {
        drawBeamWithLoads();
        trigger("selectall");
        trigger("copy");
        trigger("new");
        trigger("paste");
        click({1, 1}); // gets the first node
        QCOMPARE(structure().node_n(), 2);
        QCOMPARE(structure().node(0).toQPointF(), QPointF(1, 1));
        QCOMPARE(structure().node(1).toQPointF(), QPointF(5, 1));
        QCOMPARE(structure().beam_n(), 1);
        QCOMPARE(structure().load_n(), 2);
    }

    void saveAndOpen()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("beam.xcs");
        drawBeamWithLoads();
        withFile("saveas", path);
        QVERIFY(QFile::exists(path));
        QVERIFY(!page()->doc()->isChanged());
        trigger("closetab");
        withFile("open", path);
        QCOMPARE(page()->doc()->path(), path);
        QCOMPARE(structure().beam_n(), 1);
        QCOMPARE(structure().load_n(), 2);
    }

    void openShowsWholeStructure()
    {
        withFile("open", EXAMPLES "/stable/materials-and-loads.xcs");
        const QTransform toPixels = view()->globalMatrix();
        const QRectF visible = toPixels.mapRect(structure().boundingRect());
        QVERIFY(QRectF(view()->rect()).contains(visible));
        QVERIFY(visible.width() > view()->width() / 2);
        // the loads are not tiny
        QVERIFY(toPixels.mapRect(structure().load(2).shape().boundingRect()).height() > 20);
    }

    void calculate()
    {
        drawBeamWithLoads();
        trigger("calculate");
        QTRY_VERIFY(structure().isCalculated());
        enter(cell({nodes, 1, 1}), "5"); // the results are gone
        QVERIFY(!structure().isCalculated());
    }

    void calculationPage()
    {
        const QWidget *calculation = page()->sideBar()->widget(1);
        drawBeamWithLoads();
        QVERIFY(calculation->findChildren<matrixView *>().isEmpty()); // opening a file would be slow
        page()->sideBar()->setCurrentIndex(1);
        trigger("calculate");
        const auto matrices = calculation->findChildren<matrixView *>();
        QVERIFY(!matrices.isEmpty());
        QTRY_VERIFY(std::any_of(matrices.begin(), matrices.end(), [](const matrixView *m)
                                { return m->isVisible() && m->get().columns.size() == 6; })); // k of the beam
    }
};

QTEST_MAIN(tst_ui)

#include "tst_ui.moc"
