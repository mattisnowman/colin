// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "settingspage.h"

#include <QPushButton>

#include "colorsettingswidget.h"
#include "papersettings.h"
#include "shortcutsettings.h"
#include "shortcutsettingswidget.h"

settingsPage::settingsPage(colorSettings *colors, QWidget *parent) :
    page(parent), colors(colors)
{
    setWindowTitle(tr("settings"));
    QPushButton *restoreB = new QPushButton(tr("restore settings"), this);
    connect(restoreB, &QPushButton::clicked, this, &settingsPage::restore);

    layout = new QVBoxLayout(widget());
    layout->addWidget(restoreB, 0, Qt::AlignLeft);
    layout->addStretch(1);
}

void settingsPage::showSettings()
{
    delete settings;
    settingsForm *form = new settingsForm(this);
    settings = form;
    layout->insertWidget(0, form, 0, Qt::AlignLeft); // as wide as it needs
    fill(form);
}

void settingsPage::restore()
{
    appearance::instance().setScheme(appearance::System);
    paperSettings::instance().restore();
    colors->restore();
    shortcutSettings::instance().restoreAll();
    restoreOthers();
    showSettings();
}

void settingsPage::addAppearance(settingsForm *form)
{
    appearance &a = appearance::instance();
    form->addTitle(tr("Appearance"));
    form->addList(tr("light or dark"),
                  {{tr("like the system"), appearance::System}, {tr("light"), appearance::Light}, {tr("dark"), appearance::Dark}},
                  a.scheme(), [&a](int s)
                  { a.setScheme(appearance::Scheme(s)); })
        ->setEnabled(appearance::canSwitch());
}

void settingsPage::addCalculationPage(settingsForm *form)
{
    paperSettings &pS = paperSettings::instance();
    form->addTitle(tr("Calculation page"));
    form->addList(tr("font"),
                  {{tr("like in a book"), true}, {tr("like the program"), false}},
                  pS.serif(), [&pS](int on)
                  { pS.setSerif(on); });
    QList<QPair<QString, int>> sizes;
    for(int percent : {80, 90, 100, 110, 125, 150, 200})
        sizes.append({QString("%1 %").arg(percent), percent});
    form->addList(tr("font size"), sizes, pS.textSize(), [&pS](int percent)
                  { pS.setTextSize(percent); });
    form->addList(tr("spacing"),
                  {{tr("narrow"), 4}, {tr("normal"), 8}, {tr("wide"), 14}},
                  pS.spacing(), [&pS](int s)
                  { pS.setSpacing(s); });
}

void settingsPage::addColors(settingsForm *form) const
{
    form->addTitle(tr("Colors"));
    form->addText(tr("Click on a color to change it. The light and the dark mode have their own colors."));
    form->addWide(new colorSettingsWidget(colors, form));
}

void settingsPage::addShortcuts(settingsForm *form)
{
    form->addTitle(tr("Shortcuts"));
    form->addText(tr("Click on an action and press the new keys. Esc keeps the old shortcut, Backspace removes it.\n"
                     "The context menu restores it."));
    form->addWide(new shortcutSettingsWidget(form));
}
