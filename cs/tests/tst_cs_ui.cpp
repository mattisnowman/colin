// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include <QClipboard>
#include <QQuickTextDocument>

#include "csprogram.h"
#include "uitest.h"
#include "report.h"

Q_IMPORT_QML_PLUGIN(ColinCsPlugin)
Q_IMPORT_QML_PLUGIN(CommonPlugin)

class tst_cs_ui : public uiTest
{
    Q_OBJECT

    csProgram *program;

    csFile *file() const { return program->shown(); }
    editedSection *edited() const { return file()->edited(); }
    const QList<part> &parts() const { return edited()->current().parts; }
    sectionView *view() const { return file()->view(); }
    double area() const { return edited()->current().values().A; }

    drawingItem *drawing() const { return drawingOf(view()); }
    QPoint pixels(const QPointF &meters) const { return drawing()->mapToScene(view()->toPixels().map(meters)).toPoint(); }
    using uiTest::click;
    void click(const QPointF &meters, Qt::KeyboardModifiers keys = {}) const { QTest::mouseClick(window, Qt::LeftButton, keys, pixels(meters)); }
    void drag(const QPointF &from, const QPointF &to) { dragPixels(pixels(from), pixels(to)); }
    void draw(const QString &tool, const QList<QPointF> &clicks) const
    {
        trigger(tool);
        for(const QPointF &p : clicks)
            click(p);
        trigger("move");
    }

    void add(const part &p) const { edited()->add({p}, "add"); }
    void addRectangle(double x, double y, double b, double h) const { add(part(part::Rectangle, false, {{x, y}, {x + b, y + h}})); }
    void addAllTypes() const
    {
        addRectangle(0, 0, 0.2, 0.1);
        add(part(part::Circle, false, {{0.4, 0}, {0.5, 0}}));
        add(part::sector(false, {0.6, 0}, 0.1, 0, 90));
        add(part(part::Polygon, false, {{0, 0.3}, {0.2, 0.3}, {0, 0.5}}));
    }

    partModel *tree() const override { return file()->tree(); }

private slots:
    void initTestCase()
    {
        start("ColinCs");
        program = static_cast<csProgram *>(anyProgram());
    }

    void init() { startFile(); }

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

        trigger("drawholes"); // holes
        draw(QTest::currentDataTag(), clicks);
        trigger("drawholes");
        QVERIFY(parts()[1].isHole());
        QCOMPARE(area(), 0.);
    }

    void shiftDrawsHoles()
    {
        trigger("rectangle");
        QTest::sendKeyEvent(QTest::Press, window, Qt::Key_Shift, QString(), {});
        click({0, 0});
        click({0.1, 0.1});
        QTest::sendKeyEvent(QTest::Release, window, Qt::Key_Shift, QString(), {});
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
        key(Qt::Key_Escape); // only this one
        QVERIFY(isChecked("polygon"));
        click({0, 0});
        key(Qt::Key_Escape);
        key(Qt::Key_Escape);
        QVERIFY(isChecked("move"));
        QCOMPARE(parts().size(), 0);
    }

    void snap_data()
    {
        QTest::addColumn<QList<QPointF>>("clicks"); // of a circle, the last one is beside the expected point
        QTest::addColumn<QPointF>("expected");
        QTest::addColumn<QString>("to");
        QTest::newRow("grid") << QList<QPointF>{{0.1, 0.2}, {0.305, 0.194}} << QPointF(0.3, 0.2) << "grid";
        QTest::newRow("points") << QList<QPointF>{{0.1, 0.2}, {0.203, 0.104}} << QPointF(0.206, 0.108) << "points"; // the grid is as near
        QTest::newRow("orthogonal") << QList<QPointF>{{0.206, 0.108}, {0.211, 0.306}} << QPointF(0.206, 0.3) << "orthogonal";
    }

    void snap()
    {
        QFETCH(QList<QPointF>, clicks);
        QFETCH(QPointF, expected);
        QFETCH(QString, to);
        addRectangle(0, 0, 0.206, 0.108);
        const auto snapped = [&]
        {
            draw("circle", clicks);
            const QPointF p = parts().last().points()[1];
            press(QKeySequence::Undo); // the next one would snap to it
            return length(p - expected) < 1e-9;
        };
        QVERIFY(snapped());
        choose("snap", to); // off
        QVERIFY(!snapped());
        choose("snap", to);
        trigger("snap"); // nothing at all
        const bool off = !snapped();
        trigger("snap");
        QVERIFY(off);
    }

    void catchRange()
    {
        const QVariant before = program->property("snapRange");
        const auto width = [this]
        {
            draw("rectangle", {{0, 0}, {0.3 + 30 / view()->toPixels().m11(), 0.1}}); // 30 pixels beside the line
            const double w = parts().last().bounds().width();
            press(QKeySequence::Undo); // the next one would snap to it
            return w;
        };
        program->setProperty("snapRange", 20);
        QVERIFY(width() > 0.3);
        program->setProperty("snapRange", 40);
        QCOMPARE(width(), 0.3);
        program->setProperty("snapRange", before);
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
        QCOMPARE(edited()->selection(), QList<int>{0});
        drag({0.25, 0.15}, {-0.03, -0.03}); // also what it touches
        QCOMPARE(edited()->selection(), QList<int>({0, 1}));
        click({0.05, 0.05}, Qt::ControlModifier);
        QCOMPARE(edited()->selection(), QList<int>{1});
        press(QKeySequence::Delete);
        QCOMPARE(parts().size(), 1);
        trigger("move");
    }

    void roundCorners()
    {
        const double cut = 1 - M_PI / 4; // of a square
        addRectangle(0, 0, 0.2, 0.2);
        draw("round", {{0.2, 0.2}, {0.105, 0.206}}); // also the radius snaps
        QCOMPARE(area(), 0.04 - 0.01 * cut);
        press(QKeySequence::Undo);

        trigger("round");
        click({0.2, 0.2}, Qt::ControlModifier);
        click({0, 0}, Qt::ControlModifier);
        key(Qt::Key_Return);
        type("5", Qt::Key_Return); // cm
        QCOMPARE(area(), 0.04 - 2 * 0.0025 * cut);
        trigger("move");
    }

    void symmetric()
    {
        trigger("symmetric_y");
        draw("rectangle", {{-0.1, 0}, {0.1, 0.1}}); // nothing can be drawn on the left side
        QCOMPARE(parts()[0].bounds(), QRectF(0, 0, 0.1, 0.1));
        QCOMPARE(area(), 0.02);
        trigger("symmetric_x");
        QCOMPARE(area(), 0.04);
        press(QKeySequence::Undo);
        QCOMPARE(area(), 0.02);
        QVERIFY(!isChecked("symmetric_x"));
    }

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
        save("cs_tree");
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
        const QString hint = cellText({type, 0, 1});
        for(int column = 1; column <= numbers.size(); column++)
        {
            QCOMPARE(parts().size(), 0); // not before it is complete
            enter({type, 0, column}, numbers[column - 1]);
        }
        QCOMPARE(parts().size(), 1);
        QCOMPARE(area(), expected);
        QCOMPARE(cellText({type, 0, 1}), "1");
        QCOMPARE(cellText({type, 1, 1}), hint); // the next one is empty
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
        QTest::mouseClick(window, Qt::RightButton, {}, place({part::Polygon, 0, 1, 1}));
        click(QTest::currentDataTag());
        QCOMPARE(parts()[0].points().size(), points);
        press(QKeySequence::Undo);
        QCOMPARE(parts()[0].points().size(), 4);
    }

    void addPointsInTree()
    {
        addAllTypes();
        write({part::Polygon, 3, 3, 1}, "-10");
        for(const char *number : {"40", "-15", "20"})
        {
            key(Qt::Key_Tab);
            layout();
            type(number);
        }
        key(Qt::Key_Return);
        QCOMPARE(parts().last().points().size(), 5);
        QCOMPARE(parts().last().points().last(), QPointF(-0.15, 0.2));
    }

    void deleteWithOpenCell()
    {
        addRectangle(0, 0, 0.2, 0.1);
        addRectangle(0.5, 0, 0.3, 0.1);
        write({part::Rectangle, 0, 3}, "77");
        edited()->deleteSelection();
        QCOMPARE(parts().size(), 1);
        QCOMPARE(parts()[0].bounds().width(), 0.3);
    }

    void clipboard()
    {
        addRectangle(0, 0, 0.2, 0.1);
        press(QKeySequence::Copy);
        press(QKeySequence::Paste);
        QCOMPARE(parts()[1].bounds(), QRectF(0.2, 0, 0.2, 0.1)); // next to it
        press(QKeySequence::Cut);
        QCOMPARE(parts().size(), 1);
        press(QKeySequence::SelectAll);
        press(QKeySequence::Delete);
        QCOMPARE(parts().size(), 0);
        press(QKeySequence::Paste);
        QCOMPARE(area(), 0.02);
        trigger("copyforcolin");
        QVERIFY(QApplication::clipboard()->text().contains("A=\"0.02"));
    }

    void changeSelection()
    {
        addRectangle(0, 0, 0.2, 0.1);
        trigger("rotate");
        type("90", Qt::Key_Return);
        QCOMPARE(parts()[0].bounds().width(), 0.1);
        QCOMPARE(parts()[0].bounds().height(), 0.2);
        trigger("switchholes");
        QVERIFY(parts()[0].isHole());
    }

    void pointOrComma() // whatever the system uses
    {
        addRectangle(0, 0, 0.2, 0.1);
        for(const QString angle : {"22.5", "22,5", "45"})
        {
            trigger("rotate");
            type(angle, Qt::Key_Return);
        }
        QCOMPARE(parts()[0].bounds().height(), 0.2);
    }

    void saveAndOpen()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("beam.colin-cs");
        trigger("symmetric_y");
        addAllTypes();
        const section saved = edited()->current();
        QVERIFY(program->save(file(), QUrl::fromLocalFile(path)));
        QVERIFY(file()->undoStack()->isClean());
        trigger("closetab");
        program->open(QUrl::fromLocalFile(path));
        layout();
        QCOMPARE(file()->path(), path);
        QVERIFY(edited()->current() == saved);
        QVERIFY(drawing()->boundingRect().contains(view()->toPixels().mapRect(saved.extent())));
    }

    void units()
    {
        addRectangle(0, 0, 0.2, 0.1);
        QCOMPARE(cellText({0, 0, 3}), "20");
        program->settings()->setProperty("unit", 0); // mm
        QCOMPARE(cellText({0, 0, 3}), "200");
        enter({0, 0, 3}, "150");
        program->settings()->setProperty("unit", 1);
        QCOMPARE(parts()[0].bounds().width(), 0.15);
    }

    void writesOpenCell()
    {
        const QTemporaryDir dir;
        const QString path = dir.filePath("beam.colin-cs");
        addRectangle(0, 0, 0.2, 0.1);
        QVERIFY(program->save(file(), QUrl::fromLocalFile(path)));
        write({0, 0, 3}, "30");
        trigger("save");
        csFile saved("");
        QVERIFY(saved.open(path));
        QCOMPARE(saved.edited()->current().parts[0].bounds().width(), 0.3);
        write({0, 0, 3}, "40");
        trigger("closetab");
        QCOMPARE(parts().size(), 1); // it asks before
        QCOMPARE(parts()[0].bounds().width(), 0.4);
        key(Qt::Key_Escape);
        QCOMPARE(parts().size(), 1);
    }

    void mistakes()
    {
        addRectangle(0, 0, 0.2, 0.1);
        QVERIFY(file()->warnings().isEmpty());
        addRectangle(0.1, 0, 0.2, 0.1); // on the first one
        QVERIFY(!file()->warnings().isEmpty());
        press(QKeySequence::Undo);
        QVERIFY(file()->warnings().isEmpty());
    }

    void calculation()
    {
        addRectangle(0, 0, 0.2, 0.1);
        layout();
        click("calculation");
        layout();
        QList<QQuickItem *> all;
        findItems(window->contentItem(), &all);
        const auto page = std::find_if(all.begin(), all.end(), [](const QQuickItem *i)
                                       { return i->property("textDocument").isValid() && i->property("hoveredLink").isValid() && i->height() > 300; });
        QVERIFY(page != all.end());
        const QTextDocument *text = (*page)->property("textDocument").value<QQuickTextDocument *>()->textDocument();
        QVERIFY(text->toPlainText().contains(unit::all()[1].text(edited()->current().values().Ix, 4)));
        QVERIFY(!text->resource(QTextDocument::ImageResource, QUrl(sketchName(0, 0))).isNull());
        add(part(part::Polygon, false, {{0, 0.3}, {0.2, 0.3}, {0, 0.5}}));
        layout();
        save("cs_calculation");
    }
};

QTEST_MAIN(tst_cs_ui)

#include "tst_cs_ui.moc"
