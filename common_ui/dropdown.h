// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef DROPDOWN_H
#define DROPDOWN_H

#include <QAbstractButton>
#include <QKeyEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QVBoxLayout>

/* A button of a drop-down panel, the same look as the load case selector.
 * The icon size has to be set before the panel is shown for the first time */
class panelButton : public QAbstractButton
{
    Q_OBJECT
public:
    panelButton(const QIcon &icon, const QString &name, QWidget *parent = 0);

    void setGrayIfOff(const bool &on) { grayIfOff = on; }
    void setMarked(const bool &on);
    QSize sizeHint() const;

protected:
    void paintEvent(QPaintEvent *);

private:
    int iconSpace() const { return iconSize().width() + 10; }

    bool grayIfOff;
    bool marked; // with the arrow keys
};

/* The panels that drop from the buttons of the toolbar. It is a menu to open and
 * close like one, but it has widgets and no actions. The arrow keys and Enter work
 * for all of its panelButtons, and a click next to them does not close it */
class dropDown : public QMenu
{
    Q_OBJECT
public:
    explicit dropDown(QWidget *parent = 0);

    QSize sizeHint() const { return box->totalSizeHint(); }
    void addButton(QAction *a);

protected:
    void paintEvent(QPaintEvent *);
    void mousePressEvent(QMouseEvent *e);
    void mouseReleaseEvent(QMouseEvent *e);
    void keyPressEvent(QKeyEvent *e);

    QVBoxLayout *box;

private slots:
    void mark(panelButton *b = 0);

private:
    panelButton *marked;
};

#endif // DROPDOWN_H
