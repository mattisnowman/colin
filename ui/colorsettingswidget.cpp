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

#include "colorsettingswidget.h"

colorSettingsWidget::colorSettingsWidget(QWidget *parent) :
    QWidget(parent)
{
    QGridLayout *layout = new QGridLayout(this);
    group = new QButtonGroup(this);

    scheme = new QComboBox(this);
    scheme->addItem(tr("like the system")); // in the order of appearance::Scheme
    scheme->addItem(tr("light"));
    scheme->addItem(tr("dark"));
    scheme->setEnabled(appearance::canSwitch());
    scheme->setFixedWidth(200);
    layout->addWidget(new QLabel(tr("appearance"), this), 0, 0, 1, 1);
    layout->addWidget(scheme, 1, 0, 1, 1, Qt::AlignLeft);

    colorsOf = new QLabel(this);
    layout->setRowMinimumHeight(2, 20);
    layout->addWidget(colorsOf, 3, 0, 1, 1);

    QPushButton *button;
    int i;
    for(i = 0;; i++)
    {
        QString name = Colin::colorToString(static_cast<Colin::Color>(i));
        if(name == "")
        {
            break;
        }
        button = new QPushButton("    " + name, this);
        button->setFixedWidth(200);
        group->addButton(button, i);
        layout->addWidget(button, i + 4, 0, 1, 1, Qt::AlignLeft);
    }

    group->setExclusive(true);
    foreach(QAbstractButton *b, group->buttons())
    {
        b->setCheckable(true);
    }
    group->button(0)->setChecked(true);

    dialog = new QColorDialog(this);
    dialog->setWindowFlags(Qt::Widget);
    dialog->setOption(QColorDialog::DontUseNativeDialog, true); // that one is a window of its own
    dialog->setOption(QColorDialog::ShowAlphaChannel, true);
    dialog->setOption(QColorDialog::NoButtons, true);
    dialog->setModal(false);
    dialog->move(300, 100);
    actualize();

    connect(group, SIGNAL(idClicked(int)),
                          this, SLOT(setColor(int)));

    connect(dialog, SIGNAL(currentColorChanged(QColor)),
                           this, SLOT(changeCurrentColor(QColor)));

    connect(scheme, SIGNAL(currentIndexChanged(int)),
                           this, SLOT(setScheme(int)));

    connect(&appearance::instance(), SIGNAL(changed()),
                                            this, SLOT(actualize()));
}

void colorSettingsWidget::setScheme(const int &i)
{
    appearance::instance().setScheme(static_cast<appearance::Scheme>(i));
}

void colorSettingsWidget::actualize()
{
    scheme->setCurrentIndex(appearance::instance().scheme());
    colorsOf->setText(appearance::isDark() ? tr("colors in dark mode") : tr("colors in light mode"));
    foreach(QAbstractButton *b, group->buttons())
        b->setIcon(colinIcons::instance().icon(static_cast<Colin::Color>(group->id(b))));

    const QSignalBlocker blocker(dialog); // nobody has chosen a color
    dialog->setCurrentColor(viewPortSettings::instance().color(static_cast<Colin::Color>(group->checkedId())));
}

void colorSettingsWidget::keyPressEvent(QKeyEvent *e)
{
    if(e->key() == Qt::Key_Down && group->checkedId() < group->buttons().size() - 1)
    {
        group->button(group->checkedId() + 1)->setChecked(true);
        setColor(group->checkedId());
    }
    else if(e->key() == Qt::Key_Up && group->checkedId() > 0)
    {
        group->button(group->checkedId() - 1)->setChecked(true);
        setColor(group->checkedId());
    }
    else
    {
        e->ignore();
    }
}

void colorSettingsWidget::setColor(const int &i)
{
    Colin::Color color = static_cast<Colin::Color>(i);
    dialog->setCurrentColor(viewPortSettings::instance().color(color));

    QWidget *par = static_cast<QWidget *>(parent());

    int ypos = par->height() / 2 - dialog->height() / 2;
    dialog->move(300,
                 mapFromGlobal(par->mapToGlobal(par->pos()) + QPoint(0, ypos)).y());
}

void colorSettingsWidget::changeCurrentColor(const QColor &c)
{
    Colin::Color colornr = static_cast<Colin::Color>(group->checkedId());
    viewPortSettings::instance().setColor(colornr,
                                          c);
    group->checkedButton()->setIcon(colinIcons::instance().icon(colornr));
    if(dialog->isHidden())
        dialog->show();
}
