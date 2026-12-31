// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "clipboard.h"

#include <QClipboard>
#include <QCoreApplication>
#include <QGuiApplication>

#include "library.h"
#include "structure.h"
#include "viewportsettings.h"
#include "xmlreader.h"
#include "xmlwriter.h"

void clipboard::copy(const Structure &tw, const std::optional<QPointF> &base)
{
    if(tw.isSelectionEmpty())
        return;
    QByteArray xml;
    XmlWriter(&xml).writeSelection(tw, base);
    XmlWriter::toClipboard(xml);
}

static Structure *waiting = nullptr;

Structure *clipboard::toPaste()
{
    return waiting;
}

void clipboard::clear()
{
    delete waiting;
    waiting = nullptr;
    viewPortSettings::instance().setClipBoard(Colin::noRequest);
}

QStringList clipboard::paste()
{
    clear();
    waiting = new Structure();
    XmlReader reader(waiting);
    const bool ok = reader.read(QGuiApplication::clipboard()->text().toUtf8());

    if(ok && waiting->node_n() > 0)
        viewPortSettings::instance().setClipBoard(Colin::pasteRequest);
    else if(ok && waiting->load_n() > 0)
        viewPortSettings::instance().setClipBoard(waiting->load(0).isOnBeam() ? Colin::pasteLoadRequestBeam : Colin::pasteLoadRequestNode);
    else
        clear();

    QStringList news;
    if(!waiting)
        for(const int i : reader.crossSections()) // copied in Colin-cs
            news.append(QCoreApplication::translate("MainWindow", "cross section \"%1\" is in the library").arg(LIB.crossSection(i).name().toHtmlEscaped()));
    return news;
}
