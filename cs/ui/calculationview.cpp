/***********************************************************
 * Colin
 *
 * Copyright (C) 2026 Matthias Rauter (matthias@rauter.it)
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 3
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, see
 *
 * http://www.gnu.org/licenses/.
 *
 * Author: Matthias Rauter
 *
 ***********************************************************/

#include "calculationview.h"

#include <QPainter>
#include <QScrollBar>

#include "appearance.h"
#include "gridlines.h"
#include "report.h"

calculationView::calculationView(::document *doc, QWidget *parent) :
    QTextBrowser(parent), doc(doc), lengthUnit(unit::all().first())
{
    setOpenLinks(false);
    setFrameShape(QFrame::NoFrame);
    document()->setDocumentMargin(20);
    // queued: the selection replaces the text with the link
    connect(this, &QTextBrowser::anchorClicked, this, [this](const QUrl &link)
            { this->doc->select({link.toString().toInt()}); }, Qt::QueuedConnection);
    connect(doc, &::document::changed, this, &calculationView::refresh);
    connect(doc, &::document::selectionChanged, this, &calculationView::showSelection);
    connect(&appearance::instance(), &appearance::changed, this, &calculationView::refresh);
}

void calculationView::setUnit(const unit &u)
{
    lengthUnit = u;
    refresh();
}

void calculationView::refresh()
{
    if(!isVisible())
        return;
    const QColor highlight = palette().color(QPalette::Highlight), base = palette().color(QPalette::Base);
    const auto mixed = [](int a, int b)
    { return (a + 3 * b) / 4; };
    const QColor selection(mixed(highlight.red(), base.red()), mixed(highlight.green(), base.green()), mixed(highlight.blue(), base.blue()));

    const int scrolled = verticalScrollBar()->value();
    document()->setDefaultStyleSheet("a { text-decoration: none; color: " + palette().color(QPalette::Text).name() + "; }");
    setHtml(report(doc->current(), lengthUnit, selection.name(), doc->selection()));
    verticalScrollBar()->setValue(scrolled);
}

void calculationView::showSelection()
{
    refresh();
    if(doc->selection().size() == 1 && !underMouse())
        scrollToAnchor("part" + QString::number(doc->selection().first()));
}

void calculationView::paintEvent(QPaintEvent *e)
{
    QPainter p(viewport());
    gridLines::drawPaper(&p, -QPoint(horizontalScrollBar()->value(), verticalScrollBar()->value()), viewport()->rect(), palette().color(QPalette::Highlight));
    p.end();
    QTextBrowser::paintEvent(e);
}

void calculationView::showEvent(QShowEvent *e)
{
    QTextBrowser::showEvent(e);
    refresh();
    emit shown(true);
}

void calculationView::hideEvent(QHideEvent *e)
{
    QTextBrowser::hideEvent(e);
    emit shown(false);
}
