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

#include "treedelegate.h"

#include "colinicons.h"
#include "loadvalue.h"

#include <QLineEdit>

treeDelegate::treeDelegate(QObject *parent) :
    QItemDelegate(parent)
{
}

QWidget *treeDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const int kind = index.data(32).toInt();
    QStringList items; // to choose from
    switch(kind)
    {
    case wgv_tw::Mat:
        items = LIB.matNames();
        break;
    case wgv_tw::Profile:
        items = LIB.profileNames();
        break;
    case wgv_tw::Bearing_h:
    case wgv_tw::Bearing_v:
    case wgv_tw::Bearing_m:
    case wgv_tw::Spring:
        items << tr("free") << tr("locked");
        if(!items.contains(index.data(0).toString())) // the spring
            items << index.data(0).toString();
        break;
    case wgv_tw::ID_load:
    case wgv_tw::newLoadTyp:
        items = loadNames();
        break;
    case wgv_tw::LoadSet:
        items << tr("none");
        Q_FALLTHROUGH();
    case wgv_tw::CLSBLS:
    case wgv_tw::newCLSBLS:
    {
        const wgv_tw *tw = filelist::instance().currentFile();
        for(int i = 0; i < tw->bls_n(); i++)
            items << tw->bls(i).name();
        if(kind != wgv_tw::LoadSet)
            items << wgv_bls::gravitySet().name();
        break;
    }
    case wgv_tw::newBLS:
    case wgv_tw::newCLS:
    {
        QLineEdit *edit = new QLineEdit(parent);
        edit->setPlaceholderText(tr("name"));
        edit->setAutoFillBackground(true);
        edit->setFocus();
        return edit;
    }
    default:
        QWidget *edit = QItemDelegate::createEditor(parent, option, index);
        edit->setFocus();
        return edit;
    }

    QComboBox *combo = new QComboBox(parent);
    combo->addItems(items);
    if(kind == wgv_tw::ID_load || kind == wgv_tw::newLoadTyp)
        for(int i = 0; i < combo->count(); i++)
            combo->setItemIcon(i, colinIcons::instance().icon(wgv_load::form(i)));
    combo->setEditable(kind == wgv_tw::Spring || kind == wgv_tw::Bearing_h ||
                       kind == wgv_tw::Bearing_v || kind == wgv_tw::Bearing_m);
    connect(combo, SIGNAL(activated(int)),
                          this, SLOT(emitCommitData()));
    combo->setFocus();
    return combo;
}

void treeDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    QComboBox *combo = qobject_cast<QComboBox *>(editor);
    if(combo)
    {
        QString text = index.data().toString();
        if(index.data(32) == wgv_tw::ID_load)
            text = text.section(' ', 1); // without the number
        combo->setCurrentIndex(combo->findText(text, Qt::MatchExactly));
    }
    else if(index.data() != index.data(hintRole)) // the editor starts empty instead of with the hint
        QItemDelegate::setEditorData(editor, index);
}

void treeDelegate::setModelData(QWidget *editor, QAbstractItemModel *model, const QModelIndex &index) const
{
    QComboBox *combo = qobject_cast<QComboBox *>(editor);
    if(!combo)
    {
        QItemDelegate::setModelData(editor, model, index);
        return;
    }
    model->setData(index, combo->currentText());
}

void treeDelegate::emitCommitData()
{
    emit commitData(qobject_cast<QWidget *>(sender()));
}

bool treeDelegate::eventFilter(QObject *obj, QEvent *event)
{
    if(event->type() != QEvent::KeyPress)
        return QItemDelegate::eventFilter(obj, event);

    QWidget *editor = static_cast<QWidget *>(obj);
    const auto close = [=, this]()
    {
        editor->removeEventFilter(this); // it would write the value when the focus leaves
        emit closeEditor(editor);        // gives the focus back to the tree
        editor->deleteLater();
    };
    const auto writeAndClose = [=, this]()
    {
        emit commitData(editor);
        close();
    };
    switch(static_cast<QKeyEvent *>(event)->key())
    {
    case Qt::Key_Tab:
        writeAndClose();
        emit openNext();
        return true;
    case Qt::Key_Backtab:
        writeAndClose();
        emit openPrevious();
        return true;
    case Qt::Key_Down:
        writeAndClose();
        emit openNextItem();
        return true;
    case Qt::Key_Up:
        writeAndClose();
        emit openPreviousItem();
        return true;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        writeAndClose();
        return true;
    case Qt::Key_Escape:
        close();
        return true;
    default:
        return QItemDelegate::eventFilter(obj, event);
    }
}
