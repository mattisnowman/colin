// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef UITEST_H
#define UITEST_H

#include <QQmlApplicationEngine>
#include <QQmlExtensionPlugin>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QtTest>
#include <private/qquickwindow_p.h>
#include <qpa/qwindowsysteminterface.h>

#include "appearance.h"
#include "drawingitem.h"
#include "objectmodel.h"
#include "program.h"

/* Uses a window of Qt Quick like a user. It is never visible.
 * There is only one for all tests: the shortcuts exist only once */
class uiTest : public QObject
{
    Q_OBJECT

public:
    static void initMain() // no screen is needed, only the pictures are drawn by the graphics card
    {
        if(!qEnvironmentVariableIsSet("PICTURES"))
            qputenv("QT_QPA_PLATFORM", "offscreen");
    }

protected:
    virtual objectModel *tree() const = 0;

    std::unique_ptr<QQmlApplicationEngine> engine;
    QQuickWindow *window = nullptr;

    void start(const QString &module)
    {
        static const QTemporaryDir settings;
        QCoreApplication::setOrganizationName("test");
        QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, settings.path());
        appearance::instance().setScheme(qEnvironmentVariableIsSet("DARK") ? appearance::Dark : appearance::Light);
        QQuickStyle::setStyle("Fusion");
        QQuickWindow::setTextRenderType(QQuickWindow::NativeTextRendering);

        engine.reset(new QQmlApplicationEngine);
        engine->setOutputWarningsToStandardError(true);
        engine->setInitialProperties({{"visible", false}});
        engine->loadFromModule(module, "Main");
        window = static_cast<QQuickWindow *>(engine->rootObjects().value(0));
        window->create();
        window->contentItem()->setSize({}); // the menus are in the middle otherwise, nothing resizes a hidden window
        window->contentItem()->setSize(window->size());
        window->grabWindow(); // starts the graphics
    }
    // the settings of the program stay, the file is a new one
    void startFile()
    {
        ::program *p = anyProgram();
        p->newFile();
        while(p->rowCount() > 1)
            p->removeTab(p->current() == 0 ? 1 : 0);
        trigger("move");
        layout();
    }
    void layout() const { QQuickWindowPrivate::get(window)->polishItems(); } // everything gets its place
    ::program *anyProgram() const { return window->property("program").value<::program *>(); }
    QList<QObject *> actions() const
    {
        const QQmlListReference all(window->property("actions").value<QObject *>(), "all");
        QList<QObject *> list;
        for(int i = 0; i < all.count(); i++)
            list.append(all.at(i));
        return list;
    }
    QObject *action(const QString &name) const
    {
        for(QObject *a : actions())
            if(a->property("name") == name)
                return a;
        qWarning() << "no action" << name;
        return nullptr;
    }
    void trigger(const QString &name) const { QMetaObject::invokeMethod(action(name), "trigger"); }
    bool isChecked(const QString &name) const { return action(name)->property("checked").toBool(); }
    bool isEnabled(const QString &name) const { return action(name)->property("enabled").toBool(); }

    // the panel below a button of the toolbar
    QObject *panel(const QString &name) const
    {
        QList<QQuickItem *> all;
        findItems(window->contentItem(), &all);
        for(const QQuickItem *item : std::as_const(all))
            if(QObject *p = item->property("panel").value<QObject *>(); p && item->property("action").value<QObject *>() == action(name))
                return p;
        qWarning() << "no panel" << name;
        return nullptr;
    }
    int valueOf(const QString &name, const QString &choice) const
    {
        const QQmlListReference all(panel(name), "choices");
        for(int i = 0; i < all.count(); i++)
            if(all.at(i)->property("text") == choice)
                return all.at(i)->property("value").toInt();
        qWarning() << "no choice" << choice;
        return 0;
    }
    void choose(const QString &name, const QString &choice) const { QMetaObject::invokeMethod(panel(name), "clicked", valueOf(name, choice)); }

    template <typename T>
    static void findItems(QQuickItem *item, QList<T *> *found) // the visible ones
    {
        if(!item->isVisible())
            return;
        if(T *t = qobject_cast<T *>(item))
            found->append(t);
        for(QQuickItem *child : item->childItems())
            findItems(child, found);
    }
    drawingItem *drawingOf(const drawingView *view) const
    {
        QList<drawingItem *> all;
        findItems(window->contentItem(), &all);
        const auto found = std::find_if(all.begin(), all.end(), [view](const drawingItem *d)
                                        { return d->view() == view; });
        return found == all.end() ? nullptr : *found;
    }
    QPoint textPlace(const QString &text) const // of the last item with this text, menus are at the end
    {
        QList<QQuickItem *> all;
        findItems(window->contentItem(), &all);
        for(QQuickItem *item : QList(all.rbegin(), all.rend()))
            if(item->property("text") == text)
                return item->mapToScene(item->boundingRect().center()).toPoint();
        qWarning() << "not visible:" << text;
        return {};
    }
    void click(const QString &text, Qt::MouseButton button = Qt::LeftButton, Qt::KeyboardModifiers modifiers = {})
    {
        layout();
        QTest::mouseClick(window, button, modifiers, textPlace(text));
        QCoreApplication::processEvents();
    }
    bool shows(const QString &text, QQuickItem *in = nullptr) const
    {
        QList<QQuickItem *> all;
        findItems(in ? in : window->contentItem(), &all);
        return std::any_of(all.begin(), all.end(), [&](const QQuickItem *item)
                           { return item->property("text").toString().contains(text); });
    }
    void dragPixels(const QPoint &start, const QPoint &end, bool escape = false)
    {
        QTest::mousePress(window, Qt::LeftButton, {}, start);
        QTest::mouseMove(window, (start + end) / 2);
        if(escape)
            key(Qt::Key_Escape);
        QTest::mouseMove(window, end);
        QTest::mouseRelease(window, Qt::LeftButton, {}, end);
    }
    void press(const QKeySequence &shortcut) { key(shortcut[0].key(), shortcut[0].keyboardModifiers()); }
    void key(Qt::Key k, Qt::KeyboardModifiers modifiers = {}, const QString &text = {})
    {
        // the window is never visible, the system can take the focus away at any time
        QWindowSystemInterface::handleFocusWindowChanged<QWindowSystemInterface::SynchronousDelivery>(window);
        QTest::sendKeyEvent(QTest::Click, window, k, text, modifiers);
    }
    void type(const QString &text)
    {
        for(const QChar c : text)
            key(Qt::Key(c.toUpper().unicode()), {}, c);
    }
    void type(const QString &text, Qt::Key end)
    {
        type(text);
        key(end);
        QCoreApplication::processEvents();
    }

    // The cells of the tree are {list, object, column}, or {list, object, part, column} for what is below an object

    QPoint cell(const QList<int> &path) const
    {
        tree()->refresh();
        const bool isPart = path.size() == 4;
        const int object = tree()->rowOf(path[0], path[1], -1);
        if(isPart && !tree()->isOpen(object))
            tree()->toggle(object);
        return QPoint(path.last(), isPart ? tree()->rowOf(path[0], path[1], path[2]) : object);
    }
    QString cellText(const QList<int> &path) const { return tree()->text(cell(path)); }
    QQuickItem *treeItem() const
    {
        QList<QQuickItem *> all;
        findItems(window->contentItem(), &all);
        return *std::find_if(all.begin(), all.end(), [](const QQuickItem *i)
                             { return i->property("noCell").isValid(); });
    }
    QPoint place(const QList<int> &path) const // makes it visible
    {
        const QPoint c = cell(path);
        layout();
        QQuickItem *view = treeItem();
        QMetaObject::invokeMethod(view, "positionViewAtIndex", c.y(), 4); // ListView.Contain
        layout();
        const double width = view->property("otherWidth").toDouble(), middle = c.x() ? tree()->firstWidth() + (c.x() - 0.5) * width : 60;
        view->setProperty("contentX", qMax(0., middle + width / 2 + 20 - view->width()));
        layout();
        const double x = middle - view->property("contentX").toDouble(),
                     y = (c.y() + 0.5) * view->property("rowHeight").toDouble() - view->property("contentY").toDouble();
        return view->mapToScene(QPointF(x, y)).toPoint();
    }
    void openCell(const QList<int> &path, Qt::KeyboardModifiers modifiers = {})
    {
        QTest::mouseClick(window, Qt::LeftButton, modifiers, place(path));
        layout();
    }
    bool isOpen(const QList<int> &path) const { return treeItem()->property("editing").toPoint() == cell(path); }
    void write(const QList<int> &path, const QString &text) // the cell stays open
    {
        openCell(path);
        type(text);
    }
    void enter(const QList<int> &path, const QString &text)
    {
        openCell(path);
        for(const QVariant &choice : tree()->choices(cell(path))["all"].toList())
            if(choice.toMap()["name"] == text) // from the list
            {
                const QPoint c = cell(path);
                QTest::mouseClick(window, Qt::LeftButton, {}, place(path) + QPoint(c.x() ? int(treeItem()->property("otherWidth").toDouble() / 2) - 8 : tree()->firstWidth() - 60 - 8, 0));
                click(text);
                return;
            }
        type(text, Qt::Key_Return);
    }
    // The trees of both programs are used in the same way. cells: in the order of Tab,
    // newObject: the ones of the last row of a list
    void useTree(const QList<QList<int>> &cells, const QList<QList<int>> &newObject)
    {
        openCell(cells[0]);
        QVERIFY(isOpen(cells[0]));
        for(int i = 1; i < cells.size(); i++)
        {
            key(Qt::Key_Tab);
            QVERIFY2(isOpen(cells[i]), qPrintable(QString("Tab %1").arg(i)));
        }
        for(int i = cells.size() - 2; i >= 0; i--)
        {
            key(Qt::Key_Backtab, Qt::ShiftModifier);
            QVERIFY2(isOpen(cells[i]), qPrintable(QString("Backtab %1").arg(i)));
        }
        key(Qt::Key_Down);
        QCOMPARE(treeItem()->property("editing").toPoint(), cell(cells[0]) + QPoint(0, 1));
        key(Qt::Key_Up);
        QVERIFY(isOpen(cells[0]));
        key(Qt::Key_Escape);
        QVERIFY(!isOpen(cells[0]));
        trigger("editintree");
        QVERIFY(isOpen({cells[0][0], cells[0][1], 1}));
        key(Qt::Key_Escape);
        for(const Qt::KeyboardModifier modifier : {Qt::ControlModifier, Qt::ShiftModifier}) // select several rows
        {
            openCell(cells.last(), modifier);
            QVERIFY(!isOpen(cells.last()));
        }

        openCell(newObject[0]);
        for(int i = 1; i <= newObject.size(); i++)
        {
            key(Qt::Key_Tab);
            QVERIFY2(isOpen(newObject[i % newObject.size()]), qPrintable(QString("Tab in the last row %1").arg(i)));
        }
        key(Qt::Key_Escape);
    }
    // the rules for texts in DESIGN.md
    void checkTexts() const
    {
        QVERIFY(!actions().isEmpty());
        for(const QObject *a : actions())
        {
            const QString name = a->property("text").toString(), description = a->property("description").toString();
            QVERIFY2(name.at(0).isLower(), qPrintable(name));
            QVERIFY2(description.isEmpty() || (description.at(0).isUpper() && description.endsWith('.')), qPrintable(description));
        }
    }
    void save(const QString &name) // to look at it: PICTURES=folder [DARK=1] tst_ui
    {
        QList<QQuickItem *> items;
        findItems(window->contentItem(), &items);
        for(const int renderer : {1, 4}) // otherwise a Shape is only in the first picture
        {
            for(QQuickItem *item : items)
                if(item->inherits("QQuickShape"))
                    item->setProperty("preferredRendererType", renderer);
            layout();
        }
        QImage picture = window->grabWindow();
        QVERIFY(!picture.isNull());
        if(qEnvironmentVariableIsSet("PICTURES"))
            picture.save(qEnvironmentVariable("PICTURES") + "/" + name + ".png");
    }
};

#endif // UITEST_H
