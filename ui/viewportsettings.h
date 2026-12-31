// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef VIEWPORTSETTINGS_H
#define VIEWPORTSETTINGS_H

#include <QObject>

#include "colorsettings.h"
#include "colin_namespace.h"

class viewPortSettings : public QObject
{
    Q_OBJECT
public:
    static viewPortSettings &instance()
    {
        static viewPortSettings *const instance = new viewPortSettings();
        return *instance;
    }

    inline const Colin::Action &toDraw() const { return toDraw_; }
    inline const Colin::clipboardAction &toClip() const { return toClip_; }
    colorSettings &colors() { return colors_; }
    const QColor &color(Colin::Color c) const { return colors_.color(int(c)); }
    // for lines and text right on the background
    QColor ink() const { return color(Colin::C_Background).lightness() < 128 ? QColor(235, 235, 235) : QColor(0, 0, 0); }
    const Colin::Elements &elements(const int &i) const { return drawList.at(i); }
    void setElements(const int &id_, const Colin::Elements &e)
    {
        drawList[id_] = e;
        foundResults = true;
        emit settingschanged();
    }
    bool isLinked(const int &i) const { return links.at(i); }
    void setLinked(const int &i, const bool &on)
    {
        links[i] = on;
        emit linkedChanged(i);
    }

    Colin::Elements wheelMod(const Qt::KeyboardModifiers &mod);

    const bool &antialiasing() const { return AAOn; }
    void setAntiAliasing(const bool &isOn) { AAOn = isOn; }

    bool foundResults, foundViews; // the user has used them once, no hint is needed

    void loadSettings();
    void saveSettings();

signals:
    void settingschanged();
    void linkedChanged(int i);
    void currentActionChanged(Colin::Action a);
    void clipBoardActionChanged(Colin::clipboardAction a);

public slots:
    void setCurrentAction(Colin::Action a);
    void setClipBoard(Colin::clipboardAction a);
    void setCtrlMod(const Colin::Elements &e) { CtrlMod = e; }
    void setShiftMod(const Colin::Elements &e) { ShiftMod = e; }

private:
    Q_DISABLE_COPY(viewPortSettings)

    viewPortSettings();

    QList<Colin::Elements> drawList;
    QList<bool> links; // the viewports with the same view
    colorSettings colors_;
    Colin::Action toDraw_;
    Colin::clipboardAction toClip_;
    Colin::Elements CtrlMod;
    Colin::Elements ShiftMod;
    bool AAOn;
};

#endif // VIEWPORTSETTINGS_H
