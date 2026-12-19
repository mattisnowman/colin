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

#ifndef VIEWPORTSETTINGS_H
#define VIEWPORTSETTINGS_H

#include <QObject>
#include <QColor>
#include <QSettings>

#include "appearance.h"
#include "colin_namespace.h"

#define VIEWSETTINGS viewPortSettings::instance()

class viewPortSettings : public QObject
{
    Q_OBJECT
public:
    static viewPortSettings &instance()
    {
        if(!instance_)
            instance_ = new viewPortSettings();
        return *instance_;
    }

    inline const Colin::Action &toDraw() const { return toDraw_; }
    inline const Colin::clipboardAction &toClip() const { return toClip_; }
    // the light and the dark mode have their own colors
    const QColor &color(Colin::Color c) const { return color(c, appearance::isDark()); }
    const QColor &color(Colin::Color c, bool dark) const { return colors[dark].at(int(c)); }
    // for lines and text right on the background
    QColor ink() const { return color(Colin::C_Background).lightness() < 128 ? QColor(235, 235, 235) : QColor(0, 0, 0); }
    const Colin::Elements &elements(const int &i) const { return drawList.at(i); }
    void setElements(const int &id_, const Colin::Elements &e)
    {
        drawList[id_] = e;
        emit settingschanged();
    }
    void setColor(Colin::Color, const QColor &color); // only for the visible mode
    int bearingSize() const { return 32; }
    inline const int &widgetCount() const { return widgetC; }

    Colin::Elements wheelMod(const Qt::KeyboardModifiers &mod);

    const bool &antialiasing() const { return AAOn; }
    void setAntiAliasing(const bool &isOn) { AAOn = isOn; }

    const double &MtoRad() const { return mRad; }
    void setMtoRad(const double &m) { mRad = m; }

    const QSize &exportSize() const { return exportS; }
    void setExportSize(const QSize &size) { exportS = size; }

    const double &resultsWidgetScale() const { return rWS; }
    void setResultsWidgetScale(const double &s) { rWS = s; }

    void loadSettings();
    void saveSettings();

signals:
    void settingschanged();
    void countchanged(int i);
    void currentActionChanged(Colin::Action a);
    void clipBoardActionChanged(Colin::clipboardAction a);

public slots:
    void setCurrentAction(Colin::Action a);
    void setClipBoard(Colin::clipboardAction a);
    void setCtrlMod(const Colin::Elements &e);
    void setShiftMod(const Colin::Elements &e);
    void setAltMod(const Colin::Elements &e);
    inline void setWidgetCount(int i)
    {
        widgetC = i;
        emit countchanged(i);
    }

private:
    Q_DISABLE_COPY(viewPortSettings)

    viewPortSettings() :
        QObject()
    {
        toDraw_ = Colin::drawMove;
        toClip_ = Colin::noRequest;
        loadSettings();
    }

    static viewPortSettings *instance_;
    QList<Colin::Elements> drawList;
    QList<QColor> colors[2]; // light, dark
    Colin::Action toDraw_;
    Colin::clipboardAction toClip_;
    Colin::Elements CtrlMod;
    Colin::Elements ShiftMod;
    Colin::Elements AltMod;
    int widgetC;
    bool AAOn;
    double mRad;
    double rWS;
    QSize exportS;
};

#endif // VIEWPORTSETTINGS_H
