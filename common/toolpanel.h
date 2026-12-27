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

#ifndef TOOLPANEL_H
#define TOOLPANEL_H

#include <QButtonGroup>
#include <QSlider>

#include "dropdown.h"

/* A column of big buttons that drops from a button of the toolbar,
 * used by the supports, the hinges, the loads, the zoom and the snap */
class toolPanel : public dropDown
{
    Q_OBJECT
public:
    enum class Mode
    {
        PickOne, // one of the buttons is on, the panel closes after a click
        Switches // every button can be on or off, the panel stays open
    };
    using enum Mode;

    explicit toolPanel(const Mode &m, QWidget *parent = 0);

    void addTool(const int &id, const QIcon &icon, const QString &name);
    void addSlider(const QString &name, const QString &unit, const int &min, const int &max, const int &value);

    // the id of the button that is on, or the sum of the ids of all switches that are on
    int value() const;
    void setValue(const int &v);

public slots:
    void setToolsEnabled(const bool &on); // gray but still visible

signals:
    void valueChanged(int value); // only if the user clicks on a button
    void sliderChanged(int value);

protected:
    void keyPressEvent(QKeyEvent *e);

private slots:
    void click();

private:
    Mode mode;
    QButtonGroup *group;
    QSlider *slider;
};

#endif // TOOLPANEL_H
