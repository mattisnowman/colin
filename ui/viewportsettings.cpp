// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "viewportsettings.h"

#include <QSettings>

// in the order of Colin::Color
static const struct
{
    const char *name;
    QRgb light, dark;
} defaultColors[] = {
    {"node", 0xe0483e, 0xff5a5a},
    {"beam", 0x23272e, 0xebebeb},
    {"bearing", 0x23272e, 0xebebeb},
    {"load1", 0x0a8fdb, 0x00aaff},
    {"load2", 0xffffff, 0x222428},
    {"reaction", 0x4f9d1f, 0x9bff53},
    {"background", 0xf5f6f8, 0x222428},
    {"selection", 0x1e88e5, 0x4aa8ff},
    {"node_ref", 0x9aa1ad, 0x7b828d},
    {"beam_ref", 0x9aa1ad, 0x7b828d},
    {"bearing_ref", 0x9aa1ad, 0x7b828d},
    {"grid", 0xdce0e6, 0x383c43},
    {"N_p", 0x2f9e5b, 0x50dc64},
    {"Q_p", 0x2b6fe8, 0x5a96ff},
    {"M_p", 0xe0483e, 0xff5a5a},
    {"N_m", 0x8aa80f, 0xbee63c},
    {"Q_m", 0x8e4fe6, 0xbe82ff},
    {"M_m", 0xe08600, 0xffaa00},
};

// of the four viewports
static const Colin::Elements theories = Colin::thI | Colin::thIQ | Colin::thII;
static const Colin::Elements defaultElements[] = {
    Colin::u | Colin::nload | Colin::node | Colin::beam | Colin::support | Colin::joint | theories,
    Colin::N | Colin::beam | theories,
    Colin::Q | Colin::beam | theories,
    Colin::M | Colin::beam | theories,
};

static colorSettings loadColors()
{
    // Colin used to save all the colors, also the ones nobody has changed
    QSettings settings;
    for(const auto &[key, color] : {std::pair("colors/background", QColor(230, 230, 220)), std::pair("colors/grid", QColor(140, 140, 140))})
        if(settings.value(key).value<QColor>() == color)
            settings.remove(key);

    QList<colorSettings::entry> entries;
    for(int c = 0; c < int(std::size(defaultColors)); c++)
        entries.append({defaultColors[c].name, Colin::colorToString(Colin::Color(c)), defaultColors[c].light, defaultColors[c].dark});
    return colorSettings(entries);
}

viewPortSettings::viewPortSettings() :
    colors_(loadColors())
{
    toDraw_ = Colin::drawMove;
    toClip_ = Colin::noRequest;
    loadSettings();
}

void viewPortSettings::loadSettings()
{
    QSettings settings("clazzes.org", "Colin", this);
    drawList.clear();
    links.clear();
    for(int i = 0; i < 4; i++)
    {
        const int elements = settings.value(QString("elements/viewport%1").arg(i + 1), int(defaultElements[i])).toInt();
        drawList.append(static_cast<Colin::Element>(elements));
        links.append(settings.value(QString("linked/viewport%1").arg(i + 1), true).toBool());
    }

    CtrlMod = static_cast<Colin::Elements>(settings.value("modifier/ctrl", static_cast<int>(Colin::N | Colin::M)).toInt());
    ShiftMod = static_cast<Colin::Elements>(settings.value("modifier/shift", static_cast<int>(Colin::u)).toInt());

    AAOn = (settings.value("drawing/antiAliasing", 1).toInt() == 1);
    emit settingschanged();
}

void viewPortSettings::saveSettings()
{
    QSettings settings("clazzes.org", "Colin");
    colors_.saveSettings();
    for(int i = 0; i < 4; i++)
    {
        settings.setValue(QString("elements/viewport%1").arg(i + 1), static_cast<int>(drawList.at(i)));
        settings.setValue(QString("linked/viewport%1").arg(i + 1), links.at(i));
    }

    settings.setValue("modifier/ctrl", static_cast<int>(CtrlMod));
    settings.setValue("modifier/shift", static_cast<int>(ShiftMod));

    settings.setValue("drawing/antiAliasing", (AAOn ? 1 : 0));
}

void viewPortSettings::setCurrentAction(Colin::Action a)
{
    toDraw_ = a;
    emit currentActionChanged(toDraw_);
}

void viewPortSettings::setClipBoard(Colin::clipboardAction a)
{
    toClip_ = a;
    emit clipBoardActionChanged(a);
}

Colin::Elements viewPortSettings::wheelMod(const Qt::KeyboardModifiers &mod)
{
    if(mod.testFlag(Qt::ControlModifier))
        return CtrlMod;
    if(mod.testFlag(Qt::ShiftModifier))
        return ShiftMod;
    return Colin::voidView;
}

void viewPortSettings::setCtrlMod(const Colin::Elements &e)
{
    CtrlMod = e;
}

void viewPortSettings::setShiftMod(const Colin::Elements &e)
{
    ShiftMod = e;
}
