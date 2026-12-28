// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "filepage.h"

#include <QSettings>

#include "coverage.h"
#include "newslabel.h"

filePage::filePage(document *doc, QWidget *parent) :
    QSplitter(parent), doc_(doc)
{
    sideBar_ = new QTabWidget(this);
    sideBar_->setDocumentMode(true);
    tree_ = new partTree(doc, sideBar_);
    calculation_ = new calculationView(doc, sideBar_);
    sideBar_->addTab(tree_, tr("cross section"));
    sideBar_->addTab(calculation_, tr("calculation"));
    view_ = new canvas(doc, this);
    connect(calculation_, &calculationView::shown, view_, &canvas::showTriangles);
    newsLabel *news = new newsLabel(view_);
    news->installEventFilter(view_->tip());
    const auto showMistakes = [=]
    { news->setNews(describeMistakes(doc->current())); };
    connect(doc, &document::changed, news, showMistakes);
    showMistakes();

    addWidget(sideBar_);
    addWidget(view_);
    setStretchFactor(1, 1); // the side bar keeps its width
    setSizes({560, 800});
    setChildrenCollapsible(false);
}

// the widgets use the document
filePage::~filePage()
{
    calculation_->disconnect(view_);
    delete sideBar_;
    delete view_;
}

void filePage::setUnit(const unit &u)
{
    view_->setUnit(u);
    tree_->setUnit(u);
    calculation_->setUnit(u);
}

void filePage::loadLayout()
{
    restoreState(QSettings().value("MainWindow/columns").toByteArray());
}

void filePage::saveLayout() const
{
    QSettings().setValue("MainWindow/columns", saveState());
}
