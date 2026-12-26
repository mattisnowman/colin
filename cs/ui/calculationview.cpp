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

#include <QAbstractTextDocumentLayout>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QTextTable>

#include "appearance.h"
#include "gridlines.h"
#include "calculationpaper.h"
#include "svgicons.h"

calculationView::calculationView(::document *doc, QWidget *parent) :
    QTextBrowser(parent), doc(doc), lengthUnit(unit::all().first())
{
    setOpenLinks(false);
    setFrameShape(QFrame::NoFrame);
    document()->setDocumentMargin(20);
    setFont(calculationPaper::font(font().pointSizeF() * 1.2));
    // queued: the selection replaces the text with the link
    connect(this, &QTextBrowser::anchorClicked, this, [this](const QUrl &link)
            {
                if(link.toString() == "choose")
                    choosePart();
                else
                    this->doc->select({link.toString().toInt()}); }, Qt::QueuedConnection);
    connect(doc, &::document::changed, this, &calculationView::refresh);
    connect(doc, &::document::selectionChanged, this, &calculationView::showSelection);
    connect(doc, &::document::hoveredChanged, viewport(), qOverload<>(&QWidget::update));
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
    const section &s = doc->current();
    partShown = qBound(0, partShown, qMax(0, int(s.parts.size()) - 1));
    document()->setDefaultStyleSheet(calculationPaper::styleSheet(colors::current(), font()));
    setHtml(report(s, lengthUnit, selection.name(), doc->selection(), partShown));
    calculationPaper::addSketches(document(), s, colors::current(), partShown);
    findRows();
    verticalScrollBar()->setValue(scrolled);
}

// the ones that start with a link to a part
void calculationView::findRows()
{
    rows.clear();
    for(const QTextFrame *frame : document()->rootFrame()->childFrames())
    {
        const QTextTable *table = qobject_cast<const QTextTable *>(frame);
        for(int i = 0; table && i < table->rows(); i++)
        {
            const QTextBlock first = table->cellAt(i, 0).firstCursorPosition().block();
            const QString link = first.begin().atEnd() ? "" : first.begin().fragment().charFormat().anchorHref();
            if(!link.isEmpty())
                rows.append({link.toInt(), first, table->cellAt(i, table->columns() - 1).firstCursorPosition().block()});
        }
    }
}

QRectF calculationView::rectOf(const row &r) const
{
    const QAbstractTextDocumentLayout *layout = document()->documentLayout();
    return (layout->blockBoundingRect(r.first) | layout->blockBoundingRect(r.last))
        .adjusted(-7, -3, 7, 3) // the padding of the cells
        .translated(-horizontalScrollBar()->value(), -verticalScrollBar()->value());
}

void calculationView::mouseMoveEvent(QMouseEvent *e)
{
    QTextBrowser::mouseMoveEvent(e);
    int hovered = -1;
    for(const row &r : rows)
        if(rectOf(r).contains(e->position()))
            hovered = r.part;
    doc->hover(hovered);
}

void calculationView::leaveEvent(QEvent *e)
{
    QTextBrowser::leaveEvent(e);
    doc->hover(-1);
}

// the formulas of the selected part are shown
void calculationView::showSelection()
{
    const bool other = doc->selection().size() == 1 && doc->selection().first() != partShown;
    if(other)
        partShown = doc->selection().first();
    refresh();
    if(other)
        verticalScrollBar()->setValue(0);
}

void calculationView::choosePart()
{
    QMenu menu(this);
    const QList<part> &parts = doc->current().parts;
    for(int i = 0; i < parts.size(); i++)
        menu.addAction(svgIcons::svgIcon(parts[i].name()), QString("#%1 %2").arg(i + 1).arg(parts[i].name()), this, [=, this]
                       { doc->select({i}); });
    menu.exec(QCursor::pos());
}

void calculationView::paintEvent(QPaintEvent *e)
{
    QPainter p(viewport());
    gridLines::drawPaper(&p, -QPoint(horizontalScrollBar()->value(), verticalScrollBar()->value()), viewport()->rect(), palette().color(QPalette::Highlight));
    p.end();
    QTextBrowser::paintEvent(e);

    p.begin(viewport());
    QColor highlight = colors::current().ink;
    highlight.setAlpha(25);
    for(const row &r : rows)
        if(r.part == doc->hovered())
            p.fillRect(rectOf(r), highlight);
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
