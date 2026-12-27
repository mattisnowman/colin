// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "savefile.h"

#include "filelist.h"
#include "savedialog.h"

bool saveFile(document *file, const QString &path, QWidget *parent)
{
    return saveWithDialog(parent, path, file->name(), QObject::tr("structures"), ".xcs", [file](const QString &p)
                          {
                              if(!file->save(p))
                                  return false;
                              filelist::instance().addRecentFile(p);
                              return true; });
}
