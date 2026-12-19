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

#include "libdialog.h"
#include "unitsettings.h"
#include "colinicons.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>

libDialog::libDialog(const QIcon &icon, const QString &name, const bool &isNew, const QStringList &usedNames, QWidget *parent) :
    QDialog(parent)
{
    const colinIcons &icons = colinIcons::instance();
    setWindowIcon(icon);

    nameEdit = new QLineEdit(name, this);
    nameEdit->setReadOnly(!isNew);
    if(isNew)
        notAllowed = usedNames;

    QPushButton *okButton = new QPushButton(icons.icon(isNew ? Colin::New : Colin::Ok), tr("ok"), this);
    QPushButton *cancelButton = new QPushButton(icons.icon(Colin::Close), tr("return"), this);
    okButton->setDefault(true);
    connect(okButton, SIGNAL(clicked()),
                             this, SLOT(accept()));
    connect(cancelButton, SIGNAL(clicked()),
                                 this, SLOT(reject()));

    QHBoxLayout *buttons = new QHBoxLayout();
    buttons->addStretch();
    buttons->addWidget(cancelButton);
    buttons->addWidget(okButton);

    grid = new QGridLayout();
    grid->addWidget(nameEdit, 0, 0, 1, 3);
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addLayout(grid);
    layout->addLayout(buttons);
}

void libDialog::addNumber(const QString &name, const double &value, const double &factor, const QString &unit)
{
    QLineEdit *edit = new QLineEdit(unitSettings::instance().shortText(value * factor), this);
    edit->setAlignment(Qt::AlignRight);
    edits.append(edit);
    values.append(value);
    factors.append(factor);

    const int row = grid->rowCount();
    grid->addWidget(new QLabel(name, this), row, 0);
    grid->addWidget(edit, row, 1);
    grid->addWidget(new QLabel(unit, this), row, 2);
}

void libDialog::accept()
{
    bool ok = !notAllowed.contains(name());
    for(int i = 0; i < edits.count() && ok; i++)
        edits[i]->text().toDouble(&ok);
    if(ok)
        QDialog::accept();
}
