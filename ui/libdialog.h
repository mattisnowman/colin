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

#ifndef LIBDIALOG_H
#define LIBDIALOG_H

#include <QDialog>
#include <QGridLayout>
#include <QLineEdit>
#include <QList>

/* Asks for the numbers of a material or a cross section */
class libDialog : public QDialog
{
    Q_OBJECT
public:
    // the name can only be changed for a new one, the used names are not accepted then
    libDialog(const QIcon &icon, const QString &name, const bool &isNew, const QStringList &usedNames, QWidget *parent);

    // value is the saved number, multiplied by factor it has this unit
    void addNumber(const QString &name, const double &value, const double &factor, const QString &unit);

    QString name() const { return nameEdit->text(); }
    // the fields show rounded numbers, these are only read if they were changed
    double number(const int &i) const { return edits[i]->isModified() ? edits[i]->text().toDouble() / factors[i] : values[i]; }

public slots:
    void accept(); // only if everything is valid

private:
    QGridLayout *grid;
    QLineEdit *nameEdit;
    QList<QLineEdit *> edits;
    QList<double> values, factors;
    QStringList notAllowed;
};

#endif // LIBDIALOG_H
