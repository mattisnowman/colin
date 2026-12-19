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

#include "viewportsettings.h"

viewPortSettings *viewPortSettings::instance_ = NULL;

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
    {"selection", 0xff9500, 0xffaa00},
    {"node_ref", 0x9aa1ad, 0x7b828d},
    {"beam_ref", 0x9aa1ad, 0x7b828d},
    {"bearing_ref", 0x9aa1ad, 0x7b828d},
    {"grid", 0xc4cad3, 0x4a4f57},
    {"N_p", 0x2f9e5b, 0x50dc64},
    {"Q_p", 0x2b6fe8, 0x5a96ff},
    {"M_p", 0xe0483e, 0xff5a5a},
    {"N_m", 0x8aa80f, 0xbee63c},
    {"Q_m", 0x8e4fe6, 0xbe82ff},
    {"M_m", 0xe08600, 0xffaa00},
};

static QString colorKey(int c, bool dark)
{
    return QString(dark ? "colorsDark/" : "colors/") + defaultColors[c].name;
}

static QColor defaultColor(int c, bool dark)
{
    return QColor(dark ? defaultColors[c].dark : defaultColors[c].light);
}

// Colin used to save all the colors, also the ones nobody has changed
static bool isOldDefault(int c, const QColor &color)
{
    return (c == int(Colin::C_Background) && color == QColor(230, 230, 220)) ||
           (c == int(Colin::C_Grid) && color == QColor(140, 140, 140));
}

void viewPortSettings::loadSettings()
{
    QSettings settings("clazzes.org", "Colin", this);
    for(bool dark : {false, true})
    {
        colors[dark].clear();
        for(int c = 0; c < int(std::size(defaultColors)); c++)
        {
            const QColor saved = settings.value(colorKey(c, dark)).value<QColor>();
            const bool useSaved = saved.isValid() && (dark || !isOldDefault(c, saved));
            colors[dark].append(useSaved ? saved : defaultColor(c, dark));
        }
    }

    drawList.clear();
    drawList.append(static_cast<Colin::Element>(
        settings.value("elements/viewport1",
                       static_cast<int>(
                           Colin::u |
                           Colin::nload |
                           Colin::node |
                           Colin::beam |
                           Colin::bearing |
                           Colin::joint |
                           Colin::thI |
                           Colin::thIQ |
                           Colin::thII))
            .toInt()));

    drawList.append(static_cast<Colin::Element>(
        settings.value("elements/viewport2",
                       static_cast<int>(
                           Colin::N |
                           Colin::beam |
                           Colin::thI |
                           Colin::thIQ |
                           Colin::thII))
            .toInt()));

    drawList.append(static_cast<Colin::Element>(
        settings.value("elements/viewport3",
                       static_cast<int>(
                           Colin::Q |
                           Colin::beam |
                           Colin::thI |
                           Colin::thIQ |
                           Colin::thII))
            .toInt()));

    drawList.append(static_cast<Colin::Element>(
        settings.value("elements/viewport4",
                       static_cast<int>(
                           Colin::M |
                           Colin::beam |
                           Colin::thI |
                           Colin::thIQ |
                           Colin::thII))
            .toInt()));

    CtrlMod = static_cast<Colin::Elements>(settings.value("modifier/zoom_ctrl", static_cast<int>(Colin::N)).toInt());
    ShiftMod = static_cast<Colin::Elements>(settings.value("modifier/zoom_shift", static_cast<int>(Colin::u)).toInt());
    AltMod = static_cast<Colin::Elements>(settings.value("modifier/zoom_alt", static_cast<int>(Colin::M)).toInt());

    AAOn = (settings.value("drawing/anitAliasing", 1).toInt() == 1);
    mRad = settings.value("drawing/mToRad", 40.).toDouble();
    rWS = settings.value("drawing/resultVisualWidgetScale", 100.).toDouble();
    exportS.setWidth(settings.value("drawing/exportWidth", 1400).toInt());
    exportS.setHeight(settings.value("drawing/exportHeight", 1000).toInt());
}

void viewPortSettings::saveSettings()
{
    QSettings settings("clazzes.org", "Colin");
    for(bool dark : {false, true})
    {
        for(int c = 0; c < int(std::size(defaultColors)); c++)
        {
            if(colors[dark].at(c) == defaultColor(c, dark))
                settings.remove(colorKey(c, dark));
            else
                settings.setValue(colorKey(c, dark), colors[dark].at(c));
        }
    }

    for(int i = 0; i < 4; i++)
        settings.setValue(QString("elements/viewport%1").arg(i + 1), static_cast<int>(drawList.at(i)));

    settings.setValue("modifier/zoom_ctrl", static_cast<int>(CtrlMod));
    settings.setValue("modifier/zoom_shift", static_cast<int>(ShiftMod));
    settings.setValue("modifier/zoom_alt", static_cast<int>(AltMod));

    settings.setValue("drawing/anitAliasing", (AAOn ? 1 : 0));
    settings.setValue("drawing/mToRad", mRad);
    settings.setValue("drawing/resultVisualWidgetScale", rWS);

    settings.setValue("drawing/exportWidth", exportS.width());
    settings.setValue("drawing/exportHeight", exportS.height());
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

void viewPortSettings::setColor(Colin::Color c, const QColor &color)
{
    colors[appearance::isDark()][int(c)] = color;
}

Colin::Elements viewPortSettings::wheelMod(const Qt::KeyboardModifiers &mod)
{
    if(mod.testFlag(Qt::ControlModifier))
        return CtrlMod;
    if(mod.testFlag(Qt::ShiftModifier))
        return ShiftMod;
    if(mod.testFlag(Qt::AltModifier))
        return AltMod;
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

void viewPortSettings::setAltMod(const Colin::Elements &e)
{
    AltMod = e;
}
