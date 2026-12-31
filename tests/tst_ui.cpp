// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Uses the window of Colin like a user: with clicks and keys, and looks at the
 * structure afterwards.
 */

#include <QColorDialog>
#include <QScrollBar>

#include "document.h"
#include "drawselectionwidget.h"
#include "loadvalue.h"
#include "mainwindow.h"
#include "matrixview.h"
#include "resultpixmap.h"
#include "shortcutsettings.h"
#include "uitest.h"

class tst_ui : public QObject
{
    Q_OBJECT

public:
    static void initMain() { uiTest::initMain("Colin"); }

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
    void setSnap(const QString &to, bool on) const { uiTest::setSnap(window, shortcutSettings::instance().action("snap"), to, on); }

    void drag(const QPointF &from, const QPointF &to, bool escape = false) // meters
    {
        const QTransform toPixels = view()->globalMatrix();
        uiTest::drag(view(), toPixels.map(from).toPoint(), toPixels.map(to).toPoint(), escape);
    }

    void draw(const QString &tool, const QList<QPointF> &clicks)
    {
        trigger(tool);
        for(const QPointF &p : clicks)
            click(p);
        trigger("move");
    }

    void calculateCombinations() // the weight of a beam with the factors 1 and 2
    {
        drawBeamWithLoads();
        Structure *tw = page()->doc()->structure();
        for(const double &factor : {1., 2.})
        {
            Combination c(QString::number(factor));
            c.addLoadSet(LoadSet::gravity, factor);
            tw->addCombination(c); // the first one is active
        }
        trigger("calculate");
        QTRY_VERIFY(structure().isCalculated());
    }

    static bool isRound(double value) { return qAbs(value - QString::number(value, 'g', 2).toDouble()) <= 1e-9 * qAbs(value); }

    void drawBeamWithLoads()
    {
        draw("beams", {{0, 2}, {4, 2}});
        draw("supports", {{0, 2}, {4, 2}});
        panelButton("loads", "load on node")->click();
        draw("loads", {{0, 2}, {0, 1}, {4, 2}, {4, 1}});
        QCOMPARE(structure().beam_n(), 1);
        QCOMPARE(structure().load_n(), 2);
    }

    QImage picture(const Colin::Elements &elements) const
    {
        QImage image(view()->size(), QImage::Format_RGB32);
        image.fill(Qt::white);
        QPainter p(&image);
        structPainter(&p, view()->globalMatrix(), structure()).drawStruct(elements);
        return image;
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

    // see uiTest::cell()
    QModelIndex cell(const QList<int> &path) const { return uiTest::cell(page()->tree(), path); }
    QString text(const QList<int> &path) const { return cell(path).data(Qt::EditRole).toString(); }
    int rowsBeside(const QList<int> &path) const { return page()->tree()->model()->rowCount(cell(path).parent()); }

    // clicks on a cell of the tree
    QWidget *openCell(const QList<int> &path) { return uiTest::openCell(window, page()->tree(), path); }

    // the cell stays open
    void write(const QList<int> &path, const QString &text) { uiTest::type(openCell(path), text); }

    void enter(const QList<int> &path, const QString &text) { uiTest::enter(openCell(path), text); }

    // the list with the loads of this type
    static list listOf(const Load &l) { return l.isTemperature() ? temperatures : (l.isDisplacement() ? displacements : loads); }

    // in one step of undo, a wrong text changes nothing
    void edit(const QList<int> &path, const QString &newText, const QString &wrong = {})
    {
        const QString before = text(path);
        const int steps = page()->doc()->undoStack()->index();
        enter(path, newText);
        if(!wrong.isNull())
            enter(path, wrong);
        QCOMPARE(page()->doc()->undoStack()->index(), steps + 1);
        trigger("undo");
        QCOMPARE(text(path), before);
        trigger("redo");
        QVERIFY(text(path).endsWith(newText)); // "c = " is in front of a spring
    }

    // does the action and answers its file dialog
    void withFile(const QString &action, const QString &path)
    {
        uiTest::chooseFile(path);
        trigger(action);
    }

    static void fillLibrary()
    {
        LIB.addMissing(Material(1.1e10, 5e-6, 420, "timber"));
        LIB.addCrossSection(CrossSection(5.38e-3, 8.356e-5, 0.3, "IPE 300"));
    }

    // clicks the x at the end of the row
    void deleteCrossSection(int row)
    {
        libTable *table = window->findChild<libWidget *>()->findChild<libTable *>();
        click(table, row, table->columnCount() - 1);
    }

    static void click(libTable *table, int row, int column)
    {
        const QRect cell = table->visualRect(table->model()->index(row, column));
        QTest::mouseClick(table->viewport(), Qt::LeftButton, {}, cell.center());
    }

    // the calculation page
    bool shows(const QString &text) const
    {
        const auto labels = page()->sideBar()->widget(1)->findChildren<QLabel *>();
        return std::any_of(labels.begin(), labels.end(), [&](const QLabel *label)
                           { return label->isVisible() && label->text().contains(text); });
    }

private slots:
    void initTestCase()
    {
        window = new MainWindow;
        window->resize(1280, 800);
        window->show();
        fillLibrary();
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

    void texts() { uiTest::checkTexts(); }

    void deleteUnused() // the first one, it needs a window without other files
    {
        const QTemporaryDir dir;
        drawBeamWithLoads();
        withFile("save", dir.filePath("beam.colin"));
        const Beam beam = structure().beam(0);
        const QString material = beam.material().name(), crossSection = beam.crossSection().name();

        QPushButton *button = window->findChild<libWidget *>()->findChild<QPushButton *>();
        trigger("library");
        QVERIFY(!button->isEnabled()); // the beam is still open
        const int count = LIB.crossSection_n();
        deleteCrossSection(count - 1);
        QCOMPARE(LIB.crossSection_n(), count);
        trigger("closetab"); // the library
        trigger("closetab");
        QVERIFY(button->isEnabled());
        QVERIFY(LIB.material_n() > 1 && LIB.crossSection_n() > 1);
        button->click();
        QCOMPARE(LIB.materialNames(), QStringList(material));
        QCOMPARE(LIB.crossSectionNames(), QStringList(crossSection));
        fillLibrary();
    }

    void deleteInLibrary()
    {
        const QStringList before = LIB.crossSectionNames();
        const int a = before.size();
        LIB.addCrossSection(CrossSection(1, 1, 1, "a"));
        LIB.addCrossSection(CrossSection(1, 1, 1, "b"));
        LIB.setCurrentCrossSection(a + 1);
        trigger("library");
        deleteCrossSection(a);
        QCOMPARE(LIB.crossSectionNames(), before + QStringList{"b"});
        QCOMPARE(LIB.currentCrossSection(), a); // still b
        deleteCrossSection(a);
        QCOMPARE(LIB.crossSectionNames(), before);
        LIB.setCurrentCrossSection(0);
    }

    void useForNewBeams()
    {
        trigger("library");
        libTable *table = window->findChild<libWidget *>()->findChild<libTable *>();
        click(table, 1, pageList::nameColumn);
        QCOMPARE(LIB.currentCrossSection(), 0);
        const QPoint cell = table->visualRect(table->model()->index(1, pageList::nameColumn)).center();
        uiTest::chooseInMenu("use for new beams");
        QContextMenuEvent e(QContextMenuEvent::Mouse, cell, table->viewport()->mapToGlobal(cell));
        QApplication::sendEvent(table->viewport(), &e);
        QCOMPARE(LIB.currentCrossSection(), 1);
        LIB.setCurrentCrossSection(0);
    }

    // drawing

    void drawAndUndo()
    {
        drawBeamWithLoads();
        QCOMPARE(structure().node(1).toQPointF(), QPointF(4, 2));
        QVERIFY(structure().node(1).hasSupport());
        QVERIFY(structure().load(0).Pz() > 0);
        const QUndoStack *undo = page()->doc()->undoStack();
        while(undo->canUndo())
            trigger("undo");
        QCOMPARE(structure().node_n(), 0);
        while(undo->canRedo())
            trigger("redo");
        QCOMPARE(structure().beam_n(), 1);
        QCOMPARE(structure().load_n(), 2);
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
        uiTest::pressKey(Qt::Key_Up);
        uiTest::pressKey(Qt::Key_Return);
        click({1, 2});
        uiTest::pressKey(Qt::Key_Right); // the difference
        uiTest::pressKey(Qt::Key_Down);
        uiTest::pressKey(Qt::Key_Return);
        QCOMPARE(structure().load_n(), 2);
        QCOMPARE(structure().load(0).typ(), Load::tempChange);
        QCOMPARE(structure().load(0).Px(), 30.);
        QCOMPARE(structure().load(1).typ(), Load::tempDiffrence);
        QCOMPARE(structure().load(1).Pz(), 10.);
        trigger("move");
    }

    void largestRotation()
    {
        page()->doc()->structure()->setScaleU(0.1); // after large deformations
        draw("nodes", {{0, 2}});
        panelButton("loads", "forced rotation")->click();
        draw("loads", {{0, 2}, {-20, 2}});
        QCOMPARE(structure().load_n(), 1);
        QCOMPARE(qRadiansToDegrees(qAbs(structure().load(0).M())), structPainter::fullArc);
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

    void snapRotation() // to round numbers in all units
    {
        addCrossingBeams();
        panelButton("loads", "forced rotation")->click();
        unitSettings &units = unitSettings::instance();
        for(const int unit : {1, 2, 0})
        {
            units.choose(unitSettings::Rotations, unit);
            draw("loads", {{4.4, 3.3}, {5.7, 4.2}});
            QCOMPARE(structure().load_n(), 1);
            QVERIFY(isRound(structure().load(0).M() * units.rotation().factor));
            trigger("undo");
        }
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
        const auto snapped = [&](const Load &l)
        {
            const double off = l.Px() * direction.y() - l.Pz() * direction.x();
            if(l.has(Load::Phi))
                return isRound(l.M() * loadValue(l, Load::Phi).unit.factor);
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

    void moveNode()
    {
        draw("beams", {{0, 2}, {4, 2}});
        drag({4, 2}, {4.06, 2.95}); // snaps to the grid
        QCOMPARE(structure().node(1).toQPointF(), QPointF(4, 3));
        trigger("undo");
        QCOMPARE(structure().node(1).toQPointF(), QPointF(4, 2));
    }

    // tree

    void editCells()
    {
        addEverything();
        const Structure &s = structure();
        edit({nodes, 1, 1}, "7", "a");
        QCOMPARE(s.node(1).x(), 7.);
        enter({nodes, 1, 1}, "7,5"); // the comma of the German number pad
        QCOMPARE(s.node(1).x(), 7.5);
        edit({nodes, 1, 2}, "8", " ");
        QCOMPARE(s.node(1).z(), 8.);
        edit({nodes, 0, 3}, "180", "a");
        QCOMPARE(s.node(0).angle(), -M_PI);
        edit({nodes, 0, 0, 1}, "free");
        QVERIFY(!s.node(0).support().fixed(0));
        edit({nodes, 0, 0, 2}, "5000", "a");
        QCOMPARE(s.node(0).support().c(1), 5000.);

        edit({beams, 0, 1}, "2", "1"); // node 1 is at the other end
        QCOMPARE(s.beam(0).leftNodeI(), 2);
        edit({beams, 0, 2}, "0", "9");
        QCOMPARE(s.beam(0).rightNodeI(), 0);
        edit({beams, 0, 3}, "timber");
        QCOMPARE(s.beam(0).material().name(), "timber");
        edit({beams, 0, 4}, "IPE 300");
        QCOMPARE(s.beam(0).crossSection().name(), "IPE 300");
        edit({beams, 0, 2, 1}, "free");
        QVERIFY(s.beam(0).joint(2));
        edit({beams, 0, 2, 1}, "locked");
        QVERIFY(!s.beam(0).joint(2));
        edit({beams, 0, 5, 1}, "300", "a");
        QCOMPARE(s.beam(0).spring(5), 300.);

        edit({loadSets, 0, 1}, "snow", " ");
        QCOMPARE(s.loadSet(0).name(), "snow");
        edit({combinations, 0, 1}, "ULS", " ");
        QCOMPARE(s.combination(0).name(), "ULS");
        edit({combinations, 0, 1, 2}, "1.35", "a");
        QCOMPARE(s.combination(0).fac(1), 1.35);
        edit({combinations, 0, 1, 1}, "gravity");
        QCOMPARE(s.combination(0).loadSet(1), int(LoadSet::gravity));
        edit({combinations, 0, 2, 1}, "live"); // one more
        QCOMPARE(s.combination(0).count(), 3);
    }

    void editLoads()
    {
        trigger("autocalculate"); // off, drawing the results of all these loads is slow
        addEverything();
        for(int i = 0; i < structure().load_n(); i++)
        {
            const Load l = structure().load(i);
            const list inList = listOf(l);
            edit({inList, i, 1}, "1", l.isOnBeam() ? "2" : "3"); // there are 2 beams and 3 nodes
            QCOMPARE(structure().load(i).at(), 1);
            for(const Load::component c : {Load::X, Load::Z, Load::Phi})
                if(l.has(c))
                {
                    edit({inList, i, 2 + c}, "7", "a");
                    QCOMPARE(structure().load(i).value(c) * loadValue(l, c).unit.factor, 7.);
                }
            edit({inList, i, l.isTemperature() ? 4 : 5}, "live");
            QCOMPARE(structure().load(i).set(), 1);
        }
        edit({loads, 0, 0}, "moment"); // load i has the type i
        edit({temperatures, 5, 0}, "temperature difference");
        edit({displacements, 11, 0}, "forced rotation");
    }

    void addInTree_data()
    {
        QTest::addColumn<int>("inList");
        QTest::addColumn<int>("column"); // of the first text
        QTest::addColumn<QStringList>("texts");
        QTest::newRow("node") << int(nodes) << 1 << QStringList{"7", "1"};
        QTest::newRow("beam") << int(beams) << 1 << QStringList{"0", "2"};
        QTest::newRow("load") << int(loads) << 0 << QStringList{"moment", "1"};
        QTest::newRow("temperature") << int(temperatures) << 0 << QStringList{"temperature change", "1"};
        QTest::newRow("displacement") << int(displacements) << 0 << QStringList{"forced rotation", "1"};
        QTest::newRow("load set") << int(loadSets) << 1 << QStringList{"snow"};
        QTest::newRow("combination") << int(combinations) << 1 << QStringList{"SLS"};
    }

    void addInTree()
    {
        QFETCH(int, inList);
        QFETCH(int, column);
        QFETCH(QStringList, texts);
        addEverything();
        const int rows = rowsBeside({inList, 0, 0}), last = rows - 1;
        for(int i = 0; i < texts.size(); i++)
        {
            QCOMPARE(rowsBeside({inList, 0, 0}), rows); // not before it is complete
            enter({inList, last, column + i}, texts[i]);
        }
        QCOMPARE(rowsBeside({inList, 0, 0}), rows + 1);
        for(int i = 0; i < texts.size(); i++)
        {
            QCOMPARE(text({inList, last, column + i}), texts[i]);
            QCOMPARE(text({inList, rows, column + i}), ""); // the next one
        }
        trigger("undo");
        QCOMPARE(rowsBeside({inList, 0, 0}), rows);
    }

    void keysInTree()
    {
        drawBeamWithLoads();
        const auto place = [this]
        { return structure().node(1).toQPointF(); };
        draw("select", {{4, 2}});
        uiTest::pressKey(Qt::Key_F2);
        uiTest::typeKeys("5"); // x, all is selected
        uiTest::pressKey(Qt::Key_Tab);
        uiTest::typeKeys("3"); // z
        uiTest::pressKey(Qt::Key_Return);
        QCOMPARE(place(), QPointF(5, 3));
        uiTest::pressKey(Qt::Key_F2); // x again
        uiTest::pressKey(Qt::Key_Tab);
        uiTest::typeKeys("4");
        uiTest::pressKey(Qt::Key_Return);
        QCOMPARE(place(), QPointF(5, 4));
        uiTest::pressKey(Qt::Key_Backtab, Qt::ShiftModifier); // no cell is open
        uiTest::typeKeys("6");
        uiTest::pressKey(Qt::Key_Return);
        QCOMPARE(place(), QPointF(6, 4));

        write({loads, 0, 3}, "10");
        uiTest::pressKey(Qt::Key_Down); // the same column of the next load
        uiTest::typeKeys("20");
        uiTest::pressKey(Qt::Key_Return);
        write({loads, 0, 3}, "30");
        uiTest::pressKey(Qt::Key_Escape);
        QCOMPARE(structure().load(0).Pz(), 10000.);
        QCOMPARE(structure().load(1).Pz(), 20000.);
    }

    void escapeWhileDragging()
    {
        draw("beams", {{0, 2}, {4, 2}});
        drag({4, 2}, {5, 3}, true);
        QCOMPARE(structure().node(1).toQPointF(), QPointF(4, 2));
    }

    void useTree()
    {
        addEverything();
        uiTest::useTree(window, page()->tree(),
                        {{nodes, 0, 1}, {nodes, 0, 2}, {nodes, 0, 3}, {nodes, 1, 1}, {nodes, 1, 2}, {nodes, 2, 1}, {nodes, 2, 2}, {nodes, 3, 1}, {nodes, 3, 2}},
                        {{nodes, 3, 1}, {nodes, 3, 2}});
        uiTest::useTree(window, page()->tree(), // with a list to choose from
                        {{loads, 0, 0}, {loads, 0, 1}, {loads, 0, 2}, {loads, 0, 3}},
                        {{loadSets, 2, 1}});
        QCOMPARE(page()->doc()->undoStack()->index(), page()->doc()->undoStack()->count());
    }

    // without the mouse
    void addSeveralInTree()
    {
        write({nodes, 0, 1}, "7");
        for(const char *number : {"1", "8", "2"})
        {
            uiTest::pressKey(Qt::Key_Tab);
            uiTest::typeKeys(number);
        }
        uiTest::pressKey(Qt::Key_Return);
        QCOMPARE(structure().node_n(), 2);
        QCOMPARE(structure().node(1).toQPointF(), QPointF(8, 2));
    }

    void writesOpenCell()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("beam.colin");
        drawBeamWithLoads();
        withFile("saveas", path);
        write({nodes, 1, 1}, "5");
        trigger("save");
        document saved;
        QVERIFY(saved.open(path));
        QCOMPARE(saved.structure()->node(1).x(), 5.);
        write({nodes, 1, 1}, "6");
        click({2, 4}); // in the drawing
        QCOMPARE(structure().node(1).x(), 6.);
        write({nodes, 1, 1}, "7");
        uiTest::answer(QMessageBox::Cancel);
        trigger("closetab");
        QCOMPARE(structure().node(1).x(), 7.);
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
        openCell({loadSets, 0, 2});
        QCOMPARE(structure().loadSet(0).color(), QColor(Qt::red));
    }

    void contextMenusInTree_data()
    {
        QTest::addColumn<QList<int>>("path");
        QTest::newRow("node") << QList<int>{nodes, 2, 0};
        QTest::newRow("beam") << QList<int>{beams, 1, 0};
        QTest::newRow("load") << QList<int>{loads, 0, 0};
        QTest::newRow("load set") << QList<int>{loadSets, 1, 0};
        QTest::newRow("combination") << QList<int>{combinations, 0, 0};
        QTest::newRow("combined load set") << QList<int>{combinations, 0, 1, 0};
    }

    void contextMenusInTree()
    {
        QFETCH(QList<int>, path);
        addEverything();
        treeView *tree = page()->tree();
        tree->scrollTo(cell(path));
        const int rows = rowsBeside(path);
        uiTest::chooseInMenu("delete");
        emit tree->customContextMenuRequested(tree->visualRect(cell(path)).center());
        QTRY_COMPARE(rowsBeside(path), rows - 1);
        trigger("undo");
        QCOMPARE(rowsBeside(path), rows);
    }

    // the value must not get into the next object
    void deleteWithOpenCell()
    {
        addEverything();
        const double next = structure().load(1).M();
        write({loads, 0, 3}, "777");
        trigger("delete");
        QCOMPARE(structure().load(0).M(), next);
        QCOMPARE(structure().load(0).Pz(), 0.);
        write({combinations, 0, 0, 2}, "777");
        trigger("delete");
        QCOMPARE(structure().combination(0).count(), 1);
        QCOMPARE(structure().combination(0).fac(0), 1.5);
    }

    void redoWithOpenCell()
    {
        drawBeamWithLoads();
        const double next = structure().load(1).Pz();
        openCell({loads, 0, 3}); // selects the load
        trigger("delete");
        trigger("undo");
        openCell({loads, 0, 3});
        trigger("redo");
        QCOMPARE(structure().load_n(), 1);
        trigger("undo");
        write({loads, 0, 3}, "777"); // a change, nothing is left to redo
        trigger("redo");
        QCOMPARE(structure().load_n(), 2);
        QCOMPARE(structure().load(1).Pz(), next);
    }

    void undoWithOpenCell() // it is written like for every other action
    {
        draw("nodes", {{1, 1}, {2, 2}});
        write({nodes, 0, 1}, "7");
        trigger("undo");
        QCOMPARE(structure().node_n(), 2);
        QCOMPARE(structure().node(0).x(), 1.);
        trigger("redo");
        QCOMPARE(structure().node(0).x(), 7.);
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

    void explainResults()
    {
        drawSelectionWidget *results = view()->findChild<drawSelectionWidget *>();
        const QLabel *tooltip = results->findChild<QLabel *>();
        QTest::mouseMove(results, QPoint(8, 8));
        QTRY_VERIFY(tooltip->isVisible());
        QVERIFY(tooltip->text().contains("displacements"));
        QTest::mouseMove(results, QPoint(8, results->height() - 8)); // the second row
        QTRY_VERIFY(tooltip->text().contains("numbers"));
        QTest::mouseMove(view(), view()->rect().center());
        QTRY_VERIFY(!tooltip->isVisible());
    }

    // selection, files and calculation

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

    void pasteCrossSection() // copied in Colin-cs
    {
        const newsLabel *news = page()->news();
        const int known = LIB.crossSection_n();
        for(const QString height : {"0.1", "0.2", "0.2"})
        {
            QApplication::clipboard()->setText("<ColinClipboard version=\"0.02\"><crossSection name=\"box\" A=\"0.02\" I=\"1e-5\" h=\"" + height + "\"/></ColinClipboard>");
            trigger("paste");
            QVERIFY(news->isVisible());
        }
        QCOMPARE(LIB.crossSection_n(), known + 2);
        QVERIFY(news->text().contains("\"box(1)\"")); // the name "box" was taken
    }

    void saveAndOpen()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("beam.colin");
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
        withFile("open", EXAMPLES "/stable/materials-and-loads.colin");
        const QTransform toPixels = view()->globalMatrix();
        const QRectF visible = toPixels.mapRect(structure().boundingRect());
        QVERIFY(QRectF(view()->rect()).contains(visible));
        QVERIFY(visible.width() > view()->width() / 2);
        // the loads are not tiny
        QVERIFY(toPixels.mapRect(structure().load(2).shape().boundingRect()).height() > 20);
    }

    void calculate()
    {
        trigger("autocalculate"); // off
        drawBeamWithLoads();
        trigger("calculate");
        QTRY_VERIFY(structure().isCalculated());
        enter({nodes, 1, 1}, "5"); // the results are gone
        QVERIFY(!structure().isCalculated());
    }

    void displacedStructure() // only a part of u
    {
        trigger("autocalculate"); // off
        drawBeamWithLoads();
        const Colin::Elements parts = Colin::numbers | Colin::joint; // calculating changes the scale of the loads
        const QImage before = picture(parts);
        trigger("calculate");
        QTRY_VERIFY(structure().isCalculated());
        QCOMPARE(picture(parts), before);
        QVERIFY(picture(parts | Colin::u) != before);
    }

    void reactionsOfCombinations()
    {
        calculateCombinations();
        const QImage none = picture({}), one = picture(Colin::support);
        QVERIFY(one != none);
        page()->doc()->structure()->setActiveCombination(1, true);
        const QImage both = picture(Colin::support);
        QVERIFY(both != none);
        QVERIFY(both != one);
    }

    void secondOrderTheory()
    {
        draw("beams", {{0, 2}, {4, 2}});
        Structure *tw = page()->doc()->structure();
        tw->setSupport(0, Support(Colin::drawSupportHVM));
        tw->addLoad(Load(Load::nodeLoad, 1, -1e6, 1e3, 0, -1));
        QTRY_VERIFY(tw->isCalculated());
        const double first = tw->mMax();

        trigger("autocalculate"); // off, the switch calculates anyway
        QAbstractButton *second = panelButton("calculate", "second-order theory");
        second->click();
        second->click(); // stays on, and is no second step for undo
        QVERIFY(second->isChecked());
        QTRY_VERIFY(tw->isCalculated());
        QVERIFY(tw->mMax() > first);
        QVERIFY(page()->news()->isVisible() && page()->news()->text().contains("<sub>cr</sub>"));

        trigger("undo"); // it belongs to the file
        QTRY_VERIFY(tw->isCalculated());
        QCOMPARE(tw->mMax(), first);
        QVERIFY(!shortcutSettings::instance().action("secondorder")->isChecked());
        trigger("redo");
        trigger("autocalculate");

        page()->sideBar()->setCurrentIndex(1);
        tw->setLoadValue(0, Load::X, -1e7); // it buckles
        QTRY_VERIFY(!tw->isCalculated() && shows("≤ 1") && !shows("Solution"));
    }

    void calculationPageKeepsItsPosition()
    {
        drawBeamWithLoads();
        trigger("autocalculate"); // off, the switch calculates anyway
        page()->sideBar()->setCurrentIndex(1);
        trigger("calculate");
        QScrollBar *bar = page()->sideBar()->widget(1)->findChild<QScrollArea *>()->verticalScrollBar();
        QTRY_VERIFY(shows("Solution") && bar->maximum() > 1000);
        const int position = bar->maximum() - 200;
        for(const bool scrolled : {false, true})
        {
            bar->setValue(position);
            drag({4, 2}, {4, 3});
            QTRY_VERIFY(!shows("Solution") && bar->maximum() < 1000);
            if(scrolled)
                bar->triggerAction(QScrollBar::SliderToMinimum);
            trigger("calculate");
            QTRY_VERIFY(shows("Solution") && bar->maximum() > 1000);
            QCOMPARE(bar->value(), scrolled ? 0 : position);
            trigger("undo");
            trigger("calculate");
            QTRY_VERIFY(shows("Solution") && bar->maximum() > 1000);
        }
    }

    void stepsOfAnUnstableStructure()
    {
        draw("beams", {{0, 2}, {4, 2}});
        Structure *tw = page()->doc()->structure();
        page()->sideBar()->setCurrentIndex(1);
        tw->setSupport(0, Support(Colin::drawSupportHV));
        QTRY_VERIFY(shows("Global stiffness matrix") && !shows("Solution"));
        tw->setSupport(0, Support(Colin::drawSupportHVM));
        QTRY_VERIFY(shows("Global stiffness matrix") && shows("Solution"));
    }

    void copyResults()
    {
        QApplication::clipboard()->clear();
        trigger("copyresults"); // there are none
        QVERIFY(QApplication::clipboard()->text().isEmpty());

        calculateCombinations();
        page()->doc()->structure()->setActiveCombination(1, true);
        trigger("copyresults");
        const QMimeData *copied = QApplication::clipboard()->mimeData();
        QCOMPARE(copied->html().count("<table"), 3);
        QVERIFY(copied->html().contains("sdval='3.265' sdnum='1033;'")); // with every decimal point
        const QStringList rows = copied->text().replace(QLocale().decimalPoint(), ".").split("\n");
        // q = 0.0106 m2 * 7850 kg/m3 * 9.81 m/s2, l = 4 m
        QVERIFY(rows.contains("#0\t1\t0\t-1.633\t0"));
        QVERIFY(rows.contains("#1\t2\t0\t-3.265\t0"));
        QVERIFY(rows.contains("#0\tmax Q\t0\t0\t3.265\t0\t2"));
        QVERIFY(rows.contains("#0\tmax M\t2.000\t0\t0\t3.265\t2"));
    }

    void resultsInTheTooltip()
    {
        calculateCombinations();
        const auto rows = [](const resultBlock &block)
        {
            QStringList all;
            for(const resultBlock::row &r : block.rows)
                all << r.name + ": " + r.values.join(", ");
            return all;
        };
        // q * l / 2 and q * l^2 / 8 of the weight, see copyResults()
        QCOMPARE(rows(beamTable(structure().activeResults(), 0, 2).at(0)), QStringList{": 0, 0, 1.633"});
        page()->doc()->structure()->setActiveCombination(1, true);
        QCOMPARE(rows(beamTable(structure().activeResults(), 0, 2).at(0)), QStringList({"min: 0, 0, 1.633", "max: 0, 0, 3.265"}));
        const QList<resultBlock> right = nodeTable(&structure(), 1);
        QCOMPARE(rows(right.at(0)), QStringList({"beam 0, right min: 0, −3.265, 0", "beam 0, right max: 0, −1.633, 0"}));
        QCOMPARE(rows(right.at(1)), QStringList({"min: 0, −3.265, 0", "max: 0, −1.633, 0"}));
    }

    void addStandardCrossSection()
    {
        const int before = LIB.crossSection_n(), current = LIB.currentCrossSection();
        const auto add = [this](const QString &name)
        {
            for(const QMenu *series : window->findChild<libWidget *>()->findChildren<QMenu *>())
                for(QAction *size : series->actions())
                    if(size->text() == name)
                        size->trigger();
            QCOMPARE(LIB.crossSection(LIB.currentCrossSection()).name(), name); // new beams get it
        };
        add("IPE 400");
        QCOMPARE(LIB.crossSection_n(), before + 1);
        QCOMPARE(LIB.crossSection("IPE 400").h(), 0.4);
        add("HEB 240"); // it is already there
        add("IPE 400");
        QCOMPARE(LIB.crossSection_n(), before + 1);
        LIB.setCurrentCrossSection(current);

        trigger("library");
        click(window->findChild<libWidget *>()->findChild<libTable *>(), before + 1, pageList::iconColumn);
        QVERIFY(QApplication::activePopupWidget()); // the plus opens the menu
        QApplication::activePopupWidget()->close();
    }

    void zoomToolWithCtrl() // Ctrl is for the mouse wheel
    {
        const double zoom = view()->globalMatrix().m11(), scale = structure().scaleP();
        panelButton("zoom", "zoom in")->click();
        QTest::mouseClick(view(), Qt::LeftButton, Qt::ControlModifier, view()->rect().center());
        QVERIFY(view()->globalMatrix().m11() > zoom);
        QCOMPARE(structure().scaleP(), scale);
        trigger("move");
    }

    void highlightCombination()
    {
        calculateCombinations();
        Structure *tw = page()->doc()->structure();
        tw->setActiveCombination(1, true);
        tw->setScaleM(1. / tw->result(1)->beams.at(0)->M(2)); // 1 m and 0.5 m
        trigger("zoomall");
        page()->viewports()->showAll();
        QCoreApplication::processEvents();
        const QList<viewport *> views = page()->viewports()->findChildren<viewport *>();
        viewport *moments = views.at(3);
        const auto hover = [&](double y)
        { QTest::mouseMove(moments, moments->globalMatrix().map(QPointF(2, 2 + y)).toPoint()); };
        const auto areHighlighted = [&](const Result *r)
        {
            return std::all_of(views.begin(), views.end(), [&](const viewport *v)
                               { return v->highlighted() == r; });
        };

        hover(0.5);
        QVERIFY(areHighlighted(tw->result(0)));
        hover(1);
        QVERIFY(areHighlighted(tw->result(1)));
        hover(0); // the beam itself
        QVERIFY(areHighlighted(nullptr));
        hover(1);
        QTest::mouseMove(window, QPoint(1, 1)); // not in a viewport
        QVERIFY(areHighlighted(nullptr));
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
        const auto isStiffness = [](const matrixView *m)
        { return m->isVisible() && m->get().columns.size() == 6 && m->get().rows.first().force; };
        QTRY_VERIFY(std::any_of(matrices.begin(), matrices.end(), isStiffness));

        // the row is a force, the column a displacement
        matrixView *k = *std::find_if(matrices.begin(), matrices.end(), isStiffness);
        calculationMarks marks;
        connect(k, &matrixView::pointed, this, [&](const calculationMarks &m)
                { marks = m; });
        emit k->entered(k->model()->index(1, 2));
        QCOMPARE(marks.forces, QList<Dof>({{-1, 0, 1}}));
        QCOMPARE(marks.displacements, QList<Dof>({{-1, 0, 2}}));
        QCOMPARE(marks.dofs().size(), 2);
        QVERIFY(marks.stiffness);
        emit k->entered(k->model()->index(1, 1));
        QCOMPARE(marks.forces, marks.displacements);
        QCOMPARE(marks.dofs().size(), 1); // one arrow with both names
        k->disconnect(this);
        QVERIFY(std::none_of(matrices.begin(), matrices.end(), [](const matrixView *m)
                             { return m->get().stiffness && !m->get().rows.first().force; })); // only stiffnesses
    }
};

QTEST_MAIN(tst_ui)

#include "tst_ui.moc"
