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

#ifndef SHORTCUTSETTINGSWIDGET_H
#define SHORTCUTSETTINGSWIDGET_H

#include <QWidget>
#include <QGridLayout>
#include <QPushButton>
#include <QButtonGroup>
#include <QLabel>
#include <QKeySequenceEdit>
#include <QMessageBox>
#include <QKeyEvent>

#include "colinicons.h"
#include "shortcutsettings.h"

/* takes the pressed keys as shortcut, Esc and Backspace have a special meaning */
class shortcutEdit : public QKeySequenceEdit
{
    Q_OBJECT
public:
    explicit shortcutEdit(QWidget *parent = 0);

signals:
    void canceled();
    void removed();

protected:
    void keyPressEvent(QKeyEvent *e);
};

class shortcutSettingsWidget : public QWidget
{
    Q_OBJECT
public:
    explicit shortcutSettingsWidget(QWidget *parent = 0);

public slots:
    void buttonClicked(const int &i);
    void setShortCut();
    void removeShortCut();
    void restoreShortCut(const int &i);
    void closeEditor();

private:
    void assign(const int &i, const QKeySequence &keys);
    void actualize(const int &i);

    QButtonGroup *setter;
    QButtonGroup *restorer;
    shortcutEdit *editor;
    QGridLayout *layout;

    QList<QLabel *> shortcuts;
    int old; // the row of the editor, -1 if it is hidden
};

#endif // SHORTCUTSETTINGSWIDGET_H
