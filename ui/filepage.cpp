// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "filepage.h"

#include "calculationview.h"

#include <QSettings>

filePage::filePage(document *doc, QWidget *parent) :
    QSplitter(parent), doc_(doc)
{
    Structure *tw = doc->structure();
    autoCalculate = tw->node_n() < 10 && tw->beam_n() < 10;
    sideBar_ = new QTabWidget(this);
    sideBar_->setDocumentMode(true);
    tree_ = new treeView(tw, sideBar_);
    calculationView *calculation = new calculationView(tw, sideBar_);
    sideBar_->addTab(tree_, tr("structure"));
    sideBar_->addTab(calculation, tr("calculation"));
    viewports_ = new cWidget(doc, this);
    connect(calculation, &calculationView::pointed, viewports_, &cWidget::setMarks);
    connect(doc->undoStack(), &QUndoStack::indexChanged, viewports_, &cWidget::repaintyourChildren);
    connect(tw, &Structure::outdated, viewports_, &cWidget::repaintyourChildren); // while an object is moved
    addWidget(sideBar_);
    addWidget(viewports_);
    setStretchFactor(1, 1); // the side bar keeps its width
    setSizes({500, 800});
    setChildrenCollapsible(false);

    news_ = new newsLabel(viewports_);
    const auto showWarnings = [=, this]
    { news_->setNews(tw->warnings()); };
    connect(tw, &Structure::selectionChanged, news_, showWarnings); // also after a calculation
    connect(tw, &Structure::outdated, news_, showWarnings, Qt::QueuedConnection); // the structure is just being changed
    showWarnings();
}

void filePage::loadLayout()
{
    QSettings settings("clazzes.org", "Colin");
    restoreState(settings.value("MainWindow/splitter").toByteArray());
}

void filePage::saveLayout() const
{
    QSettings settings("clazzes.org", "Colin");
    settings.setValue("MainWindow/splitter", saveState());
}
