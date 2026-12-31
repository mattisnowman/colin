// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "viewportsettings.h"

#include <QSettings>

// of the four viewports
static const Colin::Elements defaultElements[] = {
    Colin::u | Colin::nload | Colin::numbers | Colin::beam | Colin::support | Colin::joint,
    Colin::N | Colin::beam,
    Colin::Q | Colin::beam,
    Colin::M | Colin::beam,
};

static colorSettings loadColors()
{
    return colorSettings({
        // in the order of Colin::Color
        {"node", QObject::tr("nodes"), 0xe0483e, 0xff5a5a},
        {"beam", QObject::tr("beams"), 0x23272e, 0xebebeb},
        {"bearing", QObject::tr("supports"), 0x23272e, 0xebebeb},
        {"load1", QObject::tr("loads"), 0x0a8fdb, 0x00aaff},
        {"load2", QObject::tr("handles of the loads"), 0xffffff, 0x222428},
        {"reaction", QObject::tr("reactions"), 0x4f9d1f, 0x9bff53},
        {"background", QObject::tr("background"), 0xf5f6f8, 0x222428},
        {"selection", QObject::tr("selection"), 0x1e88e5, 0x4aa8ff},
        {"node_ref", QObject::tr("nodes (reference configuration)"), 0x9aa1ad, 0x7b828d},
        {"beam_ref", QObject::tr("beams (reference configuration)"), 0x9aa1ad, 0x7b828d},
        {"bearing_ref", QObject::tr("supports (reference configuration)"), 0x9aa1ad, 0x7b828d},
        {"grid", QObject::tr("grid"), 0xdce0e6, 0x383c43},
        {"N_p", QObject::tr("normal force") + " (+)", 0x2f9e5b, 0x50dc64},
        {"Q_p", QObject::tr("shear force") + " (+)", 0x2b6fe8, 0x5a96ff},
        {"M_p", QObject::tr("moment") + " (+)", 0xe0483e, 0xff5a5a},
        {"N_m", QObject::tr("normal force") + " (-)", 0x8aa80f, 0xbee63c},
        {"Q_m", QObject::tr("shear force") + " (-)", 0x8e4fe6, 0xbe82ff},
        {"M_m", QObject::tr("moment") + " (-)", 0xe08600, 0xffaa00},
    });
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
    foundResults = settings.value("found/results", false).toBool();
    foundViews = settings.value("found/views", false).toBool();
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
    settings.setValue("found/results", foundResults);
    settings.setValue("found/views", foundViews);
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
