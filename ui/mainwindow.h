// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QActionGroup>
#include <QApplication>
#include <QClipboard>
#include <QMenuBar>

#include "swidget.h"    // settings
#include "libwidget.h"  // materials and cross sections
#include "toolpanel.h"  // drop-down panels of the tools
#include "scalepanel.h" // scales of u, P, q and M
#include "viewpanel.h"  // visible viewports
#include "filepage.h"
#include "fileswindow.h"
#include "solver.h"

class MainWindow : public filesWindow<document, filePage>
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = 0);

    void keyPressEvent(QKeyEvent *e) override;
    void saveSettings() const override;

protected:
    void prepare(filePage *file) override;
    void showsOther() override;
    void opened() override;
    QString description(const QAction *a) const override;

private:
    void init();
    void initActions();
    void initToolBar();
    void initMenu();

    QAction *newTool(const QString &id, const QString &name, const Colin::Action &tool, const QKeySequence &shortcut,
                     const QString &description);

    // drop-down panels of the toolbars
    void newToolPanel(const QString &id, const toolPanel::Mode &mode,
                      const QList<QPair<Colin::Action, QString>> &members, const int &family = 0);
    void newSnapPanel();

    Structure *currentFile() const; // 0 in the settings and the library

public slots:
    void actionSelected(QAction *a); // connected with the tools, sets viewPortSettings::toDraw

    void calculate();
    void autoCalculate();
    void calculateQuietly();

    void aboutMe();

    void selectAll();
    void invertSelection();
    void deselectAll();

    void zoomAll();

    void deleteSelection();

    void copy();
    void cut();
    void paste();

    void copyBase();
    void cutBase();

    void copyBase(const QPointF &p);

    void zoomIn();
    void zoomOut();

private:
    sWidget *settingsWidget;  // settings page
    libWidget *libraryWidget; // library page

    QActionGroup *tools; // nodes, beams, ..., move and select
    QAction *calcA, *autoCalcA;

    QTimer *calcPause;
    scalePanel *scales;
    viewPanel *views;

    bool removeSelectionAfterCopy;
};

#endif // MAINWINDOW_H
