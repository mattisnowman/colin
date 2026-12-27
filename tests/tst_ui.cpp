// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Uses the window of Colin like a user: with clicks and keys, and looks at the
 * structure afterwards. No screen is needed, and the settings of the user are
 * not touched.
 */

#include <QLineEdit>
#include <QScrollBar>
#include <QtTest>

#include "document.h"
#include "mainwindow.h"
#include "shortcutsettings.h"

class tst_ui : public QObject
{
    Q_OBJECT

public:
    static void initMain() // called before the application is created
    {
        static const QTemporaryDir settings;
        QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, settings.path());
        qputenv("QT_QPA_PLATFORM", "offscreen");
    }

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
        draw("loads", {{0, 2}, {0, 1}, {4, 2}, {4, 1}});
        QCOMPARE(structure().beam_n(), 1);
        QCOMPARE(structure().load_n(), 2);
    }

    QModelIndex cell(const list &l, const int &row, const int &column) const
    {
        const QAbstractItemModel *model = page()->tree()->model();
        return model->index(row, column, model->index(l, 0));
    }

    // clicks on a cell of the tree and writes into it, it stays open
    void write(const QModelIndex &cell, const QString &text)
    {
        treeView *tree = page()->tree();
        tree->scrollTo(cell);
        QTest::mouseClick(tree->viewport(), Qt::LeftButton, {}, tree->visualRect(cell).center());
        QLineEdit *editor = qobject_cast<QLineEdit *>(QApplication::focusWidget());
        QVERIFY(editor);
        editor->selectAll();
        QTest::keyClicks(editor, text);
    }

    void enter(const QModelIndex &cell, const QString &text)
    {
        write(cell, text);
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Return);
        QApplication::processEvents(); // Qt writes the value later
    }

    // does the action and answers its file dialog
    void withFile(const QString &action, const QString &path)
    {
        QTimer::singleShot(0, this, [path]
                           {
                               QFileDialog *dialog = qobject_cast<QFileDialog *>(QApplication::activeModalWidget());
                               QVERIFY(dialog);
                               dialog->selectFile(path);
                               static_cast<QDialog *>(dialog)->accept(); });
        trigger(action);
        window->activateWindow();
    }

private slots:
    void initTestCase()
    {
        window = new MainWindow;
        window->resize(1280, 800);
        window->show();
        QVERIFY(QTest::qWaitForWindowActive(window));
    }

    void cleanupTestCase() { delete window; }

    void init() { trigger("new"); }

    void drawStructure()
    {
        drawBeamWithLoads();
        QCOMPARE(structure().node_n(), 2);
        QCOMPARE(structure().node(1).toQPointF(), QPointF(4, 2));
        QVERIFY(structure().node(1).hasSupport());
        QVERIFY(structure().load(0).Pz() > 0);
        QCOMPARE(structure().load(0).Px(), 0.);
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
        const auto pixels = [this](const QPointF &meters)
        { return view()->globalMatrix().map(meters).toPoint(); };
        QTest::mousePress(view(), Qt::LeftButton, {}, pixels({4, 2}));
        QTest::mouseMove(view(), pixels({4, 2.5}));
        QTest::mouseMove(view(), pixels({4, 3}));
        QTest::mouseRelease(view(), Qt::LeftButton, {}, pixels({4, 3}));
        QCOMPARE(structure().node(1).toQPointF(), QPointF(4, 3));
        trigger("undo");
        QCOMPARE(structure().node(1).toQPointF(), QPointF(4, 2));
    }

    void editInTree()
    {
        drawBeamWithLoads();
        enter(cell(loads, 1, 3), "5000");
        QCOMPARE(structure().load(1).Pz(), 5000.);
        enter(cell(loads, 1, 3), "wrong");
        QCOMPARE(structure().load(1).Pz(), 5000.);
        enter(cell(loads, 1, 3), "20,5"); // the comma of the German number pad
        QCOMPARE(structure().load(1).Pz(), 20.5);
        enter(cell(nodes, 1, 1), "5");
        QCOMPARE(structure().node(1).toQPointF(), QPointF(5, 2));
    }

    // the value must not get into another load
    void deleteWithOpenCell()
    {
        drawBeamWithLoads();
        const double before = structure().load(1).Pz();
        write(cell(loads, 0, 3), "777");
        trigger("delete");
        QCOMPARE(structure().load_n(), 1);
        QCOMPARE(structure().load(0).Pz(), before);
    }

    void deleteLoadSetWithOpenFactor()
    {
        Structure *tw = page()->doc()->structure();
        tw->addLoadSet(LoadSet("dead"));
        tw->addLoadSet(LoadSet("live"));
        Combination both("both");
        both.addLoadSet(0, 1);
        both.addLoadSet(1, 1.5);
        tw->addCombination(both);
        write(cell(combinations, 0, 0).model()->index(0, 2, cell(combinations, 0, 0)), "777");
        trigger("delete");
        page()->tree()->viewport()->setFocus(); // an open cell would write its value
        QCOMPARE(tw->combination(0).count(), 1);
        QCOMPARE(tw->combination(0).fac(0), 1.5);
    }

    void undoWithOpenCell()
    {
        drawBeamWithLoads();
        write(cell(loads, 1, 3), "777");
        trigger("undo");
        trigger("undo");
        QCOMPARE(structure().load_n(), 0);
        trigger("redo");
        trigger("redo");
        QCOMPARE(structure().load_n(), 2);
    }

    void rowsKeepHeight()
    {
        const int height = page()->tree()->visualRect(cell(nodes, 0, 0)).height();
        QScrollBar *bar = page()->tree()->horizontalScrollBar();
        QVERIFY(bar->maximum() > 0);
        bar->setValue(bar->maximum()); // the icons are not visible
        draw("nodes", {{0, 2}});
        QCOMPARE(page()->tree()->visualRect(cell(nodes, 0, 1)).height(), height);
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
        enter(cell(nodes, 1, 1), "5"); // the results are gone
        QVERIFY(!structure().isCalculated());
    }
};

QTEST_MAIN(tst_ui)

#include "tst_ui.moc"
