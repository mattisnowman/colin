// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SCALEPANEL_H
#define SCALEPANEL_H

#include "dropdown.h"
#include "scalewidget.h"
#include "structure.h"

/* The scales of the deformations, forces, line loads and moments and of the results
 * window, for the current file */
class scalePanel : public dropDown
{
    Q_OBJECT
public:
    explicit scalePanel(QWidget *parent = 0);

public slots:
    void setTw(Structure *t);
    void autoScale(); // after a calculation
    void fitAll();

private slots:
    void dumpTw(QObject *o);
    void showValues();
    void setRanges();

private:
    struct scale
    {
        scaleWidget *widget;
        const double &(Structure::*value)() const;
        void (Structure::*setValue)(const double &);
        double (Structure::*max)() const; // the biggest value that is drawn, 0 if the scale is relative to it
        double part = 0.15; // of the structure, its size after autoScale()
    };

    void addScale(const QString &name, scale s);
    void multiply(const scale &s, const double &factor);
    void setRange(const scale &s);
    void showValue(const scale &s);
    void autoScale(const scale &s);

    QList<scale> scales;
    Structure *tw;
};

#endif // SCALEPANEL_H
