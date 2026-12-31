// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef MATRIXMODEL_H
#define MATRIXMODEL_H

#include <QAbstractTableModel>
#include <QSize>

#include "calculationpart.h"

/* The elements of a matrix with the names of its rows and columns, and how much room they need */
class matrixModel : public QAbstractTableModel
{
    Q_OBJECT
    QML_NAMED_ELEMENT(MatrixModel)
    Q_PROPERTY(calculationPart *part READ part WRITE setPart REQUIRED)
    Q_PROPERTY(QSize names READ names NOTIFY changed) // the space for them
    Q_PROPERTY(QSize cell READ cell NOTIFY changed)
    Q_PROPERTY(QString factor READ factor NOTIFY changed) // behind the matrix
    Q_PROPERTY(bool hasFractions READ hasFractions NOTIFY changed)
    Q_PROPERTY(bool hasVectors READ hasVectors NOTIFY changed) // with their own brackets
    Q_PROPERTY(bool isEquation READ isEquation NOTIFY changed)
public:
    using QAbstractTableModel::QAbstractTableModel;

    calculationPart *part() const { return part_; }
    void setPart(calculationPart *p);
    QSize names() const { return names_; }
    QSize cell() const { return cell_; }
    QString factor() const;
    bool hasFractions() const { return m.textLines > 1; }
    bool hasVectors() const { return m.vectors; }
    bool isEquation() const { return m.equation; }

    int rowCount(const QModelIndex & = {}) const override { return m.rows.size(); }
    int columnCount(const QModelIndex & = {}) const override { return m.columns.size(); }
    QHash<int, QByteArray> roleNames() const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QVariant headerData(int i, Qt::Orientation direction, int role) const override;

signals:
    void changed();

private:
    void update();
    void measure();

    calculationPart *part_ = nullptr;
    matrix m;
    QSize names_, cell_;
};

#endif // MATRIXMODEL_H
