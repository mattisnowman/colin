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

#include "previewrenderer.h"

#include <QFile>

previewRenderer::previewRenderer(const QSize &s) :
    size_(s)
{
}

previewRenderer::~previewRenderer()
{
    thread_.quit();
    thread_.wait();
}

void previewRenderer::start()
{
#if QT_CONFIG(thread)
    moveToThread(&thread_);
    thread_.start(QThread::IdlePriority);
#endif
}

void previewRenderer::renderFile(const QString &url)
{
    QMetaObject::invokeMethod(
        this, [=, this]
        {
            toDo_.removeAll(url);
            toDo_.append(url);
            // behind all waiting calls of renderFile(), so a file is drawn only once
            QMetaObject::invokeMethod(this, &previewRenderer::renderNext, Qt::QueuedConnection); },
        Qt::QueuedConnection);
}

void previewRenderer::setSize(const QSize &s)
{
    QMetaObject::invokeMethod(
        this, [=, this]
        { size_ = s; },
        Qt::QueuedConnection);
}

void previewRenderer::renderNext()
{
    if(toDo_.isEmpty())
        return;
    const QString current = toDo_.takeFirst();

#ifndef QT_NO_DEBUG
    QTextStream debugS(stdout);
    debugS << "rendering \""
           << current << "\""
           << Qt::endl;
#endif

    QFile f(current);
    if(!f.exists() || !f.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    wgv_tw tw;
    XmlReader Xr(&tw);
    if(!Xr.read(&f))
        return;

    QImage device(size_, QImage::Format_RGB32);
    device.fill(viewPortSettings::instance().color(Colin::C_Background));

    // scale M and P so that they look good
    double mScale = tw.mMax();
    if(mScale != 0)
    {
        tw.setScaleM(120 / mScale);
    }
    double pScale = tw.pMax();
    if(pScale != 0)
    {
        const double scale = structPainter::overview(tw.boundingNodeRect(), size_).m11(); // without the loads
        tw.setScaleP(size_.height() / 3 / scale / pScale);
    }

    QPainter p(&device);
    structPainter().drawOverview(tw, &p, size_);
    emit finished(current, device);
}
