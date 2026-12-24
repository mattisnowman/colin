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

#include "formmenu.h"
#include "unitsettings.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QToolButton>
#include <QWidgetAction>

menuForm::menuForm(QWidget *parent) :
    QWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus); // the arrow keys of the menu reach the form
    setMouseTracking(true);          // the menu must know that the mouse left its other entries
    grid = new QGridLayout(this);
    grid->setContentsMargins(8, 4, 8, 4);
    grid->setHorizontalSpacing(8);
    grid->setVerticalSpacing(4);
    grid->setColumnStretch(1, 1);
}

void menuForm::addTitle(const QIcon &icon, const QString &title)
{
    QLabel *image = new QLabel(this);
    image->setPixmap(icon.pixmap(16));
    QLabel *text = new QLabel("<b>" + title + "</b>", this);
    QHBoxLayout *row = new QHBoxLayout();
    row->setSpacing(6);
    row->addWidget(image);
    row->addWidget(text, 1);
    grid->addLayout(row, grid->rowCount(), 0, 1, 3);
}

void menuForm::addNumber(const QString &name, const QString &unit, const getNumber &get, const setNumber &set,
                         const std::function<QString()> &hint, const bool &optional)
{
    QLineEdit *edit = new QLineEdit(this);
    edit->setAlignment(Qt::AlignRight);
    edit->setFixedWidth(edit->fontMetrics().horizontalAdvance("-0000000000"));
    const int row = grid->rowCount();
    grid->addWidget(new QLabel(name, this), row, 0);
    grid->addWidget(edit, row, 1);
    grid->addWidget(new QLabel(unit, this), row, 2);

    const number n = {edit, get, set, hint, optional};
    numbers.append(n);
    connect(edit, &QLineEdit::editingFinished, this, [=, this]()
            { apply(n); });
}

void menuForm::addButtons(const QString &name, const Mode &mode, const QList<QPair<int, QIcon>> &buttons,
                          const getInt &get, const setInt &set)
{
    QButtonGroup *group = new QButtonGroup(this);
    group->setExclusive(mode == PickOne);
    QHBoxLayout *all = new QHBoxLayout();
    all->setSpacing(0);
    for(const QPair<int, QIcon> &b : buttons)
    {
        QToolButton *button = new QToolButton(this);
        button->setIcon(b.second);
        button->setIconSize(QSize(20, 20));
        button->setCheckable(true);
        group->addButton(button, b.first);
        all->addWidget(button);
    }
    all->addStretch();
    const int row = grid->rowCount();
    grid->addWidget(new QLabel(name, this), row, 0);
    grid->addLayout(all, row, 1, 1, 2);

    refreshers.append([=]()
                      {
                          const int value = get();
                          foreach(QAbstractButton *b, group->buttons())
                          {
                              const int id = group->id(b);
                              b->setChecked(mode == PickOne ? value == id : (value & id) == id);
                          } });
    connect(group, &QButtonGroup::idClicked, this, [=, this](int id)
            {
                int value = id;
                if(mode == Switches)
                {
                    value = 0;
                    foreach(QAbstractButton *b, group->buttons())
                        if(b->isChecked())
                            value |= group->id(b);
                }
                if(value != get())
                    set(value);
                emit changed(); });
}

void menuForm::addList(const QString &name, const QStringList &items, const getInt &get, const setInt &set)
{
    QComboBox *list = new QComboBox(this);
    list->addItems(items);
    const int row = grid->rowCount();
    grid->addWidget(new QLabel(name, this), row, 0);
    grid->addWidget(list, row, 1, 1, 2);

    refreshers.append([=]()
                      { list->setCurrentIndex(get()); });
    connect(list, &QComboBox::activated, this, [=, this](int i)
            {
                if(i != get())
                    set(i);
                emit changed(); });
}

void menuForm::focusFirst()
{
    if(numbers.isEmpty())
        return;
    numbers.first().edit->setFocus();
    numbers.first().edit->selectAll();
}

QString menuForm::number::text() const
{
    const double value = get();
    return qIsNaN(value) ? QString() : unitSettings::instance().shortText(value);
}

void menuForm::refresh()
{
    for(const number &n : numbers)
    {
        n.edit->setEnabled(n.optional || !qIsNaN(n.get()));
        n.edit->setPlaceholderText(n.hint ? n.hint() : QString());
        if(n.text() != n.edit->text())
            n.edit->setText(n.text());
        n.edit->setModified(false);
    }
    for(const std::function<void()> &f : refreshers)
        f();
}

void menuForm::apply()
{
    for(const number &n : numbers)
        apply(n);
}

void menuForm::apply(const number &n)
{
    if(!n.edit->isModified())
        return;
    n.edit->setModified(false);
    bool ok;
    double value = unitSettings::toNumber(n.edit->text(), &ok);
    if(n.optional && n.edit->text().trimmed().isEmpty())
    {
        value = qQNaN();
        ok = !qIsNaN(n.get());
    }
    if(ok && value != n.get() && n.edit->text() != n.text())
        n.set(value);
    emit changed(); // shows the old value again if the text is not a number
}

// The menu would close with Enter, or start the entry below the mouse
void menuForm::keyPressEvent(QKeyEvent *e)
{
    e->setAccepted(e->key() != Qt::Key_Escape && e->key() != Qt::Key_Up && e->key() != Qt::Key_Down);
}

// Tab stays in the form, the menu would go to its next entry
bool menuForm::focusNextPrevChild(bool next)
{
    QList<QWidget *> order;
    foreach(QWidget *c, findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly))
        if((c->focusPolicy() & Qt::TabFocus) && c->isEnabled())
            order.append(c);
    if(order.isEmpty())
        return false;
    const int i = order.indexOf(focusWidget()); // -1 if there is none
    const int n = order.size();
    order.at(next ? (i + 1) % n : (i + n - (i < 0 ? 0 : 1)) % n)->setFocus(next ? Qt::TabFocusReason : Qt::BacktabFocusReason);
    return true;
}

formMenu::formMenu(QWidget *parent) :
    QMenu(parent)
{
    init();
}

formMenu::formMenu(const QString &title, QWidget *parent) :
    QMenu(title, parent)
{
    init();
}

void formMenu::init()
{
    form_ = new menuForm(this);
    QWidgetAction *a = new QWidgetAction(this);
    a->setDefaultWidget(form_);
    addAction(a);

    connect(form_, SIGNAL(changed()),
                          form_, SLOT(refresh()));
    connect(this, SIGNAL(aboutToShow()),
                         form_, SLOT(refresh()));
    connect(this, SIGNAL(aboutToHide()), // a click next to the menu keeps the typed number
                         form_, SLOT(apply()));
}

void formMenu::open(const QPoint &pos)
{
    connect(this, SIGNAL(aboutToHide()),
                         this, SLOT(deleteLater()));
    form_->refresh();
    form_->focusFirst();
    setActiveAction(actions().first());
    popup(pos);
}

void formMenu::keyPressEvent(QKeyEvent *e)
{
    if(e->key() == Qt::Key_Escape)
        form_->refresh();
    QMenu::keyPressEvent(e);
}
