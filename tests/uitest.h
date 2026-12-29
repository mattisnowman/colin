// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef UITEST_H
#define UITEST_H

#include <QAbstractItemView>
#include <QComboBox>
#include <QFileDialog>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QToolButton>
#include <QTreeView>
#include <QtTest>

#include "shortcutsettings.h"

/* To use the windows of Colin and Colin-cs like a user */
namespace uiTest
{
    // No screen is needed, and the settings of the user are not touched. Before the application is created
    inline void initMain(const QString &program)
    {
        static const QTemporaryDir settings;
        QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, settings.path());
        QCoreApplication::setOrganizationName("clazzes.org");
        QCoreApplication::setApplicationName(program);
        qputenv("QT_QPA_PLATFORM", "offscreen");
    }

    inline void activate(QWidget *window) // offscreen it is not after a dialog or a menu
    {
        window->activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(window));
    }

    inline void drag(QWidget *widget, const QPoint &start, const QPoint &end, bool escape = false)
    {
        QTest::mousePress(widget, Qt::LeftButton, {}, start);
        QTest::mouseMove(widget, (start + end) / 2);
        if(escape)
            QTest::keyClick(widget->window()->windowHandle(), Qt::Key_Escape);
        QTest::mouseMove(widget, end);
        QTest::mouseRelease(widget, Qt::LeftButton, {}, end);
    }

    // a key for the widget with the focus
    inline void pressKey(Qt::Key key, Qt::KeyboardModifiers modifiers = {})
    {
        QTest::keyClick(QApplication::focusWidget(), key, modifiers);
        QApplication::processEvents(); // Qt writes the value of a cell later
    }

    inline void typeKeys(const QString &text)
    {
        QTest::keyClicks(QApplication::focusWidget(), text);
    }

    // {list, row, column} of a tree, or {list, row, part, column} for the rows below an object
    inline QModelIndex cell(const QTreeView *tree, const QList<int> &path)
    {
        QModelIndex row;
        for(int i = 0; i < path.size() - 1; i++)
            row = tree->model()->index(path.at(i), 0, row);
        return row.siblingAtColumn(path.last());
    }

    // the rules for texts in DESIGN.md
    inline void checkTexts()
    {
        for(const act &a : shortcutSettings::instance().actions())
        {
            const QString name = a.a->text(), description = a.a->whatsThis();
            QVERIFY2(name.at(0).isLower(), qPrintable(name));
            QVERIFY2(description.isEmpty() || (description.at(0).isUpper() && description.endsWith('.')), qPrintable(description));
        }
    }

    // clicks on it, nullptr if it does not open
    inline QWidget *openCell(QWidget *window, QTreeView *tree, const QList<int> &path, Qt::KeyboardModifiers modifiers = {})
    {
        activate(window);
        tree->scrollTo(cell(tree, path)); // also opens its object
        QTest::mouseClick(tree->viewport(), Qt::LeftButton, modifiers, tree->visualRect(cell(tree, path)).center());
        return tree->indexWidget(cell(tree, path));
    }

    // The trees of both programs are used in the same way. cells: in the order of Tab,
    // newObject: the ones of the last row of a list
    inline void useTree(QWidget *window, QTreeView *tree, const QList<QList<int>> &cells, const QList<QList<int>> &newObject)
    {
        const auto isOpen = [tree](const QModelIndex &i)
        { return tree->currentIndex() == i && tree->indexWidget(i); };

        QVERIFY(openCell(window, tree, cells[0]));
        for(int i = 1; i < cells.size(); i++)
        {
            pressKey(Qt::Key_Tab);
            QVERIFY2(isOpen(cell(tree, cells[i])), qPrintable(QString("Tab %1").arg(i)));
        }
        for(int i = cells.size() - 2; i >= 0; i--)
        {
            pressKey(Qt::Key_Backtab, Qt::ShiftModifier);
            QVERIFY2(isOpen(cell(tree, cells[i])), qPrintable(QString("Backtab %1").arg(i)));
        }
        const QModelIndex first = cell(tree, cells[0]), below = tree->indexBelow(first).siblingAtColumn(first.column());
        pressKey(Qt::Key_Down);
        QVERIFY(isOpen(below));
        pressKey(Qt::Key_Up);
        QVERIFY(isOpen(first));
        pressKey(Qt::Key_Escape);
        QVERIFY(!tree->indexWidget(first));
        pressKey(Qt::Key_F2);
        QVERIFY(isOpen(first.siblingAtColumn(1)));
        pressKey(Qt::Key_Escape);
        QVERIFY(!openCell(window, tree, cells.last(), Qt::ControlModifier)); // selects several rows
        QVERIFY(!openCell(window, tree, cells.last(), Qt::ShiftModifier));

        QVERIFY(openCell(window, tree, newObject[0]));
        for(int i = 1; i <= newObject.size(); i++)
        {
            pressKey(Qt::Key_Tab);
            QVERIFY2(isOpen(cell(tree, newObject[i % newObject.size()])), qPrintable(QString("Tab in the last row %1").arg(i)));
        }
        pressKey(Qt::Key_Escape);
        pressKey(Qt::Key_F2);
        QVERIFY(isOpen(cell(tree, newObject[0])));
        pressKey(Qt::Key_Escape);
        typeKeys("5"); // no cell is open, Qt searches in all rows
    }

    // into the editor of a cell
    inline void type(QWidget *editor, const QString &text)
    {
        const QComboBox *choices = qobject_cast<QComboBox *>(editor);
        QLineEdit *line = choices ? choices->lineEdit() : qobject_cast<QLineEdit *>(editor);
        QVERIFY(line);
        line->selectAll();
        QTest::keyClicks(editor, text);
    }

    // types a text into the editor of a cell or picks it from its list, and closes it
    inline void enter(QWidget *editor, const QString &text)
    {
        QComboBox *choices = qobject_cast<QComboBox *>(editor);
        const int i = choices ? choices->findText(text) : -1;
        if(i >= 0)
        {
            choices->showPopup();
            choices->view()->setCurrentIndex(choices->model()->index(i, 0));
            QTest::keyClick(choices->view(), Qt::Key_Return);
        }
        else
        {
            type(editor, text);
            QTest::keyClick(editor, Qt::Key_Return);
        }
        QApplication::processEvents(); // Qt writes the value later
    }

    // in the panel of a tool in the toolbar
    inline QAbstractButton *panelButton(const QWidget *window, const QAction *tool, const QString &name)
    {
        for(const QToolButton *button : window->findChildren<QToolButton *>())
            if(button->defaultAction() == tool)
                for(QAbstractButton *b : button->menu()->findChildren<QAbstractButton *>())
                    if(b->text() == name)
                        return b;
        return nullptr;
    }

    inline void setSnap(const QWidget *window, const QAction *snap, const QString &to, bool on)
    {
        QAbstractButton *button = panelButton(window, snap, to);
        if(button->isChecked() != on)
            button->click();
    }

    // in the menu that is opened next
    inline void chooseInMenu(const QString &text)
    {
        QTimer::singleShot(0, [text]
                           {
                               QMenu *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
                               QVERIFY(menu);
                               for(QAction *a : menu->actions())
                                   if(a->text() == text)
                                       menu->setActiveAction(a);
                               QTest::keyClick(menu, Qt::Key_Return); });
    }

    // in the file dialog that is opened next
    inline void chooseFile(const QString &path)
    {
        QTimer::singleShot(0, [path]
                           {
                               QFileDialog *dialog = qobject_cast<QFileDialog *>(QApplication::activeModalWidget());
                               QVERIFY(dialog);
                               dialog->selectFile(path);
                               static_cast<QDialog *>(dialog)->accept(); });
    }

    // in the dialog that is opened next
    inline void clickButton(const QString &text)
    {
        QTimer::singleShot(0, [text]
                           {
                               QVERIFY(QApplication::activeModalWidget());
                               for(QPushButton *button : QApplication::activeModalWidget()->findChildren<QPushButton *>())
                                   if(button->text() == text)
                                       button->click(); });
    }

    // the question that is opened next
    inline void answer(QMessageBox::StandardButton button)
    {
        QTimer::singleShot(0, [button]
                           {
                               QMessageBox *question = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
                               QVERIFY(question);
                               question->button(button)->click(); });
    }
} // namespace uiTest

#endif // UITEST_H
