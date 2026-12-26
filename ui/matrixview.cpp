/***********************************************************
 * Colin
 *
 * Copyright (C) 2011 Matthias Rauter (matthias@rauter.it)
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

#include "matrixview.h"
#include "gridlines.h"
#include "viewportsettings.h"

#include <algorithm>
#include <QAbstractButton>
#include <QHeaderView>
#include <QPainter>
#include <QScrollBar>
#include <QStyledItemDelegate>

const int maxHeight = 420;
const int padding = 9;         // on both sides of an element, the brackets are in there
const int manyElements = 2000; // too many to look for the widest

// a|b with a line in between, the sign is in front of it
static QSize fractionSize(const QString &s, const QFont &font)
{
    QSize size;
    for(const QString &part : s.split('|'))
        size = size.expandedTo(notebook::size(part, font));
    return size;
}

static void drawFraction(QPainter *p, const QRect &rect, QString s)
{
    if(!s.contains('|'))
    {
        notebook::draw(p, rect, s);
        return;
    }
    const bool negative = s.startsWith("−");
    if(negative)
        s.remove(0, 1);
    const int width = fractionSize(s, p->font()).width();
    QRect box(0, 0, width, 2 * p->fontMetrics().height());
    box.moveCenter(rect.center());
    const int middle = box.center().y();
    notebook::draw(p, QRect(box.left(), box.top(), width, box.height() / 2), s.section('|', 0, 0));
    notebook::draw(p, QRect(box.left(), middle + 1, width, box.height() / 2), s.section('|', 1));
    p->drawLine(box.left(), middle, box.right(), middle);
    if(negative)
        notebook::draw(p, QRect(box.left() - 12, box.top(), 10, box.height()), "−");
}

// N, Q and M as in the diagrams, all others as in the coordinate system
static QColor lineColor(const matrix::line &line)
{
    const wgv_dof &d = line.dofs.first();
    const int direction = d.direction % 3;
    if(line.force && (d.beam >= 0 || direction == 2))
        return viewPortSettings::instance().color(QList<Colin::Color>{Colin::C_Np, Colin::C_Qp, Colin::C_Mp}.at(direction));
    return gridLines::axisColor(direction);
}

// the names of the rows and columns, the ones at the mouse have the color of their arrow in the structure
class matrixHeader : public QHeaderView
{
public:
    matrixHeader(Qt::Orientation orientation, matrixView *parent) :
        QHeaderView(orientation, parent),
        view(parent)
    {
        viewport()->setAutoFillBackground(false);
        setSectionResizeMode(Fixed);
        setMinimumSectionSize(1);
    }

protected:
    QSize sectionSizeFromContents(int section) const override
    {
        return notebook::size(name(section), font()) + QSize(padding, 4);
    }
    void paintEvent(QPaintEvent *) override // without a background behind the last section
    {
        QPainter p(viewport());
        const bool vertical = orientation() == Qt::Vertical;
        const int end = vertical ? height() : width();
        for(int i = qMax(0, visualIndexAt(0)); i < count() && sectionViewportPosition(i) < end; i++)
        {
            const int at = sectionViewportPosition(i);
            paintSection(&p, vertical ? QRect(0, at, width(), sectionSize(i)) : QRect(at, 0, sectionSize(i), height()), i);
        }
    }
    void paintSection(QPainter *p, const QRect &rect, int section) const override
    {
        const QModelIndex &at = view->atMouse();
        const bool highlighted = at.isValid() && section == (orientation() == Qt::Vertical ? at.row() : at.column());
        if(highlighted)
            p->fillRect(rect, structPainter::faded(palette().color(QPalette::Highlight), 60));
        const matrix &m = view->get();
        const matrix::line &line = (orientation() == Qt::Vertical ? m.rows : m.columns).at(section);
        p->setPen(!highlighted || line.dofs.isEmpty() ? structPainter::faded(palette().color(QPalette::Text), 150) : lineColor(line));
        notebook::draw(p, rect, name(section));
    }

private:
    QString name(const int &section) const { return model()->headerData(section, orientation()).toString(); }

    const matrixView *view;
};

class matrixDelegate : public QStyledItemDelegate
{
public:
    explicit matrixDelegate(matrixView *parent) :
        QStyledItemDelegate(parent), view(parent) {}

    void paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        const matrix &m = view->get();
        const matrix::line &row = m.rows.at(index.row());
        const matrix::line &column = m.columns.at(index.column());
        const QColor highlight = option.palette.color(QPalette::Highlight);
        const QColor text = option.palette.color(QPalette::Text);

        const QRect cell = m.vectors ? option.rect.adjusted(padding, 0, -padding, 0) : option.rect;
        if(row.locked || column.locked || (m.lockedElement && m.lockedElement(index.row(), index.column())))
            p->fillRect(cell, structPainter::faded(text, 22));
        if(row.marked && column.marked)
            p->fillRect(cell, structPainter::faded(highlight, 60));
        if(index == view->atMouse())
            p->fillRect(cell, structPainter::faded(highlight, 90));

        const QString s = index.data().toString();
        p->setFont(option.font);
        p->setPen(s == "0" ? structPainter::faded(text, 90) : text);
        if(m.text)
            drawFraction(p, cell, s);
        else
            p->drawText(cell, Qt::AlignCenter, s);
    }

private:
    const matrixView *view;
};

void matrixModel::setMatrix(const matrix &m_)
{
    // a reset would scroll back to the first element
    const bool sameSize = m_.rows.size() == m.rows.size() && m_.columns.size() == m.columns.size();
    if(!sameSize)
        beginResetModel();
    m = m_;
    if(!sameSize)
        endResetModel();
    else if(!m.rows.isEmpty())
    {
        emit dataChanged(index(0, 0), index(rowCount() - 1, columnCount() - 1));
        emit headerDataChanged(Qt::Vertical, 0, rowCount() - 1);
        emit headerDataChanged(Qt::Horizontal, 0, columnCount() - 1);
    }
}

QVariant matrixModel::data(const QModelIndex &index, int role) const
{
    if(role != Qt::DisplayRole)
        return QVariant();
    return m.text ? m.text(index.row(), index.column()) : notebook::number(m.value(index.row(), index.column()) / m.factor);
}

QVariant matrixModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if(role != Qt::DisplayRole)
        return QVariant();
    return (orientation == Qt::Vertical ? m.rows : m.columns).value(section).name; // after a reset the header still asks for the old ones
}

matrixView::matrixView(QWidget *parent) :
    QTableView(parent),
    firstMarked(-1)
{
    model_ = new matrixModel(this);
    setModel(model_);
    setHorizontalHeader(new matrixHeader(Qt::Horizontal, this));
    setVerticalHeader(new matrixHeader(Qt::Vertical, this));
    setItemDelegate(new matrixDelegate(this));
    setFrameShape(NoFrame);
    QSizePolicy policy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    policy.setHeightForWidth(true);
    setSizePolicy(policy);
    viewport()->setAutoFillBackground(false); // the paper is seen
    setShowGrid(false);
    setMouseTracking(true);
    setSelectionMode(NoSelection);
    setFocusPolicy(Qt::NoFocus);
    findChild<QAbstractButton *>()->setMask(QRegion(-1, -1, 1, 1)); // no corner between the names, Qt always shows it again
    setHorizontalScrollMode(ScrollPerPixel);
    setVerticalScrollMode(ScrollPerPixel);

    connect(this, &matrixView::entered, this, &matrixView::point);
    connect(this, &matrixView::clicked, this, [this](const QModelIndex &index)
            {
                point(index); // a finger does not enter before
                emit picked(marksOf(index)); });
}

void matrixView::setMatrix(const matrix &m)
{
    model_->setMatrix(m);
    verticalHeader()->setDefaultSectionSize(m.textLines * fontMetrics().height() + viewPortSettings::instance().spacing() - 2);
    fitWidth();
    setMaximumWidth(fullWidth());
    updateGeometry();
    showMarked();
}

// all columns have the same width
void matrixView::fitWidth()
{
    const matrix &m = get();
    int width = 0;
    if(m.rows.size() * m.columns.size() > manyElements)
        width = fontMetrics().horizontalAdvance("−1.234·10⁻⁵");
    else
    {
        for(const matrix::line &c : m.columns)
            width = qMax(width, notebook::size(c.name, font()).width());
        for(int i = 0; i < m.rows.size(); i++)
        {
            for(int j = 0; j < m.columns.size(); j++)
            {
                const QString s = model_->index(i, j).data().toString();
                width = qMax(width, m.text ? fractionSize(s, font()).width() : fontMetrics().horizontalAdvance(s));
            }
        }
    }
    horizontalHeader()->setDefaultSectionSize(width + (m.vectors ? 4 : 2) * padding);
}

// with all columns
int matrixView::fullWidth() const
{
    const bool scrolls = horizontalHeader()->sizeHint().height() + verticalHeader()->length() > maxHeight;
    return verticalHeader()->sizeHint().width() + horizontalHeader()->length() +
           (scrolls ? verticalScrollBar()->sizeHint().width() : 0);
}

int matrixView::heightForWidth(int width) const
{
    const int bar = fullWidth() > width ? horizontalScrollBar()->sizeHint().height() : 0;
    return qMin(horizontalHeader()->sizeHint().height() + verticalHeader()->length() + bar, maxHeight);
}

// scrolls to the marked elements if they are new and the user is not just pointing at others
void matrixView::showMarked()
{
    const matrix &m = get();
    int first = 0;
    while(first < m.rows.size() && !m.rows.at(first).marked)
        first++;
    if(first == firstMarked)
        return;
    firstMarked = first;
    if(first < m.rows.size() && !underMouse())
        scrollTo(model_->index(first, m.vectors ? 0 : first), PositionAtCenter);
}

calculationMarks matrixView::marksOf(const QModelIndex &index) const
{
    const matrix &m = get();
    calculationMarks marks;
    if(m.dof)
    {
        if(const wgv_dof *d = m.dof(index.row(), index.column()))
            marks.dofs.append(*d);
    }
    else
    {
        marks.dofs = m.rows.at(index.row()).dofs;
        for(const wgv_dof &d : m.columns.at(index.column()).dofs)
            if(!marks.dofs.contains(d))
                marks.dofs.append(d);
    }
    if(m.beams)
        marks.beams = m.beams(index.row(), index.column());
    return marks;
}

void matrixView::highlight(const QModelIndex &index)
{
    atMouse_ = index;
    viewport()->update();
    horizontalHeader()->viewport()->update();
    verticalHeader()->viewport()->update();
}

void matrixView::follow(const matrixView *other)
{
    connect(other, &matrixView::pointed, this, [this, other]()
            {
                const QModelIndex &at = other->atMouse();
                const auto find = [](const QList<matrix::line> &lines, const matrix::line &wanted)
                {
                    return int(std::find_if(lines.begin(), lines.end(), [&](const matrix::line &l)
                                            { return l.dofs == wanted.dofs; }) - lines.begin());
                };
                highlight(at.isValid() ? model_->index(find(get().rows, other->get().rows.at(at.row())),
                                                       find(get().columns, other->get().columns.at(at.column()))) :
                                         QModelIndex());
                if(atMouse_.isValid())
                    scrollTo(atMouse_); });
}

void matrixView::point(const QModelIndex &index)
{
    highlight(index);
    if(index.isValid())
        emit pointed(marksOf(index), get().explanation(index.row(), index.column()));
    else
        emit pointed({}, QString());
}

void matrixView::leaveEvent(QEvent *e)
{
    point(QModelIndex());
    QTableView::leaveEvent(e);
}

void matrixView::drawBrackets(QPainter *p, const QRect &rect)
{
    const int serif = 5;
    p->setPen(QPen(p->pen().color(), 1.5));
    for(const int &x : {rect.left(), rect.right()})
    {
        const QPoint inwards(x == rect.left() ? serif : -serif, 0), top(x, rect.top()), bottom(x, rect.bottom());
        p->drawPolyline(QPolygon({top + inwards, top, bottom, bottom + inwards}));
    }
}

void matrixView::paintEvent(QPaintEvent *e)
{
    QTableView::paintEvent(e);

    // the brackets belong to the elements, a part of a matrix is not closed
    QPainter p(viewport());
    p.setPen(palette().color(QPalette::Text));
    const int height = verticalHeader()->length() - 2;
    const auto draw = [&](const int &from, const int &to)
    { drawBrackets(&p, QRect(QPoint(from, 0), QPoint(to, height)).translated(-horizontalOffset(), 1 - verticalOffset())); };
    const int columns = get().columns.size();
    const int width = horizontalHeader()->defaultSectionSize();
    if(get().vectors)
    {
        for(int j = 0; j < columns; j++)
            draw(j * width + padding, (j + 1) * width - padding);
        if(get().equation)
            for(const int &y : {-2, 2})
                p.drawLine(QPoint(width - 4, height / 2 + y) - QPoint(horizontalOffset(), verticalOffset()),
                           QPoint(width + 4, height / 2 + y) - QPoint(horizontalOffset(), verticalOffset()));
    }
    else
        draw(1, columns * width - 2);
}
