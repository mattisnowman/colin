// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SCALEVALUE_H
#define SCALEVALUE_H

#include <QPointer>

#include "colinfile.h"
#include "scales.h"

/* A scale of the drawing for a slider, which ends at the double of the value it started with */
class scaleValue : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(ScaleValue)
    Q_PROPERTY(colinFile *file READ file WRITE setFile NOTIFY changed REQUIRED)
    Q_PROPERTY(int number MEMBER number REQUIRED)
    Q_PROPERTY(QString name READ name NOTIFY changed)
    Q_PROPERTY(double position READ position WRITE setPosition NOTIFY changed) // 0 to 1
public:
    colinFile *file() const { return file_; }
    void setFile(colinFile *f);
    QString name() const { return what().name; }
    double position() const { return qMin(value() / end, 1.); }
    void setPosition(double p) { (tw()->*what().setValue)(p * end); }

    Q_INVOKABLE void multiply(double factor);
    Q_INVOKABLE void fit();
    Q_INVOKABLE void setRange();

signals:
    void changed();

private:
    const scale &what() const { return scale::all().at(number); }
    Structure *tw() const { return file_->structure(); }
    double value() const { return file_ ? (tw()->*what().value)() : 0; } // QML asks before it is set

    QPointer<colinFile> file_;
    int number = 0;
    double end = 1;
};

#endif // SCALEVALUE_H
