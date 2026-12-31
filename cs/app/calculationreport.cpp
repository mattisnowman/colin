// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "calculationreport.h"

#include <QAbstractTextDocumentLayout>
#include <QGuiApplication>
#include <QTextTable>

#include "calculationpaper.h"
#include "drawing.h"
#include "papersettings.h"
#include "svgicons.h"

void calculationReport::setFile(csFile *f)
{
    file = f;
    connect(file->edited(), &editedSection::changed, this, &calculationReport::refresh);
    connect(file->edited(), &editedSection::selectionChanged, this, &calculationReport::showSelection);
    connect(file->edited(), &editedSection::hoveredChanged, this, &calculationReport::findHovered);
    connect(file, &csFile::settingsShown, this, &calculationReport::refresh);
    connect(&paperSettings::instance(), &paperSettings::changed, this, &calculationReport::refresh);
}

void calculationReport::setVisible(bool on)
{
    isVisible = on;
    file->view()->showTriangles(on);
    refresh();
}

QFont calculationReport::font() const
{
    return paperSettings::instance().font();
}

void calculationReport::refresh()
{
    if(!isVisible)
        return;
    const QColor selection = paleColor(colors::current().selection, QGuiApplication::palette().color(QPalette::Base));
    const section &s = file->edited()->current();
    partShown = qBound(0, partShown, qMax(0, int(s.parts.size()) - 1));
    text()->setDefaultFont(font());
    text()->setDefaultStyleSheet(calculationPaper::styleSheet(colors::current(), font()));
    text()->setBaseUrl(QUrl()); // the sketches are only in the text
    calculationPaper::addSketches(text(), s, colors::current(), partShown);
    text()->setHtml(report(s, unit::current, selection.name(), file->edited()->selection(), partShown));
    findRows();
    parts.clear();
    for(const part &p : s.parts)
        parts.append(QVariantMap{{"name", QString("#%1 %2").arg(parts.size() + 1).arg(p.name())}, {"icon", p.name()}});
    emit written();
    findHovered();
}

// the ones that start with a link to a part
void calculationReport::findRows()
{
    rows.clear();
    for(const QTextFrame *frame : text()->rootFrame()->childFrames())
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

QRectF calculationReport::rectOf(const row &r) const
{
    const QAbstractTextDocumentLayout *layout = text()->documentLayout();
    return (layout->blockBoundingRect(r.first) | layout->blockBoundingRect(r.last)).adjusted(-7, -3, 7, 3); // the padding of the cells
}

int calculationReport::partAt(const QPointF &p) const
{
    for(const row &r : rows)
        if(rectOf(r).contains(p))
            return r.part;
    return -1;
}

void calculationReport::findHovered()
{
    hovered.clear();
    for(const row &r : std::as_const(rows))
        if(r.part == file->edited()->hovered())
            hovered.append(rectOf(r));
    emit hoveredChanged();
}

// the formulas of the selected part are shown
void calculationReport::showSelection()
{
    const QList<int> &selection = file->edited()->selection();
    const bool other = selection.size() == 1 && selection.first() != partShown;
    if(other)
        partShown = selection.first();
    refresh();
    if(other)
        emit showsOther();
}
