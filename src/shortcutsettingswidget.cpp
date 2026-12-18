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

#include "shortcutsettingswidget.h"

shortcutEdit::shortcutEdit(QWidget *parent) :
    QKeySequenceEdit(parent)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    setMaximumSequenceLength(1);
#endif
}

void shortcutEdit::keyPressEvent(QKeyEvent *e)
{
    if(e->modifiers() == Qt::NoModifier && e->key() == Qt::Key_Escape)
        emit canceled();
    else if(e->modifiers() == Qt::NoModifier && e->key() == Qt::Key_Backspace)
        emit removed();
    else
        QKeySequenceEdit::keyPressEvent(e);
}

shortcutSettingsWidget::shortcutSettingsWidget(QWidget *parent) :
    QWidget(parent)
{
    shortcutSettings &scS = shortcutSettings::instance();
    layout = new QGridLayout(this);

    old = -1;

    setter = new QButtonGroup(this);
    restorer = new QButtonGroup(this);

    QPushButton *setB = NULL;
    QPushButton *restoreB = NULL;
    QLabel *icon = NULL;
    QLabel *name = NULL;
    QLabel *shortcut = NULL;

    editor = new shortcutEdit(this);
    editor->hide();
    int i = 0;
    for(const act &a : scS.actions())
    {
        setB = new QPushButton(tr("change"), this);
        setB->setFixedWidth(180);
        restoreB = new QPushButton(tr("restore"), this);

        icon = new QLabel(this);
        const QIcon actionIcon = a.a->icon();
        colinIcons::showPixmap(icon, [=]()
                               { return actionIcon.pixmap(32); });
        icon->setFixedHeight(32);

        name = new QLabel(a.name, this);

        shortcut = new QLabel(this);
        colinIcons::showPixmap(shortcut, [=]()
                               { return colinIcons::instance().icon(shortcutSettings::instance().action(i).a->shortcut()); });

        shortcuts.append(shortcut);

        setter->addButton(setB, i);
        restorer->addButton(restoreB, i);

        layout->addWidget(icon, i, 0, 1, 1);
        layout->addWidget(name, i, 1, 1, 1);
        layout->addWidget(shortcut, i, 2, 1, 1);
        layout->addWidget(setB, i, 3, 1, 1);
        layout->addWidget(restoreB, i, 4, 1, 1);

        i++;
    }

    QLabel *explain = new QLabel(this);

    explain->setText(tr("Click on \"change\" and press the new keys.\n"
                        "Esc keeps the old shortcut, Backspace removes it."));

    layout->addWidget(explain, 1, 6, i, 1, Qt::AlignTop);

    layout->setColumnMinimumWidth(5, 50);

    connect(setter, SIGNAL(idClicked(int)),
                           this, SLOT(buttonClicked(int)));

    connect(editor, SIGNAL(editingFinished()),
                           this, SLOT(setShortCut()));

    connect(editor, SIGNAL(canceled()),
                           this, SLOT(closeEditor()));

    connect(editor, SIGNAL(removed()),
                           this, SLOT(removeShortCut()));

    connect(restorer, SIGNAL(idClicked(int)),
                             this, SLOT(restoreShortCut(int)));
}

void shortcutSettingsWidget::buttonClicked(const int &i)
{
    closeEditor();
    setter->button(i)->hide();
    layout->addWidget(editor, i, 3, 1, 1);
    editor->clear();
    editor->show();
    editor->setFocus();
    old = i;
}

void shortcutSettingsWidget::closeEditor()
{
    if(old == -1)
        return;
    const int i = old;
    old = -1;
    setter->button(i)->show();
    setter->button(i)->setFocus(); // the editor finishes, but there is no row to change anymore
    editor->hide();
}

void shortcutSettingsWidget::setShortCut()
{
    if(old == -1)
        return;
    const int i = old;
    const QKeySequence keys = editor->keySequence();
    closeEditor();
    if(!keys.isEmpty()) // empty if the editor just lost the focus
        assign(i, QKeySequence(keys[0]));
}

void shortcutSettingsWidget::removeShortCut()
{
    if(old == -1)
        return;
    const int i = old;
    closeEditor();
    assign(i, QKeySequence());
}

void shortcutSettingsWidget::restoreShortCut(const int &i)
{
    assign(i, shortcutSettings::instance().action(i).system);
}

void shortcutSettingsWidget::assign(const int &i, const QKeySequence &keys)
{
    shortcutSettings &scS = shortcutSettings::instance();
    for(int j = 0; j < scS.Count(); j++)
    {
        if(j == i || keys.isEmpty() || scS.action(j).a->shortcut() != keys)
            continue;
        if(QMessageBox::question(this,
                                 tr("shortcut in use!"),
                                 QString(tr("The shortcut you choose is occupied by the action") + " \"%1\".\n" + tr("Replace?")).arg(scS.action(j).name)) != QMessageBox::Yes)
            return;
        scS.setShortut(j, QKeySequence()); // a shortcut of two actions starts none of them
        actualize(j);
    }
    scS.setShortut(i, keys);
    actualize(i);
}

void shortcutSettingsWidget::actualize(const int &i)
{
    shortcuts[i]->setPixmap(colinIcons::instance().icon(
        shortcutSettings::instance().action(i).a->shortcut()));
}
