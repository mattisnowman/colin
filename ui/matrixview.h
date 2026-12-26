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

#ifndef MATRIXVIEW_H
#define MATRIXVIEW_H

#include <functional>
#include <QAbstractTableModel>
#include <QTableView>

#include "notebook.h"
#include "structpainter.h"

struct matrix
{
    struct line // a row or a column
    {
        QString name;
        QList<wgv_dof> dofs; // where it is in the structure
        bool marked = false;
        bool locked = false;
        bool force = false; // and not a displacement
    };
    QList<line> rows;
    QList<line> columns;
    std::function<double(int, int)> value;
    std::function<QString(int, int)> explanation = {};
    std::function<QList<int>(int, int)> beams = {}; // that the element comes from
    std::function<const wgv_dof *(int, int)> dof = {}; // of the element, instead of the ones of its row and column
    std::function<QString(int, int)> text = {};     // instead of the value, a|b is a fraction
    double factor = 1;                              // behind the matrix
    std::function<bool(int, int)> lockedElement = {}; // if it is not the whole row or column
    int textLines = 1;                              // fractions need 2
    bool vectors = false;                           // every column has its own brackets
    bool equation = false;                          // and the first one = the second one
};

class matrixModel : public QAbstractTableModel
{
    Q_OBJECT
public:
    using QAbstractTableModel::QAbstractTableModel;

    void setMatrix(const matrix &m);
    const matrix &get() const { return m; }

    int rowCount(const QModelIndex &parent = QModelIndex()) const override { return parent.isValid() ? 0 : m.rows.size(); }
    int columnCount(const QModelIndex &parent = QModelIndex()) const override { return parent.isValid() ? 0 : m.columns.size(); }
    QVariant data(const QModelIndex &index, int role) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;

private:
    matrix m;
};

/* A matrix in its brackets. A big one can be scrolled */
class matrixView : public QTableView
{
    Q_OBJECT
public:
    explicit matrixView(QWidget *parent);
    static void drawBrackets(QPainter *p, const QRect &rect);
    void setMatrix(const matrix &m);
    const matrix &get() const { return model_->get(); }
    const QModelIndex &atMouse() const { return atMouse_; }
    int heightForWidth(int width) const override;
    void follow(const matrixView *other); // highlights the same element if the mouse is there

signals:
    // the element at the mouse, empty without one
    void pointed(const calculationMarks &marks, const QString &explanation);
    void picked(const calculationMarks &marks);

protected:
    void paintEvent(QPaintEvent *e) override;
    void leaveEvent(QEvent *e) override;

private:
    calculationMarks marksOf(const QModelIndex &index) const;
    void highlight(const QModelIndex &index);
    void point(const QModelIndex &index);
    void showMarked();
    void fitWidth();
    int fullWidth() const;

    matrixModel *model_;
    QModelIndex atMouse_;
    int firstMarked;
};

#endif // MATRIXVIEW_H
