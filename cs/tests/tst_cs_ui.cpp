// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Uses the window of Colin-cs like a user: with clicks and keys, and looks at
 * the cross section afterwards.
 */

#include <QCheckBox>
#include <QClipboard>
#include <QInputDialog>
#include <QSlider>

#include "mainwindow.h"
#include "newslabel.h"
#include "report.h"
#include "uitest.h"

class tst_cs_ui : public QObject
{
    Q_OBJECT

public:
    static void initMain() { uiTest::initMain("Colin-cs"); }

private:
    MainWindow *window;

    QStackedWidget *pages() const { return static_cast<QStackedWidget *>(window->centralWidget()); }
    filePage *page() const { return static_cast<filePage *>(pages()->currentWidget()); }
    const QList<part> &parts() const { return page()->doc()->current().parts; }
    canvas *view() const { return page()->view(); }
    double area() const { return page()->doc()->current().values().A; }

    QAction *action(const QString &name) const
    {
        const auto actions = window->findChildren<QAction *>();
        return *std::find_if(actions.begin(), actions.end(), [&](QAction *a)
                             { return a->text() == name; });
    }
    void trigger(const QString &name) const { action(name)->trigger(); }
    void press(const QKeySequence &shortcut) const
    {
        uiTest::activate(window);
        QTest::keySequence(window, shortcut);
    }

    QPoint pixels(const QPointF &meters) const { return view()->toPixels().map(meters).toPoint(); }
    void click(const QPointF &meters, Qt::KeyboardModifiers keys = {}) const { QTest::mouseClick(view(), Qt::LeftButton, keys, pixels(meters)); }
    void drag(const QPointF &from, const QPointF &to) const { uiTest::drag(view(), pixels(from), pixels(to)); }

    void draw(const QString &tool, const QList<QPointF> &clicks) const
    {
        trigger(tool);
        for(const QPointF &p : clicks)
            click(p);
        trigger("move");
    }

    QAbstractButton *panelButton(const QString &tool, const QString &name) const { return uiTest::panelButton(window, action(tool), name); }
    void setSnap(const QString &to, bool on) const { uiTest::setSnap(window, action("snap"), to, on); }

    void add(const part &p) const { page()->doc()->add({p}, "add"); }
    void addRectangle(double x, double y, double b, double h) const { add(part(part::Rectangle, false, {{x, y}, {x + b, y + h}})); }

    // part i is shown in list i of the tree
    void addAllTypes() const
    {
        addRectangle(0, 0, 0.2, 0.1);
        add(part(part::Circle, false, {{0.4, 0}, {0.5, 0}}));
        add(part::sector(false, {0.6, 0}, 0.1, 0, 90));
        add(part(part::Polygon, false, {{0, 0.3}, {0.2, 0.3}, {0, 0.5}}));
    }

    QModelIndex cell(const QList<int> &path) const { return uiTest::cell(page()->tree(), path); }

    QWidget *openCell(const QList<int> &path) const { return uiTest::openCell(window, page()->tree(), path); }

    void enter(const QList<int> &path, const QString &text) const { uiTest::enter(openCell(path), text); }

    // in the first list on the page with the settings
    void chooseSetting(const QString &name) const
    {
        press(tr("Ctrl+,"));
        QWidget *settings = pages()->currentWidget();
        settings->findChild<QComboBox *>()->setCurrentText(name);
        press(tr("Ctrl+W")); // back to the file
    }

    // in the dialog that is opened next
    static void enterNumber(const QString &number)
    {
        QTimer::singleShot(0, [number]
                           {
                               QInputDialog *dialog = qobject_cast<QInputDialog *>(QApplication::activeModalWidget());
                               QVERIFY(dialog);
                               QLineEdit *line = dialog->findChild<QLineEdit *>();
                               uiTest::type(line, number);
                               QTest::keyClick(line, Qt::Key_Return); });
    }

private slots:
    void initTestCase()
    {
        window = new MainWindow;
        window->resize(1280, 800);
        window->show();
    }

    void cleanupTestCase() { delete window; }

    void cleanup() { window->grab(); } // everything can be painted

    void init()
    {
        uiTest::activate(window);
        for(const char *to : {"grid", "points", "orthogonal"})
            setSnap(to, true);
        trigger("new");
    }

    void texts() { uiTest::checkTexts(); }

    // drawing

    void drawPart_data()
    {
        QTest::addColumn<QList<QPointF>>("clicks");
        QTest::addColumn<part::Type>("type");
        QTest::addColumn<double>("expected"); // the area
        QTest::newRow("rectangle") << QList<QPointF>{{0, 0}, {0.2, 0.3}} << part::Rectangle << 0.06;
        QTest::newRow("circle") << QList<QPointF>{{0.1, 0.1}, {0.2, 0.1}} << part::Circle << M_PI * 0.01;
        QTest::newRow("sector") << QList<QPointF>{{0, 0}, {0.2, 0}, {0, 0.2}} << part::Sector << M_PI * 0.01;
        QTest::newRow("polygon") << QList<QPointF>{{0, 0}, {0.3, 0}, {0, 0.3}, {0, 0}} << part::Polygon << 0.045;
    }

    void drawPart()
    {
        QFETCH(QList<QPointF>, clicks);
        QFETCH(part::Type, type);
        QFETCH(double, expected);
        draw(QTest::currentDataTag(), clicks);
        QCOMPARE(parts().size(), 1);
        QCOMPARE(parts()[0].type(), type);
        QCOMPARE(area(), expected);
        press(QKeySequence::Undo);
        QCOMPARE(parts().size(), 0);
        press(QKeySequence::Redo);
        QCOMPARE(area(), expected);

        press(tr("Ctrl+D")); // holes
        draw(QTest::currentDataTag(), clicks);
        press(tr("Ctrl+D"));
        QVERIFY(parts()[1].isHole());
        QCOMPARE(area(), 0.);
    }

    void shiftDrawsHoles()
    {
        trigger("rectangle");
        QTest::keyPress(window, Qt::Key_Shift);
        click({0, 0});
        click({0.1, 0.1});
        QTest::keyRelease(window, Qt::Key_Shift);
        click({0.2, 0});
        click({0.3, 0.1});
        QVERIFY(parts()[0].isHole());
        QVERIFY(!parts()[1].isHole());
        trigger("move");
    }

    void escape()
    {
        trigger("polygon");
        click({0, 0});
        click({0.1, 0});
        press(Qt::Key_Escape); // only this one
        QVERIFY(action("polygon")->isChecked());
        click({0, 0});
        press(Qt::Key_Escape);
        press(Qt::Key_Escape);
        QVERIFY(action("move")->isChecked());
        QCOMPARE(parts().size(), 0);
    }

    void snap_data()
    {
        QTest::addColumn<QList<QPointF>>("clicks"); // of a circle, the last one is beside the expected point
        QTest::addColumn<QPointF>("expected");
        QTest::newRow("grid") << QList<QPointF>{{0.1, 0.2}, {0.305, 0.194}} << QPointF(0.3, 0.2);
        QTest::newRow("points") << QList<QPointF>{{0.1, 0.2}, {0.203, 0.104}} << QPointF(0.206, 0.108); // the grid is as near
        QTest::newRow("orthogonal") << QList<QPointF>{{0.206, 0.108}, {0.211, 0.306}} << QPointF(0.206, 0.3);
    }

    void snap()
    {
        QFETCH(QList<QPointF>, clicks);
        QFETCH(QPointF, expected);
        addRectangle(0, 0, 0.206, 0.108);
        const auto snapped = [&]
        {
            draw("circle", clicks);
            const QPointF p = parts().last().points()[1];
            press(QKeySequence::Undo); // the next one would snap to it
            return length(p - expected) < 1e-9;
        };
        QVERIFY(snapped());
        setSnap(QTest::currentDataTag(), false);
        QVERIFY(!snapped());
        setSnap(QTest::currentDataTag(), true);
        trigger("snap"); // nothing at all
        const bool off = !snapped();
        trigger("snap");
        QVERIFY(off);
    }

    void catchRange()
    {
        QSlider *range = panelButton("snap", "grid")->parentWidget()->findChild<QSlider *>();
        const int before = range->value();
        const auto width = [this]
        {
            draw("rectangle", {{0, 0}, {0.3 + 30 / view()->toPixels().m11(), 0.1}}); // 30 pixels beside the line
            const double w = parts().last().bounds().width();
            press(QKeySequence::Undo); // the next one would snap to it
            return w;
        };
        range->setValue(20);
        QVERIFY(width() > 0.3);
        range->setValue(40);
        QCOMPARE(width(), 0.3);
        range->setValue(before);
    }

    void movePart()
    {
        addRectangle(0, 0, 0.1, 0.1);
        drag({0.05, 0.05}, {0.155, 0.146}); // the corner snaps to the grid
        QCOMPARE(parts()[0].bounds(), QRectF(0.1, 0.1, 0.1, 0.1));
        press(QKeySequence::Undo);
        QCOMPARE(parts()[0].bounds(), QRectF(0, 0, 0.1, 0.1));
        drag({0.1, 0.1}, {0.304, 0.195}); // a corner
        QCOMPARE(parts()[0].bounds(), QRectF(0, 0, 0.3, 0.2));
    }

    void selectWithFrame()
    {
        addRectangle(0, 0, 0.1, 0.1);
        addRectangle(0.2, 0, 0.1, 0.1);
        trigger("select");
        drag({-0.03, -0.03}, {0.25, 0.15}); // what is inside
        QCOMPARE(page()->doc()->selection(), QList<int>{0});
        drag({0.25, 0.15}, {-0.03, -0.03}); // also what it touches
        QCOMPARE(page()->doc()->selection(), QList<int>({0, 1}));
        click({0.05, 0.05}, Qt::ControlModifier);
        QCOMPARE(page()->doc()->selection(), QList<int>{1});
        QTest::keyClick(view(), Qt::Key_Delete);
        QCOMPARE(parts().size(), 1);
        trigger("move");
    }

    void roundCorners()
    {
        const double cut = 1 - M_PI / 4; // of a square
        addRectangle(0, 0, 0.2, 0.2);
        draw("round corners", {{0.2, 0.2}, {0.105, 0.206}}); // also the radius snaps
        QCOMPARE(area(), 0.04 - 0.01 * cut);
        press(QKeySequence::Undo);

        trigger("round corners");
        click({0.2, 0.2}, Qt::ControlModifier);
        click({0, 0}, Qt::ControlModifier);
        enterNumber("5"); // cm
        QTest::keyClick(view(), Qt::Key_Return);
        QCOMPARE(area(), 0.04 - 2 * 0.0025 * cut);
        trigger("move");
    }

    void symmetric()
    {
        trigger("symmetric about the y axis");
        draw("rectangle", {{-0.1, 0}, {0.1, 0.1}}); // nothing can be drawn on the left side
        QCOMPARE(parts()[0].bounds(), QRectF(0, 0, 0.1, 0.1));
        QCOMPARE(area(), 0.02);
        trigger("symmetric about the x axis");
        QCOMPARE(area(), 0.04);
        press(QKeySequence::Undo);
        QCOMPARE(area(), 0.02);
        QVERIFY(!action("symmetric about the x axis")->isChecked());
    }

    // tree

    void editInTree()
    {
        addAllTypes();
        for(int i = 0; i < parts().size(); i++)
            for(int k = 0; k < parts()[i].dimensions().size(); k++)
            {
                const dimension before = parts()[i].dimensions()[k];
                const QList<int> number = i == part::Polygon ? QList<int>{i, i, k / 2, 1 + k % 2} : QList<int>{i, i, 1 + k};
                enter(number, "7"); // cm or degrees
                enter(number, "a");
                if(before.kind == dimension::Size)
                    enter(number, "-1");
                QCOMPARE(parts()[i].dimensions()[k].value, before.kind == dimension::Angle ? 7 : 0.07);
                press(QKeySequence::Undo); // one step
                QCOMPARE(parts()[i].dimensions()[k].value, before.value);
            }
    }

    void addPointInTree()
    {
        addAllTypes();
        enter({part::Polygon, 3, 3, 1}, "-10");
        QCOMPARE(parts().last().points().size(), 3); // not before it is complete
        enter({part::Polygon, 3, 3, 2}, "40");
        QCOMPARE(parts().last().points().size(), 4);
        QCOMPARE(parts().last().area(), 0.03);
    }

    void switchHoleInTree()
    {
        addAllTypes();
        for(int i = 0; i < parts().size(); i++)
        {
            enter({i, i, 0}, "hole");
            QVERIFY(parts()[i].isHole());
        }
        press(QKeySequence::Undo);
        QVERIFY(!parts().last().isHole());
    }

    void addInTree_data()
    {
        QTest::addColumn<int>("type");
        QTest::addColumn<QStringList>("numbers"); // cm and degrees
        QTest::addColumn<double>("expected");     // the area
        QTest::newRow("rectangle") << int(part::Rectangle) << QStringList{"1", "2", "30", "20"} << 0.06;
        QTest::newRow("circle") << int(part::Circle) << QStringList{"1", "2", "10"} << M_PI * 0.01;
        QTest::newRow("sector") << int(part::Sector) << QStringList{"1", "2", "10", "90", "270"} << M_PI * 0.005;
    }

    void addInTree()
    {
        QFETCH(int, type);
        QFETCH(QStringList, numbers);
        QFETCH(double, expected);
        const QString hint = cell({type, 0, 1}).data().toString();
        for(int column = 1; column <= numbers.size(); column++)
        {
            QCOMPARE(parts().size(), 0); // not before it is complete
            enter({type, 0, column}, numbers[column - 1]);
        }
        QCOMPARE(parts().size(), 1);
        QCOMPARE(area(), expected);
        QCOMPARE(cell({type, 0, 1}).data().toString(), "1");
        QCOMPARE(cell({type, 1, 1}).data().toString(), hint); // the next one is empty
        press(QKeySequence::Undo);
        QCOMPARE(parts().size(), 0);
    }

    void pointMenuInTree_data()
    {
        QTest::addColumn<int>("points");
        QTest::newRow("insert a point behind") << 5;
        QTest::newRow("delete this point") << 3;
    }

    void pointMenuInTree()
    {
        QFETCH(int, points);
        add(part(part::Polygon, false, {{0, 0}, {0.2, 0}, {0.2, 0.2}, {0, 0.2}}));
        QWidget *tree = page()->tree()->viewport();
        page()->tree()->scrollTo(cell({part::Polygon, 0, 1, 1}));
        const QPoint point = page()->tree()->visualRect(cell({part::Polygon, 0, 1, 1})).center();
        uiTest::chooseInMenu(QTest::currentDataTag());
        QContextMenuEvent e(QContextMenuEvent::Mouse, point, tree->mapToGlobal(point));
        QApplication::sendEvent(tree, &e);
        QCOMPARE(parts()[0].points().size(), points);
        press(QKeySequence::Undo);
        QCOMPARE(parts()[0].points().size(), 4);
    }

    void keysInTree()
    {
        addRectangle(0, 0, 0.2, 0.1);
        press(Qt::Key_F2); // x
        uiTest::typeKeys("5");
        uiTest::pressKey(Qt::Key_Tab);
        uiTest::typeKeys("7");
        uiTest::pressKey(Qt::Key_Return);
        QCOMPARE(parts()[0].bounds(), QRectF(0.05, 0.07, 0.2, 0.1));
        uiTest::pressKey(Qt::Key_Backtab, Qt::ShiftModifier); // no cell is open
        uiTest::typeKeys("6");
        uiTest::pressKey(Qt::Key_Return);
        QCOMPARE(parts()[0].bounds(), QRectF(0.06, 0.07, 0.2, 0.1));
    }

    void useTree()
    {
        addAllTypes();
        add(part::sector(false, {0.9, 0}, 0.1, 0, 90)); // part 4
        const auto newPart = [](part::Type type)
        {
            QList<QList<int>> cells;
            for(int column = 1; column <= part::standard(type).dimensions().size(); column++)
                cells.append({type, 5, column});
            return cells;
        };
        uiTest::useTree(window, page()->tree(),
                        {{part::Rectangle, 0, 4}, {part::Rectangle, 0, 5}, {part::Rectangle, 5, 1}},
                        newPart(part::Rectangle));
        uiTest::useTree(window, page()->tree(), // with a list to choose from
                        {{part::Sector, 2, 0}, {part::Sector, 2, 1}, {part::Sector, 2, 2}},
                        newPart(part::Sector));
        uiTest::useTree(window, page()->tree(), // points
                        {{part::Polygon, 3, 1, 1}, {part::Polygon, 3, 1, 2}, {part::Polygon, 3, 2, 1}, {part::Polygon, 3, 2, 2}, {part::Polygon, 3, 3, 1}},
                        newPart(part::Circle));
        QCOMPARE(page()->doc()->undoStack()->count(), 5); // the parts
    }

    // without the mouse
    void addPointsInTree()
    {
        addAllTypes();
        uiTest::type(openCell({part::Polygon, 3, 3, 1}), "-10");
        for(const char *number : {"40", "-15", "20"})
        {
            uiTest::pressKey(Qt::Key_Tab);
            uiTest::typeKeys(number);
        }
        uiTest::pressKey(Qt::Key_Return);
        QCOMPARE(parts().last().points().size(), 5);
        QCOMPARE(parts().last().points().last(), QPointF(-0.15, 0.2));
    }

    // the value must not get into the next part
    void deleteWithOpenCell()
    {
        addRectangle(0, 0, 0.2, 0.1);
        addRectangle(0.5, 0, 0.3, 0.1);
        uiTest::type(openCell({part::Rectangle, 0, 3}), "77");
        page()->doc()->deleteSelection();
        QCOMPARE(parts().size(), 1);
        QCOMPARE(parts()[0].bounds().width(), 0.3);
    }

    // selection, files and calculation

    void clipboard()
    {
        addRectangle(0, 0, 0.2, 0.1);
        press(QKeySequence::Copy);
        press(QKeySequence::Paste);
        QCOMPARE(parts()[1].bounds(), QRectF(0.2, 0, 0.2, 0.1)); // next to it
        press(QKeySequence::Cut);
        QCOMPARE(parts().size(), 1);
        press(QKeySequence::SelectAll);
        QTest::keyClick(view(), Qt::Key_Delete);
        QCOMPARE(parts().size(), 0);
        press(QKeySequence::Paste);
        QCOMPARE(area(), 0.02);
        trigger("copy for Colin");
        QVERIFY(QApplication::clipboard()->text().contains("A=\"0.02"));
    }

    void changeSelection()
    {
        addRectangle(0, 0, 0.2, 0.1);
        enterNumber("90");
        trigger("rotate");
        QCOMPARE(parts()[0].bounds().width(), 0.1);
        QCOMPARE(parts()[0].bounds().height(), 0.2);
        press(tr("Ctrl+H"));
        QVERIFY(parts()[0].isHole());
    }

    void pointOrComma() // whatever the system uses
    {
        addRectangle(0, 0, 0.2, 0.1);
        for(const QString angle : {"22.5", "22,5", "45"})
        {
            enterNumber(angle);
            trigger("rotate");
        }
        QCOMPARE(parts()[0].bounds().height(), 0.2);
    }

    void saveAndOpen()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("beam.colin-cs");
        trigger("symmetric about the y axis");
        addAllTypes();
        const section saved = page()->doc()->current();
        uiTest::chooseFile(path);
        trigger("save as");
        QVERIFY(page()->doc()->undoStack()->isClean());
        press(tr("Ctrl+W"));
        uiTest::chooseFile(path);
        trigger("open");
        QCOMPARE(page()->doc()->path(), path);
        QVERIFY(page()->doc()->current() == saved);
        QVERIFY(QRectF(view()->rect()).contains(view()->toPixels().mapRect(saved.extent())));
    }

    void closeChangedFile()
    {
        addRectangle(0, 0, 0.2, 0.1);
        const int open = pages()->count();
        uiTest::answer(QMessageBox::Cancel);
        trigger("close tab");
        QCOMPARE(pages()->count(), open);
        uiTest::answer(QMessageBox::Discard);
        trigger("close tab");
        QTRY_COMPARE(pages()->count(), open - 1); // it is deleted later
    }

    void units()
    {
        addRectangle(0, 0, 0.2, 0.1);
        QCOMPARE(cell({0, 0, 3}).data().toString(), "20");
        chooseSetting("mm");
        QCOMPARE(cell({0, 0, 3}).data().toString(), "200");
        enter({0, 0, 3}, "150");
        chooseSetting("cm");
        QCOMPARE(parts()[0].bounds().width(), 0.15);
    }

    void writesOpenCell()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("beam.colin-cs");
        const document *doc = page()->doc(); // closing the window can show another changed file
        const auto width = [doc]
        { return doc->current().parts[0].bounds().width(); };
        addRectangle(0, 0, 0.2, 0.1);
        uiTest::chooseFile(path);
        trigger("save as");
        uiTest::type(openCell({0, 0, 3}), "30");
        trigger("save");
        document saved;
        QVERIFY(saved.open(path));
        QCOMPARE(saved.current().parts[0].bounds().width(), 0.3);
        uiTest::type(openCell({0, 0, 3}), "40");
        uiTest::answer(QMessageBox::Cancel);
        trigger("close tab");
        QCOMPARE(width(), 0.4);
        uiTest::type(openCell({0, 0, 3}), "50");
        uiTest::clickButton("don't quit");
        window->close();
        QCOMPARE(width(), 0.5);
    }

    void quit()
    {
        const QTemporaryDir dir;
        QList<document *> docs;
        for(const char *name : {"saved.colin-cs", "discarded.colin-cs"})
        {
            trigger("new");
            uiTest::chooseFile(dir.filePath(name));
            trigger("save as");
            addRectangle(0, 0, 0.2, 0.1);
            docs.append(page()->doc());
        }
        QTimer::singleShot(0, []
                           {
                               for(QCheckBox *file : QApplication::activeModalWidget()->findChildren<QCheckBox *>())
                                   file->setChecked(file->text() == "saved.colin-cs"); });
        uiTest::clickButton("save selected");
        QVERIFY(window->close());
        window->show();
        QVERIFY(!docs[0]->isChanged());
        QVERIFY(docs[1]->isChanged());
    }

    void mistakes()
    {
        const newsLabel *news = view()->findChild<newsLabel *>();
        addRectangle(0, 0, 0.2, 0.1);
        QVERIFY(!news->isVisible());
        addRectangle(0.1, 0, 0.2, 0.1); // on the first one
        QVERIFY(news->isVisible());
        press(QKeySequence::Undo);
        QVERIFY(!news->isVisible());
    }

    void calculation()
    {
        addRectangle(0, 0, 0.2, 0.1);
        page()->sideBar()->setCurrentIndex(1);
        const QTextBrowser *text = static_cast<QTextBrowser *>(page()->sideBar()->currentWidget());
        QVERIFY(text->toPlainText().contains(unit::all()[1].text(page()->doc()->current().values().Ix, 4)));
        QVERIFY(!text->document()->resource(QTextDocument::ImageResource, QUrl(sketchName(0, 0))).isNull());
    }
};

QTEST_MAIN(tst_cs_ui)

#include "tst_cs_ui.moc"
