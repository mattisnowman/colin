// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "mainwindow.h"

#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include <QClipboard>
#include <QInputDialog>
#include <QMenuBar>
#include <QPrintDialog>
#include <QPrinter>
#include <QTextBlock>
#include <QTextDocument>
#include <memory>

#include "appearance.h"
#include "calculationpaper.h"
#include "report.h"
#include "sectionpainter.h"

MainWindow::MainWindow() :
    filesWindow("Colin-cs", svgIcons::svgIcon("colin-cs"), svgIcons::svgIcon("colin-cs"), tr("cross sections"), ".colin-cs", nullptr)
{
    unitIndex = qBound(0, QSettings().value("unit", 1).toInt(), int(unit::all().size()) - 1);
    setWindowIcon(svgIcons::svgIcon("colin-cs"));

    initActions();
    initMenu();
    initToolBar();
    connect(QApplication::clipboard(), &QClipboard::dataChanged, this, &MainWindow::actualize);

    resize(1200, 800);
    start();
}

// ----------------------------------------------------------------- actions

void MainWindow::initActions()
{
    newAction("print", tr("print"), "", QKeySequence::Print, &MainWindow::print);
#ifdef Q_OS_WASM
    action("print")->setVisible(false); // Qt can't print in the browser
#endif

    newAction("copy", tr("copy"), "copy", QKeySequence::Copy, [this]
              { QApplication::clipboard()->setText(QString::fromUtf8(page->doc()->selectionToText())); }, tr("copy the selected parts into the clipboard."));
    newAction("cut", tr("cut"), "cut_profile", QKeySequence::Cut, [this]
              {
                  action("copy")->trigger();
                  page->doc()->deleteSelection(); }, tr("move the selected parts into the clipboard."));
    newAction("paste", tr("paste"), "paste", QKeySequence::Paste, [this]
              {
                  action("move")->trigger();
                  page->doc()->paste(QApplication::clipboard()->text().toUtf8()); }, tr("add the parts from the clipboard on the right side."));
    newAction("delete", tr("delete"), "", QKeySequence::Delete, [this]
              { page->doc()->deleteSelection(); });
    newAction("selectall", tr("select all"), "", QKeySequence::SelectAll, [this]
              {
                  QList<int> all;
                  for(int i = 0; i < page->doc()->current().parts.size(); i++)
                      all.append(i);
                  page->doc()->select(all); });
    newAction("switchholes", tr("area ↔ hole"), "hole", QKeySequence(tr("Ctrl+H")), [this]
              { page->doc()->switchHoles(); });
    newAction("rotate", tr("rotate"), "rotate", QKeySequence(tr("Ctrl+T")), [this]
              {
                  bool ok;
                  const double degrees = QInputDialog::getDouble(this, tr("rotate"), tr("Angle in degrees, counter-clockwise:"), 90, -360, 360, 2, &ok);
                  if(ok)
                      page->doc()->rotateSelection(degrees); }, tr("turn the selected parts together about their centre."));
    newAction("copyforcolin", tr("copy for Colin"), "node", QKeySequence(tr("Ctrl+Shift+C")), [this]
              { QApplication::clipboard()->setText(page->doc()->forColin()); }, tr("Copies A, Ix as I, and the height. Paste it in Colin to add the cross section to the library."));

    tools = new QActionGroup(this);
    const auto newDrawTool = [this](part::Type type, const QString &key, const QString &description)
    { drawTools.append(newTool(part::name(type), part::name(type), part::name(type), QKeySequence(key), [=, this]
                               { page->view()->setTool(type); }, description)); };
    newDrawTool(part::Rectangle, tr("Ctrl+R"), tr("Click on two opposite corners."));
    newDrawTool(part::Circle, tr("Ctrl+K"), tr("Click on the centre and on any point of the circle."));
    newDrawTool(part::Sector, tr("Ctrl+B"), tr("A slice of a circle: click on the centre, then on the start and the end of the arc. It runs counter-clockwise."));
    newDrawTool(part::Polygon, tr("Ctrl+G"), tr("Click on all corners. A click on the first one, a double click or Enter closes it. It is split into triangles."));
    newTool("round", tr("round corners"), "round", QKeySequence(tr("Ctrl+F")), [this]
            { page->view()->setRounding(); }, tr("Click on a corner and then as far away from it as the radius, or press Enter to type the radius. Keep Ctrl pressed to choose several corners first. An inner one gets a square, or two triangles, minus a sector. From an outer one the square is subtracted and the sector is added."));
    newTool("move", tr("move"), "move", QKeySequence(), [this]
            { page->view()->setTool(std::nullopt); }, tr("Drag parts, their points or the view. Keep Ctrl pressed to add a part to the selection."))
        ->setChecked(true);
    newTool("select", tr("select"), "select", QKeySequence(), [this]
            { page->view()->setSelecting(); }, tr("Click on a part or drag a frame: to the right it selects what is completely inside, to the left all it touches. Keep Ctrl pressed to add to the selection."));

    holeA = newAction("drawholes", tr("draw holes"), "", QKeySequence(tr("Ctrl+D")), [this]
                      {
                          drawHoles = !drawHoles;
                          applySwitches(); });
    snapA = newAction("snap", tr("snap"), "magnet", QKeySequence(tr("Ctrl+U")), &MainWindow::applySwitches,
                      tr("The mouse snaps to the grid, to the points of the parts and to orthogonal directions. "
                         "Click on the arrow for more options."));
    snapA->setCheckable(true);
    snapA->setChecked(true);
    action("tree")->setWhatsThis(tr("show or hide the list of all parts and the steps of the calculation."));

    const auto newSymmetry = [this](const QString &id, const QString &name, bool section::*axis, const QString &description)
    {
        newAction(id, name, id, QKeySequence(), [=, this]
                  {
                      section s = page->doc()->current();
                      s.*axis = !(s.*axis);
                      page->doc()->change(s, name, page->doc()->selection());
                      page->view()->zoomAll(); }, description)
            ->setCheckable(true);
    };
    newSymmetry("symmetric_x", tr("symmetric about the x axis"), &section::symmetricX, tr("Draw only the upper half, the lower one is its mirror image."));
    newSymmetry("symmetric_y", tr("symmetric about the y axis"), &section::symmetricY, tr("Draw only the right half, the left one is its mirror image."));

    newAction("zoomall", tr("zoom all"), "zoom_all", QKeySequence(tr("Ctrl+E")), [this]
              { page->view()->zoomAll(); }, tr("Shows the entire cross section."));
    newAction("zoomin", tr("zoom in"), "zoom_in", QKeySequence::ZoomIn, [this]
              { page->view()->zoomIn(); });
    newAction("zoomout", tr("zoom out"), "zoom_out", QKeySequence::ZoomOut, [this]
              { page->view()->zoomOut(); });
}

// the last thing the user started, the tool, and the selection
void MainWindow::cancel()
{
    if(page->view()->escape())
        return;
    if(action("move")->isChecked())
        page->doc()->select({});
    else
        action("move")->trigger();
}

static void addChoices(QMenu *menu, const QStringList &names, int current, const auto &choose)
{
    QActionGroup *group = new QActionGroup(menu);
    for(int i = 0; i < names.size(); i++)
    {
        QAction *a = menu->addAction(names[i], menu, [=]
                                     { choose(i); });
        a->setCheckable(true);
        a->setChecked(i == current);
        group->addAction(a);
    }
}

void MainWindow::initMenu()
{
    newFileMenu({"", "print", "", "save", "saveas", "", "closetab", "quit"});
    newMenu(tr("&edit"), {"undo", "redo", "", "copy", "cut", "paste", "copyforcolin", "", "selectall", "",
                          "editintree", "rotate", "round", "switchholes", "delete", "", "symmetric_x", "symmetric_y"});
    newMenu(tr("&view"), {"zoomall", "zoomin", "zoomout", "", "snap", "", "tree", "fullscreen"});

    QMenu *settings = newMenu(tr("&settings"), {});
    QStringList units;
    for(const unit &u : unit::all())
        units << tr("lengths in %1").arg(u.name);
    addChoices(settings, units, unitIndex, [this](int i)
               {
                   unitIndex = i;
                   for(filePage *p : files)
                       p->setUnit(unit::all()[i]); });
    if(appearance::canSwitch())
    {
        settings->addSeparator();
        addChoices(settings, {tr("light or dark like the system"), tr("light"), tr("dark")}, // in the order of appearance::Scheme
                   appearance::instance().scheme(), [](int i)
                   { appearance::instance().setScheme(appearance::Scheme(i)); });
    }

    QMenu *aboutm = newMenu(tr("&about"), {});
    aboutm->addAction("Colin-cs", this, &MainWindow::aboutMe);
    aboutm->addAction("Qt", qApp, &QApplication::aboutQt);
}

void MainWindow::initToolBar()
{
    newToolBar("drawbar", tr("draw"), {"tree", "", "rectangle", "circle", "sector", "polygon", "drawholes", "", "symmetric_x", "symmetric_y", "", "round", "rotate", ""});
    newToolBar("undobar", tr("undo"), {"undo", "redo", ""});
    newToolBar("clipboardbar", tr("clipboard"), {"copy", "cut", "paste", ""});
    newToolBar("viewbar", tr("view"), {"move", "select", "", "zoomall"});
    newToolBar("snapbar", tr("snap"), {"copyforcolin", "", "snap"});
    moveToTheRight("copyforcolin");

    snapPanel = new toolPanel(toolPanel::Switches, this);
    snapPanel->addTool(canvas::Grid, svgIcons::svgIcon(canvas::snapIcon(canvas::Grid)), tr("grid"));
    snapPanel->addTool(canvas::Points, svgIcons::svgIcon(canvas::snapIcon(canvas::Points)), tr("points"));
    snapPanel->addTool(canvas::Orthogonal, svgIcons::svgIcon(canvas::snapIcon(canvas::Orthogonal)), tr("orthogonal"));
    snapPanel->setValue(QSettings().value("snap", canvas::Grid | canvas::Points | canvas::Orthogonal).toInt());
    snapPanel->addSlider(tr("range"), "px", 10, 50, QSettings().value("catchRange", 15).toInt());
    addPanel("snap", snapPanel, QToolButton::MenuButtonPopup);
    connect(snapPanel, &toolPanel::valueChanged, this, &MainWindow::applySwitches);
    connect(snapPanel, &toolPanel::sliderChanged, this, &MainWindow::applySwitches);
    connect(snapA, &QAction::toggled, snapPanel, &toolPanel::setToolsEnabled);
}

void MainWindow::holdShift(bool on)
{
    if(on == shiftHeld)
        return;
    shiftHeld = on;
    applySwitches();
}

void MainWindow::keyPressEvent(QKeyEvent *e)
{
    if(e->key() == Qt::Key_Shift)
        holdShift(true);
    else if(e->key() == Qt::Key_Escape && showsFile())
        cancel();
    QMainWindow::keyPressEvent(e);
}

void MainWindow::keyReleaseEvent(QKeyEvent *e)
{
    if(e->key() == Qt::Key_Shift)
        holdShift(false);
    QMainWindow::keyReleaseEvent(e);
}

// another window gets the release of the key
void MainWindow::changeEvent(QEvent *e)
{
    if(e->type() == QEvent::ActivationChange)
        holdShift(false);
    QMainWindow::changeEvent(e);
}

void MainWindow::applySwitches()
{
    const bool hole = drawHoles != (shiftHeld && drawTools.contains(tools->checkedAction()));
    holeA->setIcon(svgIcons::svgIcon(hole ? "subtract" : "add"));
    holeA->setText(hole ? tr("draw holes") : tr("draw areas"));
    holeA->setWhatsThis(hole ? tr("What you draw is subtracted. Click to draw areas again, or keep Shift pressed.")
                             : tr("What you draw is added. Click to draw holes instead, or keep Shift pressed."));
    page->view()->setHole(hole);
    page->view()->setSnap(snapA->isChecked() ? snapPanel->value() : 0);
    page->view()->setCatchRange(snapPanel->sliderValue());
}

void MainWindow::actualize()
{
    if(!showsFile())
        return;
    const section &current = page->doc()->current();
    const areaValues values = current.values();
    for(const char *id : {"copy", "cut", "delete", "rotate", "switchholes", "editintree"})
        action(id)->setEnabled(!page->doc()->selection().isEmpty());
    action("copyforcolin")->setEnabled(isPossible(values));
    action("print")->setEnabled(values.A > 0);
    action("symmetric_x")->setChecked(current.symmetricX);
    action("symmetric_y")->setChecked(current.symmetricY);
    action("paste")->setEnabled(!QApplication::clipboard()->text().isEmpty());
}

// ------------------------------------------------------------------- files

void MainWindow::prepare(filePage *file)
{
    file->setUnit(unit::all()[unitIndex]);
    for(QWidget *w : {static_cast<QWidget *>(file->view()), static_cast<QWidget *>(file->tree())})
        showActions(w, {"editintree", "rotate", "switchholes", "copy", "cut", "paste", "delete"});
    connect(file->view(), &canvas::editRequested, action("editintree"), &QAction::trigger);
    connect(file->doc(), &document::changed, this, &MainWindow::actualize);
    connect(file->doc(), &document::selectionChanged, this, &MainWindow::actualize);
}

void MainWindow::showsOther()
{
    if(!showsFile())
        return;
    applySwitches();
    tools->checkedAction()->trigger();
    actualize();
}

void MainWindow::opened()
{
    page->view()->zoomAll();
}

void MainWindow::saveSettings() const
{
    filesWindow::saveSettings();
    QSettings saved;
    saved.setValue("unit", unitIndex);
    saved.setValue("snap", snapPanel->value());
    saved.setValue("catchRange", snapPanel->sliderValue());
}

void MainWindow::print()
{
    QPrinter printer(QPrinter::HighResolution);
    QPrintDialog dialog(&printer, this);
    if(dialog.exec() == QDialog::Accepted)
        printTo(&printer);
}

// A heading at the end of a page goes to the next one, to its text. The pages are the ones of QTextDocument::print()
static void keepHeadings(QTextDocument *text, QPrinter *printer)
{
    const std::unique_ptr<QTextDocument> printed(text->clone());
    printed->documentLayout()->setPaintDevice(printer);
    QTextFrameFormat format = printed->rootFrame()->frameFormat();
    format.setMargin(int(2 / 2.54 * QGuiApplication::primaryScreen()->logicalDotsPerInchX())); // 2 cm
    printed->rootFrame()->setFrameFormat(format);
    printed->setPageSize(QSizeF(printer->width(), printer->height()));
    const auto pageOf = [&](const QTextBlock &b) // a line that does not fit moves to the next page, its block does not
    {
        printed->pageCount(); // finishes the layout
        return int((printed->documentLayout()->blockBoundingRect(b).top() + b.layout()->lineAt(0).y()) / printer->height());
    };
    for(QTextBlock b = printed->begin(); b.next().isValid(); b = b.next())
        if(b.blockFormat().headingLevel() > 0 && pageOf(b) != pageOf(b.next()))
        {
            QTextBlockFormat onNextPage;
            onNextPage.setPageBreakPolicy(QTextFormat::PageBreak_AlwaysBefore);
            QTextCursor(b).mergeBlockFormat(onNextPage);
            QTextCursor(text->findBlockByNumber(b.blockNumber())).mergeBlockFormat(onNextPage);
        }
}

void MainWindow::printTo(QPrinter *printer)
{
    const section &s = page->doc()->current();
    const unit &u = unit::all()[unitIndex];
    const int scale = 3; // more pixels than on the screen
    const QSize size(640, 360);
    QImage picture(size * scale, QImage::Format_RGB32);
    picture.fill(Qt::white);
    QPainter p(&picture);
    p.scale(scale, scale);
    colors onPaper = colors::light();
    onPaper.background = Qt::white;
    drawSection(&p, fit(s.extent(), size), s, onPaper, {}, true);
    drawResults(&p, size, s, u, onPaper);
    p.end();

    QTextDocument text;
    text.setDefaultFont(calculationPaper::font(9));
    text.setDefaultStyleSheet(calculationPaper::styleSheet(onPaper, text.defaultFont()));
    calculationPaper::addSketches(&text, s, onPaper);
    text.addResource(QTextDocument::ImageResource, QUrl("section"), picture);
    text.setHtml(QString("<h2>%1</h2><p><img src=\"section\" width=\"%2\" height=\"%3\"></p>")
                     .arg(QFileInfo(page->doc()->name()).completeBaseName().toHtmlEscaped())
                     .arg(size.width())
                     .arg(size.height()) +
                 report(s, u, ""));
    keepHeadings(&text, printer);
    text.print(printer);
}

void MainWindow::aboutMe()
{
    QMessageBox::about(this, tr("about Colin-cs"),
                       tr("Colin-cs calculates cross sections the way it is done on paper.\n\n"
                          "Partner of Colin.\n\n"
                          "Copyright (C) 2026 Matthias Rauter (matthias@rauter.it)\n\n"
                          "This program is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License "
                          "as published by the Free Software Foundation; either version 3 of the License, or (at your option) any later version.\n\n"
                          "This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty "
                          "of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See http://www.gnu.org/licenses/.\n\n"
                          "The icons are licensed under a Creative Commons Attribution-Noncommercial-Share Alike 3.0 License."));
}
