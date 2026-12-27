// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef TERMOVALUEWIDGET_H
#define TERMOVALUEWIDGET_H

#include <QWidget>
#include <QPushButton>
#include "structpainter.h"
#include <QMouseEvent>

class termoValueWidget : public QWidget
{
    Q_OBJECT
public:
    explicit termoValueWidget(QWidget *parent = 0);
    ~termoValueWidget();

    static void finish(); // its value is chosen
    static bool hasInstance() { return (instance_ ? true : false); }

    void paintEvent(QPaintEvent *);
    void mousePressEvent(QMouseEvent *e);
    void mouseMoveEvent(QMouseEvent *e);
    void mouseReleaseEvent(QMouseEvent *e);
    void wheelEvent(QWheelEvent *e);
    void keyPressEvent(QKeyEvent *e);

signals:
    void chosen(const double &temp, const Load::form &typ);

private slots:
    void typChanged();

private:
    void changeValue(const double &step);
    void adjustLimites();
    QPushButton *formBut;
    double value;
    double min;
    double max;
    double minP;
    double maxP;
    bool mousePressed;
    static termoValueWidget *instance_;
    Load::form typ = Load::tempChange;

protected:
    bool eventFilter(QObject *obj, QEvent *event)
    {
        if(event->type() == QEvent::FocusIn)
        {
            this->setFocus();
            return true;
        }
        else
            return QObject::eventFilter(obj, event);
    }
};

#endif // TERMOVALUEWIDGET_H
