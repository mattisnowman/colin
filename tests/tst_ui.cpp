// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include <QClipboard>

#include "colinprogram.h"
#include "drawnstructure.h"
#include "loadvalue.h"
#include "matrixmodel.h"
#include "uitest.h"
#include "resultpixmap.h"

Q_IMPORT_QML_PLUGIN(ColinPlugin)
Q_IMPORT_QML_PLUGIN(CommonPlugin)

class tst_ui : public uiTest
{
    Q_OBJECT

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

    colinProgram *program;

    structureModel *tree() const override { return file()->tree(); }
    colinFile *file() const { return static_cast<colinFile *>(program->file()); }
    Structure &structure() const { return *file()->structure(); }
    structureView *view(int number = 0) const { return file()->views()->at(number); }
    drawingItem *viewport(int number = 0) const { return drawingOf(view(number)); }
    QQuickItem *findPage() const // with the calculation
    {
        QList<QQuickItem *> all;
        findItems(window->contentItem(), &all);
        const auto page = std::find_if(all.begin(), all.end(), [](const QQuickItem *item)
                                       { return item->property("steps").isValid() && item->property("contentY").isValid(); });
        return page == all.end() ? nullptr : *page;
    }
    QTransform toPixels() const { return file()->views()->at(0)->globalMatrix(); }
    QPoint pixel(const QPointF &meters) const { return viewport()->mapToScene(toPixels().map(meters)).toPoint(); }
    using uiTest::click;
    void click(const QPointF &meters) { QTest::mouseClick(window, Qt::LeftButton, {}, pixel(meters)); }
    void drag(const QPointF &from, const QPointF &to, bool escape = false) { dragPixels(pixel(from), pixel(to), escape); }

    void setSnap(const QString &to, bool on) const
    {
        const int value = valueOf("snap", to);
        if((program->property("snaps").toInt() & value) == (on ? 0 : value))
            choose("snap", to);
    }
    const QStringList snaps = {"grid", "nodes", "crossings", "middle of beams", "beams", "orthogonal", "orthogonal to beams"};

    void draw(const QString &tool, const QList<QPointF> &clicks)
    {
        trigger(tool);
        for(const QPointF &p : clicks)
            click(p);
        trigger("move");
    }
    void open(const QString &path)
    {
        program->open(QUrl::fromLocalFile(path));
        layout();
    }
    bool saveFile(const QString &path) { return program->save(file(), QUrl::fromLocalFile(path)); }

    void calculateCombinations() // the weight of a beam with the factors 1 and 2
    {
        drawBeamWithLoads();
        Structure *tw = file()->structure();
        for(const double &factor : {1., 2.})
        {
            Combination c(QString::number(factor));
            c.addLoadSet(LoadSet::gravity, factor);
            tw->addCombination(c); // the first one is active
        }
        trigger("calculate");
        QTRY_VERIFY(structure().isCalculated());
    }

    void drawBeamWithLoads()
    {
        draw("beams", {{0, 2}, {4, 2}});
        draw("supports", {{0, 2}, {4, 2}});
        choose("loads", "load on node");
        draw("loads", {{0, 2}, {0, 1}, {4, 2}, {4, 1}});
        QCOMPARE(structure().beam_n(), 1);
        QCOMPARE(structure().load_n(), 2);
    }

    QList<shape> drawn(const Colin::Elements &elements) const { return ::drawStructure({structure(), toPixels(), view()->size(), elements}); }

    // one object of each kind with all its parts, load i has the type i
    void addEverything()
    {
        Structure *tw = file()->structure();
        for(const QPointF &p : {QPointF(0, 0), QPointF(5, 0), QPointF(5, 3)})
            tw->addNode(Node(p.x(), p.y()));
        tw->setSupport(0, Support(Colin::DrawSupportHVM));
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
        Structure *tw = file()->structure();
        for(const QPointF &p : {QPointF(0, 0), QPointF(5, 2.5), QPointF(0, 2), QPointF(3, 0), QPointF(4.4, 3.3)})
            tw->addNode(Node(p.x(), p.y()));
        tw->addBeam(Beam(tw, 0, 1, 0, 0));
        tw->addBeam(Beam(tw, 2, 3, 0, 0));
    }

    // in one step of undo, a wrong text changes nothing
    void edit(const QList<int> &path, const QString &newText, const QString &wrong = {})
    {
        const QString before = cellText(path);
        const int steps = file()->undoStack()->index();
        enter(path, newText);
        if(!wrong.isNull())
            enter(path, wrong);
        QCOMPARE(file()->undoStack()->index(), steps + 1);
        trigger("undo");
        QCOMPARE(cellText(path), before);
        trigger("redo");
        QVERIFY(cellText(path).endsWith(newText)); // "c = " is in front of a spring
    }

    static bool isRound(double value) { return qAbs(value - QString::number(value, 'g', 2).toDouble()) <= 1e-9 * qAbs(value); }

    int rowsBeside(QList<int> path) const // with the last one, that adds an object
    {
        tree()->refresh();
        int rows = 0;
        path.removeLast();
        for(path.last() = 0; path.last() < 30; path.last()++)
            if(tree()->rowOf(path[0], path[1], path.size() > 2 ? path[2] : -1) >= 0)
                rows = path.last() + 1;
        return rows;
    }
    // the list with the loads of this type
    static list listOf(const Load &l) { return l.isTemperature() ? temperatures : (l.isDisplacement() ? displacements : loads); }

    QObject *questions() const { return window->property("questions").value<QObject *>(); }
    // like the dialog for the name of a file
    void saveAs(const QString &path)
    {
        QVERIFY(QMetaObject::invokeMethod(questions(), "saveTo", QVariant(QUrl::fromLocalFile(path))));
        QCoreApplication::processEvents();
    }

private slots:
    void initTestCase()
    {
        start("Colin");
        program = static_cast<colinProgram *>(anyProgram());
        LIB.addMissing(Material(1.1e10, 5e-6, 420, "timber"));
        LIB.addCrossSection(CrossSection(5.38e-3, 8.356e-5, 0.3, "IPE 300"));
    }

    void init()
    {
        for(const QString &to : snaps)
            setSnap(to, true);
        startFile();
        file()->setAutomatic(true);
    }

    void texts() { checkTexts(); }

    void drawStructure()
    {
        draw("beams", {{0, 0}, {3, 0}});
        draw("supports", {{0, 0}, {3, 0}});
        draw("loads", {{3, 0}, {3, -1}});
        QCOMPARE(structure().node_n(), 2);
        QCOMPARE(structure().beam_n(), 1);
        QCOMPARE(structure().node(1).toQPointF(), QPointF(3, 0));
        QVERIFY(structure().node(0).hasSupport());
        QCOMPARE(structure().load_n(), 1);
        save("drawn");

        trigger("undo");
        QCOMPARE(structure().load_n(), 0);
    }

    void dragNode()
    {
        draw("beams", {{0, 0}, {3, 0}});
        QTest::mousePress(window, Qt::LeftButton, {}, pixel({3, 0}));
        QTest::mouseMove(window, pixel({3, 1}));
        QTest::mouseMove(window, pixel({3, 2}));
        QTest::mouseRelease(window, Qt::LeftButton, {}, pixel({3, 2}));
        QCOMPARE(structure().node(1).toQPointF(), QPointF(3, 2));
    }

    void copyAndDelete()
    {
        draw("beams", {{0, 0}, {3, 0}});
        key(Qt::Key_A, Qt::ControlModifier);
        trigger("copy");
        trigger("paste");
        QTest::mouseClick(window, Qt::LeftButton, {}, pixel({0, 2}));
        QCOMPARE(structure().beam_n(), 2);
        key(Qt::Key_A, Qt::ControlModifier);
        key(Qt::Key_Delete);
        QCOMPARE(structure().node_n(), 0);
    }

    // a changed structure is not lost
    void closeChanged()
    {
        draw("beams", {{0, 0}, {3, 0}});
        QCloseEvent close;
        QCoreApplication::sendEvent(window, &close);
        QVERIFY(!close.isAccepted());
        click("don't quit");

        QTemporaryDir folder;
        QVERIFY(program->save(file(), QUrl::fromLocalFile(folder.filePath("test.colin"))));
        close.accept();
        QCoreApplication::sendEvent(window, &close);
        QVERIFY(close.isAccepted());
        window->create(); // it is closed now
    }

    void savedFileIsUnchanged()
    {
        QTemporaryDir dir;
        colinFile untitled("untitled");
        QVERIFY(untitled.isNew());
        QVERIFY(!untitled.isChanged());
        untitled.structure()->addNode(Node(1, 2));
        untitled.structure()->setSecondOrder(true);
        QVERIFY(!untitled.isNew());
        QVERIFY(untitled.isChanged());
        QVERIFY(!untitled.save(dir.filePath("missing/test.colin")));
        QVERIFY(untitled.path().isEmpty());
        QVERIFY(untitled.isChanged());
        QVERIFY(untitled.save(dir.filePath("test.colin")));
        QCOMPARE(untitled.name(), QString("test.colin"));
        QVERIFY(!untitled.isChanged());
        untitled.undoStack()->undo();
        QVERIFY(untitled.isChanged());

        colinFile opened("");
        QVERIFY(!opened.open(dir.filePath("missing.colin")));
        QVERIFY(opened.open(dir.filePath("test.colin")));
        QCOMPARE(opened.structure()->node_n(), 1);
        QVERIFY(opened.structure()->isSecondOrder());
        QVERIFY(!opened.isChanged());
        QVERIFY(!opened.isNew());

        // it contains the materials and cross sections of its beams
        colinFile withBeam("");
        Structure *tw = withBeam.structure();
        tw->addNode(Node(0, 0));
        tw->addNode(Node(1, 0));
        tw->addBeam(Beam(tw, 0, 1, 0, 0));
        QVERIFY(withBeam.save(dir.filePath("beam.colin")));
        LIB.editMaterial(1, LIB.material(1));
        QVERIFY(!withBeam.isChanged());
        LIB.editMaterial(0, LIB.material(0));
        QVERIFY(withBeam.isChanged());
        QVERIFY(withBeam.save(dir.filePath("beam.colin")));
        LIB.editCrossSection(0, LIB.crossSection(0));
        QVERIFY(withBeam.isChanged());
        QVERIFY(!opened.isChanged());
    }

    void openRecent()
    {
        QTemporaryDir folder;
        for(const QString &name : {"1.colin", "2.colin"})
            QVERIFY(program->save(file(), QUrl::fromLocalFile(folder.filePath(name))));
        click("&file");
        click("open recent");
        QTRY_VERIFY(shows("1.colin"));
        click(folder.filePath("1.colin"));
        QTRY_VERIFY(!shows("open recent"));
        QCOMPARE(program->file()->name(), "1.colin");
    }

    void closeAfterSaving()
    {
        QTemporaryDir folder;
        draw("beams", {{0, 0}, {3, 0}});
        QVERIFY(program->save(file(), QUrl::fromLocalFile(folder.filePath("1.colin"))));
        program->newFile();
        program->show(0);
        draw("beams", {{0, 0}, {0, 3}});
        program->show(0);
        trigger("closetab");
        QList<QQuickItem *> items; // the question has its own window
        for(QWindow *w : QGuiApplication::topLevelWindows())
            if(w != window)
                findItems(static_cast<QQuickWindow *>(w)->contentItem(), &items);
        for(QQuickItem *item : std::as_const(items))
            if(item->inherits("QQuickAbstractButton") && item->property("text") == "Save")
                QMetaObject::invokeMethod(item, "click");
        QCOMPARE(program->rowCount(), 1);

        // the next file stays open
        questions()->setProperty("asked", QVariant::fromValue(program->file()));
        saveAs(folder.filePath("2.colin"));
        QCOMPARE(file()->name(), "2.colin");
    }

    void quitAfterSaving()
    {
        QTemporaryDir folder;
        draw("beams", {{0, 0}, {3, 0}});
        program->newFile();
        layout();
        draw("beams", {{0, 0}, {3, 0}});
        QCloseEvent close;
        QCoreApplication::sendEvent(window, &close);
        QVERIFY(!close.isAccepted());
        click("save selected");
        saveAs(folder.filePath("1.colin"));
        QVERIFY(!questions()->property("mayQuit").toBool());
        saveAs(folder.filePath("2.colin"));
        QVERIFY(questions()->property("mayQuit").toBool());
        questions()->setProperty("mayQuit", false);
        window->create(); // it is closed now
    }

    void openExample()
    {
        program->open(QUrl::fromLocalFile(EXAMPLES "/stable/portal-frame.colin"));
        QTRY_VERIFY(structure().isCalculated());
        save("example");
        file()->showAllViews();
        layout();
        trigger("zoomall");
        for(int i = 0; i < 4; i++)
        {
            QVERIFY(viewport(i)->isVisible());
            QCOMPARE(file()->views()->at(i)->view(), file()->views()->at(0)->view()); // linked
        }
        QTest::mouseMove(window, pixel(structure().node(1).toQPointF()));
        QCoreApplication::processEvents();
        QVERIFY(view()->hasMouse());
        QVERIFY(view()->tip().text.startsWith("node #1"));
        save("four");
    }

    void editInTree()
    {
        draw("beams", {{0, 0}, {3, 0}});
        click("#1");
        QVERIFY(structure().node(1).isSelected());
        click("3");
        type("4,5", Qt::Key_Tab); // to the z coordinate
        type("2", Qt::Key_Return);
        QCOMPARE(structure().node(1).toQPointF(), QPointF(4.5, 2));

        click("add load set");
        type("wind", Qt::Key_Return);
        save("tree");
        const int sets = structure().loadSet_n();
        QCOMPARE(structure().loadSet(sets - 1).name(), "wind");
        click("wind");
        key(Qt::Key_Escape);
        key(Qt::Key_Delete);
        QCOMPARE(structure().loadSet_n(), sets - 1);
        QCOMPARE(structure().beam_n(), 1);
    }

    void menuOfNode()
    {
        draw("beams", {{0, 0}, {3, 0}});
        QTest::mouseClick(window, Qt::RightButton, {}, pixel({3, 0}));
        QCoreApplication::processEvents();
        save("menu");
        type("5", Qt::Key_Return); // the first number is x
        QCOMPARE(structure().node(1).x(), 5);
        key(Qt::Key_Escape); // only closes the menu
        QVERIFY(isChecked("move"));
    }

    void temperature()
    {
        draw("beams", {{0, 0}, {3, 0}});
        choose("loads", "temperature");
        QTest::mouseClick(window, Qt::LeftButton, {}, pixel({1, 0}));
        key(Qt::Key_Up);
        layout();
        save("temperature");
        key(Qt::Key_Return);
        QCOMPARE(structure().load_n(), 1);
        QCOMPARE(structure().load(0).Px(), 30);
    }

    void tabs()
    {
        draw("beams", {{0, 0}, {3, 0}});
        trigger("new");
        QCOMPARE(structure().beam_n(), 0);
        QVERIFY(!isEnabled("undo"));
        trigger("closetab");
        QCOMPARE(structure().beam_n(), 1);
        save("tabs");
    }

    void drawAndUndo()
    {
        drawBeamWithLoads();
        QCOMPARE(structure().node(1).toQPointF(), QPointF(4, 2));
        QVERIFY(structure().node(1).hasSupport());
        QVERIFY(structure().load(0).Pz() > 0);
        const QUndoStack *undo = file()->undoStack();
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
        const int steps = file()->undoStack()->index();
        choose("loads", tool);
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
        QCOMPARE(file()->undoStack()->index(), steps + 1);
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
        choose("loads", "temperature");
        click({1, 2});
        key(Qt::Key_Up);
        key(Qt::Key_Return);
        click({1, 2});
        key(Qt::Key_Right); // the difference
        key(Qt::Key_Down);
        key(Qt::Key_Return);
        QCOMPARE(structure().load_n(), 2);
        QCOMPARE(structure().load(0).typ(), Load::tempChange);
        QCOMPARE(structure().load(0).Px(), 30.);
        QCOMPARE(structure().load(1).typ(), Load::tempDiffrence);
        QCOMPARE(structure().load(1).Pz(), 10.);
        trigger("move");
    }

    void largestRotation()
    {
        file()->structure()->setScaleU(0.1); // after large deformations
        draw("nodes", {{0, 2}});
        choose("loads", "forced rotation");
        draw("loads", {{0, 2}, {7, 2}});
        QCOMPARE(structure().load_n(), 1);
        QCOMPARE(qRadiansToDegrees(qAbs(structure().load(0).M())), fullArc);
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
        choose("loads", "forced rotation");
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
        choose("loads", tool);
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
            choose("hinges", names[i]);
            draw("hinges", {at});
            for(int j = 0; j < structure().beam_n(); j++)
                for(int k = 0; k < 6; k++)
                    QCOMPARE(structure().beam(j).joint(k), j == beam && k == i + 3 * right);
            trigger("undo");
            QCOMPARE(structure().beam_n(), 2);
        }
    }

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
            QCOMPARE(cellText({inList, last, column + i}), texts[i]);
            QCOMPARE(cellText({inList, rows, column + i}), ""); // the next one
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
        key(Qt::Key_F2);
        type("5"); // x, all is selected
        key(Qt::Key_Tab);
        type("3"); // z
        key(Qt::Key_Return);
        QCOMPARE(place(), QPointF(5, 3));
        key(Qt::Key_F2); // x again
        key(Qt::Key_Tab);
        type("4");
        key(Qt::Key_Return);
        QCOMPARE(place(), QPointF(5, 4));
        key(Qt::Key_Backtab, Qt::ShiftModifier); // no cell is open
        type("6");
        key(Qt::Key_Return);
        QCOMPARE(place(), QPointF(6, 4));

        write({loads, 0, 3}, "10");
        key(Qt::Key_Down); // the same column of the next load
        type("20");
        key(Qt::Key_Return);
        write({loads, 0, 3}, "30");
        key(Qt::Key_Escape);
        QCOMPARE(structure().load(0).Pz(), 10000.);
        QCOMPARE(structure().load(1).Pz(), 20000.);
    }

    void escapeWhileDragging()
    {
        draw("beams", {{0, 2}, {4, 2}});
        drag({4, 2}, {5, 3}, true);
        QCOMPARE(structure().node(1).toQPointF(), QPointF(4, 2));
    }

    void tabInTree()
    {
        addEverything();
        useTree(
            {{nodes, 0, 1}, {nodes, 0, 2}, {nodes, 0, 3}, {nodes, 1, 1}, {nodes, 1, 2}, {nodes, 2, 1}, {nodes, 2, 2}, {nodes, 3, 1}, {nodes, 3, 2}},
            {{nodes, 3, 1}, {nodes, 3, 2}});
        useTree( // with a list to choose from
            {{loads, 0, 0}, {loads, 0, 1}, {loads, 0, 2}, {loads, 0, 3}},
            {{loadSets, 2, 1}});
        QCOMPARE(file()->undoStack()->index(), file()->undoStack()->count());
    }

    // without the mouse
    void addSeveralInTree()
    {
        write({nodes, 0, 1}, "7");
        for(const char *number : {"1", "8", "2"})
        {
            key(Qt::Key_Tab);
            type(number);
        }
        key(Qt::Key_Return);
        QCOMPARE(structure().node_n(), 2);
        QCOMPARE(structure().node(1).toQPointF(), QPointF(8, 2));
    }

    void writesOpenCell()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("beam.colin");
        drawBeamWithLoads();
        QVERIFY(saveFile(path));
        write({nodes, 1, 1}, "5");
        trigger("save");
        colinFile saved("");
        QVERIFY(saved.open(path));
        QCOMPARE(saved.structure()->node(1).x(), 5.);
        write({nodes, 1, 1}, "6");
        click({2, 4}); // in the drawing
        QCOMPARE(structure().node(1).x(), 6.);
        write({nodes, 1, 1}, "7");
        trigger("closetab");
        QCOMPARE(structure().node(1).x(), 7.);
    }

    void activeCombination()
    {
        addEverything();
        const bool before = structure().isActiveCombination(0);
        openCell({combinations, 0, 2});
        QCOMPARE(structure().isActiveCombination(0), !before);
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
        const int rows = rowsBeside(path);
        QTest::mouseClick(window, Qt::RightButton, {}, place(path));
        click("delete");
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

    void explainResults()
    {
        const QPoint corner = viewport()->mapToScene(QPointF(0, 0)).toPoint();
        QTest::mouseMove(window, corner + QPoint(12, 36));
        QCoreApplication::processEvents();
        QVERIFY(shows("the displacements"));
        layout();
        QTest::mouseMove(window, corner + QPoint(12, 64)); // the second row
        QCoreApplication::processEvents();
        QVERIFY(shows("numbers"));
        QTest::mouseMove(window, pixel({2, 2}));
        QCoreApplication::processEvents();
        QVERIFY(!shows("numbers"));
    }

    void deleteSelection()
    {
        drawBeamWithLoads();
        draw("select", {{2, 2}});
        key(Qt::Key_Delete);
        QCOMPARE(structure().beam_n(), 0);
        QCOMPARE(structure().node_n(), 2);
        trigger("selectall");
        key(Qt::Key_Delete);
        QCOMPARE(structure().node_n(), 0);
    }

    void copyAndPaste()
    {
        drawBeamWithLoads();
        trigger("selectall");
        trigger("copy");
        trigger("new");
        layout();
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
        const int known = LIB.crossSection_n();
        for(const QString height : {"0.1", "0.2", "0.2"})
        {
            QGuiApplication::clipboard()->setText("<ColinClipboard version=\"0.02\"><crossSection name=\"box\" A=\"0.02\" I=\"1e-5\" h=\"" + height + "\"/></ColinClipboard>");
            trigger("paste");
        }
        QCOMPARE(LIB.crossSection_n(), known + 2);
        QVERIFY(shows("\"box(1)\"")); // the name "box" was taken
    }

    void saveAndOpen()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("beam.colin");
        drawBeamWithLoads();
        QVERIFY(saveFile(path));
        QVERIFY(QFile::exists(path));
        QVERIFY(!file()->isChanged());
        trigger("closetab");
        open(path);
        QCOMPARE(file()->path(), path);
        QCOMPARE(structure().beam_n(), 1);
        QCOMPARE(structure().load_n(), 2);
    }

    void openShowsWholeStructure()
    {
        open(EXAMPLES "/stable/materials-and-loads.colin");
        const QTransform t = toPixels();
        const QRectF visible = t.mapRect(structure().boundingRect());
        QVERIFY(viewport()->boundingRect().contains(visible));
        QVERIFY(visible.width() > viewport()->width() / 2);
        // the loads are not tiny
        QVERIFY(t.mapRect(structure().load(2).shape().boundingRect()).height() > 20);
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
        const Colin::Elements elements = Colin::numbers | Colin::joint; // calculating changes the scale of the loads
        const auto before = drawn(elements);
        trigger("calculate");
        QTRY_VERIFY(structure().isCalculated());
        QCOMPARE(drawn(elements), before);
        QVERIFY(drawn(elements | Colin::u) != before);
    }

    void reactionsOfCombinations()
    {
        calculateCombinations();
        const auto none = drawn({}), one = drawn(Colin::support);
        QVERIFY(one != none);
        file()->structure()->setActiveCombination(1, true);
        const auto both = drawn(Colin::support);
        QVERIFY(both != none);
        QVERIFY(both != one);
    }

    void loadBeingDrawn()
    {
        draw("beams", {{0, 0}, {4, 0}});
        choose("loads", "load on node");
        trigger("loads");
        click({0, 0});
        const QPointF mouse = toPixels().map(QPointF(0, 2));
        const std::optional<Load> load = file()->views()->at(0)->loadTo(mouse);
        QVERIFY(load);
        QCOMPARE(load->Px(), 0.);
        QVERIFY(load->Pz() < 0);
        trigger("move");
    }

    void hingesOfShortBeams() // the symbols are longer than the beams
    {
        open(EXAMPLES "/stable/portal-frame.colin");
        trigger("calculate");
        QTRY_VERIFY(structure().isCalculated());
        const QPointF node = toPixels().map(structure().node(0).toQPointF());
        file()->views()->at(0)->zoomAt(node, 0.001);
        for(const shape &s : drawn(Colin::beam | Colin::joint | Colin::u))
            QVERIFY(QLineF(s.path.boundingRect().center(), node).length() < 60);
    }

    void secondOrderTheory()
    {
        draw("beams", {{0, 2}, {4, 2}});
        Structure *tw = file()->structure();
        tw->setSupport(0, Support(Colin::DrawSupportHVM));
        tw->addLoad(Load(Load::nodeLoad, 1, -1e6, 1e3, 0, -1));
        QTRY_VERIFY(tw->isCalculated());
        const double first = tw->mMax();

        trigger("autocalculate"); // off, the switch calculates anyway
        trigger("secondorder");
        trigger("secondorder"); // stays on, and is no second step for undo
        QVERIFY(isChecked("secondorder"));
        QTRY_VERIFY(tw->isCalculated());
        QVERIFY(tw->mMax() > first);
        QVERIFY(shows("<sub>cr</sub>"));

        trigger("undo"); // it belongs to the file
        QTRY_VERIFY(tw->isCalculated());
        QCOMPARE(tw->mMax(), first);
        QVERIFY(!isChecked("secondorder"));
        trigger("redo");
        trigger("autocalculate");

        click("calculation");
        tw->setLoadValue(0, Load::X, -1e7); // it buckles
        QTRY_VERIFY(!tw->isCalculated() && shows("≤ 1") && !shows("Solution"));
    }

    void stepsOfAnUnstableStructure()
    {
        draw("beams", {{0, 2}, {4, 2}});
        Structure *tw = file()->structure();
        click("calculation");
        tw->setSupport(0, Support(Colin::DrawSupportHV));
        QTRY_VERIFY(shows("Global stiffness matrix") && !shows("Solution"));
        tw->setSupport(0, Support(Colin::DrawSupportHVM));
        QTRY_VERIFY(shows("Global stiffness matrix") && shows("Solution"));
    }

    void copyResults()
    {
        QGuiApplication::clipboard()->clear();
        trigger("copyresults"); // there are none
        QVERIFY(QGuiApplication::clipboard()->text().isEmpty());

        calculateCombinations();
        file()->structure()->setActiveCombination(1, true);
        trigger("copyresults");
        const QMimeData *copied = QGuiApplication::clipboard()->mimeData();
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
        file()->structure()->setActiveCombination(1, true);
        QCOMPARE(rows(beamTable(structure().activeResults(), 0, 2).at(0)), QStringList({"min: 0, 0, 1.633", "max: 0, 0, 3.265"}));
        const QList<resultBlock> right = nodeTable(&structure(), 1);
        QCOMPARE(rows(right.at(0)), QStringList({"beam 0, right min: 0, −3.265, 0", "beam 0, right max: 0, −1.633, 0"}));
        QCOMPARE(rows(right.at(1)), QStringList({"min: 0, −3.265, 0", "max: 0, −1.633, 0"}));
    }

    void zoomToolWithCtrl() // Ctrl is for the mouse wheel
    {
        const double zoom = toPixels().m11(), scale = structure().scaleP();
        choose("zoom", "zoom in");
        QTest::mouseClick(window, Qt::LeftButton, Qt::ControlModifier, pixel({1, 1}));
        QVERIFY(toPixels().m11() > zoom);
        QCOMPARE(structure().scaleP(), scale);
        trigger("move");
    }

    void highlightCombination()
    {
        calculateCombinations();
        structure().setActiveCombination(1, true);
        structure().setScaleM(1. / structure().result(1)->beams.at(0)->M(2)); // 1 m and 0.5 m
        trigger("zoomall");
        file()->views()->showAll();
        layout();
        save("combinations");

        const auto hover = [&](double y)
        {
            const int moments = 3; // the viewport
            const QPointF p = file()->views()->at(moments)->globalMatrix().map(QPointF(2, 2 + y));
            QTest::mouseMove(window, viewport(moments)->mapToScene(p).toPoint());
            QCoreApplication::processEvents();
        };
        hover(0.5);
        QCOMPARE(file()->views()->highlighted(), structure().result(0));
        save("highlighted");
        hover(1);
        QCOMPARE(file()->views()->highlighted(), structure().result(1));
        hover(0); // the beam itself
        QVERIFY(!file()->views()->highlighted());
        hover(1);
        QTest::mouseMove(window, QPoint(1, 1)); // not in a viewport
        QTRY_VERIFY(!file()->views()->highlighted());
    }

    void calculationPage()
    {
        program->open(QUrl::fromLocalFile(EXAMPLES "/stable/hinges-with-springs.colin"));
        layout();
        QVERIFY(file()->steps()->parts().isEmpty()); // opening a file would be slow
        click("calculation");
        QTRY_VERIFY(shows("Solution", findPage()));
        save("calculation");

        // the list of a title has room for its names
        QList<QQuickItem *> items;
        findItems(findPage(), &items);
        const auto box = std::find_if(items.begin(), items.end(), [](const QQuickItem *item)
                                      { return item->property("displayText").toString() == "#0"; });
        QVERIFY(box != items.end());
        QVERIFY((*box)->property("popup").value<QObject *>()->property("width").toReal() > 50);

        // the row is a force, the column a displacement
        items.clear();
        findItems(findPage(), &items);
        const auto modelOf = [](const QQuickItem *item)
        { return item->inherits("QQuickHeaderViewBase") ? nullptr : item->property("model").value<matrixModel *>(); };
        const auto k = std::find_if(items.begin(), items.end(), [&](const QQuickItem *item)
                                    { return modelOf(item) && modelOf(item)->columnCount() == 6 && modelOf(item)->part()->get().stiffness; });
        QVERIFY(k != items.end());
        const QSize cell = modelOf(*k)->cell();
        calculationMarks marks;
        const auto connection = connect(file()->steps(), &calculationSteps::pointed, this, [&](const calculationMarks &m)
                                        { marks = m; });
        QQuickItem *page = findPage();
        QMetaObject::invokeMethod(page, "scrollTo", QVariant(page->property("contentY").toReal() + (*k)->mapToItem(page, QPointF()).y() - 100));
        layout();
        const auto element = [&](int row, int column)
        { return (*k)->mapToScene(QPointF((column + 0.5) * cell.width(), (row + 0.5) * cell.height())).toPoint(); };

        QTest::mouseMove(window, element(1, 2));
        QCOMPARE(marks.forces, QList<Dof>({{-1, 0, 1}}));
        QCOMPARE(marks.displacements, QList<Dof>({{-1, 0, 2}}));
        save("calculationMatrix");
        QTest::mouseMove(window, element(1, 1));
        QCOMPARE(marks.forces, marks.displacements);
        QCOMPARE(marks.dofs().size(), 1); // one arrow with both names
        QTest::mouseClick(window, Qt::LeftButton, {}, element(1, 1));
        QVERIFY(structure().beam(0).isSelected());
        disconnect(connection);

        // the page keeps its position while it is short
        QMetaObject::invokeMethod(page, "scrollTo", QVariant(1e6));
        save("calculationEnd");
        const double position = page->property("contentY").toReal();
        trigger("autocalculate"); // off
        structure().moveNode(0, QPointF(0.1, 2));
        QTRY_VERIFY(!shows("Solution", findPage()));
        layout();
        QVERIFY(page->property("contentY").toReal() < position);
        trigger("calculate");
        QTRY_VERIFY(shows("Solution", findPage()));
        layout();
        QCOMPARE(page->property("contentY").toReal(), position);
    }

    void undoWithOpenCell() // it is written like for every other action
    {
        draw("nodes", {{1, 1}, {2, 2}});
        write({0, 0, 1}, "7");
        trigger("undo");
        QCOMPARE(structure().node_n(), 2);
        QCOMPARE(structure().node(0).x(), 1.);
        trigger("redo");
        QCOMPARE(structure().node(0).x(), 7.);
    }

    void openCellOfLibrary() // is written before something else happens
    {
        LIB.addMissing(CrossSection(0.01, 1e-4, 0.2, "first"));
        LIB.addMissing(CrossSection(0.02, 2e-4, 0.4, "second"));
        const int n = LIB.crossSection_n(), i = LIB.IndexFromCrossSectionByName("first"), j = LIB.IndexFromCrossSectionByName("second");
        trigger("library");
        click("first");
        type("CHANGED");
        click("second");
        QCOMPARE(LIB.crossSection(i).name(), "CHANGED");
        type("LAST");
        const QPoint cross(window->width() / 2 - 35, textPlace("CHANGED").y());
        QTest::mouseClick(window, Qt::LeftButton, {}, cross);
        QCOMPARE(LIB.crossSection_n(), n - 1);
        QCOMPARE(LIB.crossSection(j - 1).name(), "LAST");
    }

    void library()
    {
        LIB.addMissing(CrossSection(0.01, 1e-4, 0.2, "own"));
        LIB.setCurrentCrossSection(0);
        const int n = LIB.crossSection_n(), i = LIB.IndexFromCrossSectionByName("own");
        trigger("library");
        click("own");
        type("OTHER", Qt::Key_Tab);
        QCOMPARE(LIB.crossSectionNames().at(i), "OTHER");
        type("50", Qt::Key_Return); // the area
        QCOMPARE(LIB.crossSection(i).A(), 50 / unitSettings::instance().area().factor);
        click("OTHER", Qt::RightButton);
        click("use for new beams");
        QCOMPARE(LIB.currentCrossSection(), i);

        const QPoint own = textPlace("OTHER");
        QTest::mouseClick(window, Qt::LeftButton, {}, own + QPoint(0, 30)); // the last row
        type("NEW", Qt::Key_Return);
        QCOMPARE(LIB.crossSection_n(), n + 1);
        QCOMPARE(LIB.currentCrossSection(), n);
        QCOMPARE(LIB.crossSection(n).A(), LIB.crossSection(i).A()); // starts like the current one

        layout();
        QTest::mouseClick(window, Qt::LeftButton, {}, QPoint(60, own.y() + 60)); // the plus
        save("libraryMenu");
        click("IPE");
        save("librarySizes");
        click("IPE 80");
        QCOMPARE(LIB.crossSection(LIB.currentCrossSection()).name(), "IPE 80");
        save("library");

        click("delete unused");
        QVERIFY(!LIB.crossSectionNames().contains("OTHER"));
        QCOMPARE(program->canCleanLibrary(), true);
        trigger("previoustab");
        draw("nodes", {{1, 1}});
        QCOMPARE(program->canCleanLibrary(), false);
        trigger("library");
        save("libraryLocked");
    }

    void settings()
    {
        trigger("settings");
        save("settings");
        QVERIFY(!isEnabled("zoomall")); // there is no file
        click("N/m\u00b2");             // the list with the units
        click("kN/cm\u00b2");
        QCOMPARE(unitSettings::instance().chosen(unitSettings::Materials), 2);

        const QKeySequence keys(Qt::CTRL | Qt::Key_1);
        QMetaObject::invokeMethod(action("new"), "setKeys", QVariant(keys));
        trigger("previoustab");
        QCOMPARE(program->rowCount(), 2);
        press(keys);
        QCOMPARE(program->rowCount(), 3);
        trigger("settings");
        QList<QQuickItem *> items;
        findItems(window->contentItem(), &items);
        for(QQuickItem *item : std::as_const(items))
            if(item->metaObject()->indexOfMethod("restore()") >= 0)
                QMetaObject::invokeMethod(item, "restore");
        QCOMPARE(action("new")->property("keys").value<QKeySequence>(), QKeySequence(QKeySequence::New));
        while(program->rowCount() > 1)
            program->removeTab(1);
    }

    void panels()
    {
        for(const char *id : {"&file", "&edit"})
        {
            click(QLatin1String(id));
            save(id);
            key(Qt::Key_Escape);
        }
        for(const char *id : {"scaleforces", "view"})
        {
            trigger(id);
            QCoreApplication::processEvents();
            save(id);
            key(Qt::Key_Escape);
        }
    }
};

QTEST_MAIN(tst_ui)

#include "tst_ui.moc"
