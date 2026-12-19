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
        this, [=]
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
        this, [=]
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

    structPainter sP;

    QTransform t(1.0, 0.0, 0.0,
                 0.0, 1.0, 0.0,
                 0.0, 0.0, 1.0);

    // first estimate of the global scale, without the loads
    QRectF boundingRect = tw.boundingNodeRect();
    double scale = qMin((size_.width() - 30) * 2 / boundingRect.width(), (size_.height() - 30) * 2 / boundingRect.height());

    // scale M and P so that they look good
    double mScale = tw.mMax();
    if(mScale != 0)
    {
        tw.setScaleM(120 / mScale);
    }
    double pScale = tw.pMax();
    if(pScale != 0)
    {
        tw.setScaleP(size_.height() / 3 / scale / pScale);
    }

    // final scale, with the loads
    boundingRect = tw.boundingRect();
    scale = qMin((size_.width() - 30) * 2 / boundingRect.width(), (size_.height() - 30) * 2 / boundingRect.height());

    t.translate(-boundingRect.x() * scale + size_.width() - boundingRect.width() * scale / 2,
                -boundingRect.y() * scale + size_.height() - boundingRect.height() * scale / 2);
    t.scale(scale, scale);

    QPainter p(&device);
    p.scale(0.5, 0.5);
    sP.drawStruct(tw, &p, &t,
                  Colin::beam |
                      Colin::node |
                      Colin::nload |
                      Colin::bearing |
                      Colin::joint);
    emit finished(current, device);
}
