// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "matrixmodel.h"

#include "drawing.h"
#include "notebook.h"
#include "papersettings.h"
#include "viewportsettings.h"

const int padding = 9;         // on both sides of an element, the brackets are in there
const int manyElements = 2000; // too many to look for the widest

enum role
{
    Content = Qt::DisplayRole,
    Color = Qt::UserRole, // of a name
    IsLocked,
    IsMarked
};

// N, Q and M as in the diagrams, all others as in the coordinate system
static QColor lineColor(const matrix::line &line)
{
    const Dof &d = line.dofs.first();
    const int direction = d.direction % 3;
    if(line.force && (d.beam >= 0 || direction == 2))
        return viewPortSettings::instance().color(QList<Colin::Color>{Colin::C_Np, Colin::C_Qp, Colin::C_Mp}.at(direction));
    return drawing::axisColor(direction);
}

static QString elementText(const matrix &m, int row, int column)
{
    return m.text ? m.text(row, column) : notebook::number(m.value(row, column) / pow(10, m.exponent));
}

void matrixModel::setPart(calculationPart *p)
{
    part_ = p;
    connect(p, &calculationPart::matrixChanged, this, &matrixModel::update);
    update();
}

QHash<int, QByteArray> matrixModel::roleNames() const
{
    return {{Content, "display"}, {Color, "lineColor"}, {IsLocked, "isLocked"}, {IsMarked, "isMarked"}};
}

QVariant matrixModel::data(const QModelIndex &index, int role) const
{
    const matrix::line &row = m.rows.at(index.row()), &column = m.columns.at(index.column());
    if(role == Content)
        return elementText(m, index.row(), index.column());
    if(role == IsLocked)
        return row.locked || column.locked || (m.lockedElement && m.lockedElement(index.row(), index.column()));
    if(role == IsMarked)
        return row.marked && column.marked;
    return {};
}

QVariant matrixModel::headerData(int i, Qt::Orientation direction, int role) const
{
    const matrix::line &line = (direction == Qt::Vertical ? m.rows : m.columns).at(i);
    if(role == Content)
        return line.name;
    if(role == Color && !line.dofs.isEmpty())
        return lineColor(line);
    return {};
}

QString matrixModel::factor() const
{
    const int exponent = m.exponent;
    return exponent == 0 ? QString() : "× " + notebook::power(exponent);
}

void matrixModel::update()
{
    const matrix &now = part_->get();
    const bool isResized = now.rows.size() != m.rows.size() || now.columns.size() != m.columns.size();
    if(isResized)
        beginResetModel();
    m = now;
    measure();
    if(isResized)
        endResetModel();
    else if(!m.rows.isEmpty() && !m.columns.isEmpty())
    {
        emit dataChanged(index(0, 0), index(rowCount() - 1, columnCount() - 1));
        emit headerDataChanged(Qt::Vertical, 0, rowCount() - 1);
        emit headerDataChanged(Qt::Horizontal, 0, columnCount() - 1);
    }
    emit changed();
}

// all columns have the same width
void matrixModel::measure()
{
    const QFont font = paperSettings::instance().font();
    const QFontMetrics metrics(font);

    names_ = QSize();
    for(const matrix::line &row : m.rows)
        names_ = names_.expandedTo(QSize(notebook::size(row.name, font).width() + padding, 0));
    int width = 0;
    for(const matrix::line &column : m.columns)
    {
        const QSize size = notebook::size(column.name, font);
        names_ = names_.expandedTo(QSize(0, size.height() + 4));
        width = qMax(width, size.width());
    }
    if(m.rows.size() * m.columns.size() > manyElements)
        width = qMax(width, metrics.horizontalAdvance("−1.234·10⁻⁵"));
    else
        for(int i = 0; i < m.rows.size(); i++)
            for(int j = 0; j < m.columns.size(); j++)
                for(const QString &s : elementText(m, i, j).split('|')) // both sides of a fraction
                    width = qMax(width, m.text ? notebook::size(s, font).width() : metrics.horizontalAdvance(s));
    cell_ = QSize(width + (m.vectors ? 4 : 2) * padding, m.textLines * metrics.height() + paperSettings::instance().spacing() - 2);
}
