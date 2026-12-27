/***********************************************************
 * Colin
 *
 * Copyright (C) 2026 Matthias Rauter (matthias@rauter.it)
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

#include "mainwindow.h"

#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QFileDialog>
#include <QInputDialog>
#include <QMenuBar>
#include <QMessageBox>
#include <QPrintDialog>
#include <QPrinter>
#include <QScreen>
#include <QSettings>
#include <QTextBlock>
#include <QTextDocument>
#include <QToolButton>
#include <memory>

#include "appearance.h"
#include "svgicons.h"
#include "calculationpaper.h"
#include "report.h"
#include "savedialog.h"
#include "sectionpainter.h"

static const QString suffix = ".colin-cs";

MainWindow::MainWindow()
{
    QSettings saved;
    unitIndex = qBound(0, saved.value("unit", 1).toInt(), int(unit::all().size()) - 1);

    setWindowIcon(svgIcons::svgIcon("colin-cs"));
    setWindowTitle("Colin-cs");
    tip = new colinToolTip(this);
    stack = new QStackedWidget(this);
    setCentralWidget(stack);

    tabs = new tabBar("Colin-cs", svgIcons::svgIcon("colin-cs"), this);
    tabs->setMovable(false);
    addToolBar(Qt::BottomToolBarArea, tabs);
    connect(tabs, &tabBar::selected, this, &MainWindow::selectTab);
    connect(tabs, &tabBar::closed, this, &MainWindow::closeTab);
    connect(tabs, &tabBar::added, this, &MainWindow::newFile);

    initActions();
    initMenu();
    initToolBar();
    connect(QApplication::clipboard(), &QClipboard::dataChanged, this, &MainWindow::actualize);

    resize(1200, 800);
    restoreGeometry(saved.value("MainWindow/geometry").toByteArray());
    newFile();
}

// ----------------------------------------------------------------- actions

QAction *MainWindow::newAction(const QString &name, const QString &icon, const QKeySequence &shortcut,
                               const std::function<void()> &run, const QString &description)
{
    QAction *a = new QAction(name, this);
    connect(a, &QAction::triggered, this, run);
    return setUp(a, icon, shortcut, description);
}

QAction *MainWindow::setUp(QAction *a, const QString &icon, const QKeySequence &shortcut, const QString &description)
{
    if(!icon.isEmpty())
        a->setIcon(svgIcons::svgIcon(icon));
    a->setShortcut(shortcut);
    a->setWhatsThis(description);
    addAction(a); // the shortcuts also have to work if the menu bar is hidden
    return a;
}

QAction *MainWindow::newSwitch(const QString &name, const QString &icon, const QKeySequence &shortcut,
                               const std::function<void()> &run, const QString &description, bool on)
{
    QAction *a = newAction(name, icon, shortcut, [] {}, description);
    a->setCheckable(true);
    a->setChecked(on);
    connect(a, &QAction::toggled, this, run);
    return a;
}

QAction *MainWindow::newTool(const QString &name, const QString &icon, const QKeySequence &shortcut,
                             const std::function<void()> &run, const QString &description)
{
    QAction *a = newAction(name, icon, shortcut, run, description);
    a->setCheckable(true);
    tools->addAction(a);
    return a;
}

/* The description is in the tooltip of the toolbar */
void MainWindow::initActions()
{
    newA = newAction(tr("new"), "", QKeySequence::New, [this]
                     { newFile(); });
    openA = newAction(tr("open"), "open", QKeySequence::Open, [this]
                      {
                          const QString path = QFileDialog::getOpenFileName(this, tr("open file"), QDir::homePath(), tr("cross sections") + " (*" + suffix + ")");
                          if(!path.isEmpty())
                              open(path); });
    saveA = newAction(tr("save"), "save", QKeySequence::Save, [this]
                      { save(false); });
    saveAsA = newAction(tr("save as"), "", QKeySequence::SaveAs, [this]
                        { save(true); });
    printA = newAction(tr("print"), "", QKeySequence::Print, [this]
                       { print(); });
#ifdef Q_OS_WASM
    printA->setVisible(false); // Qt can't print in the browser
#endif
    closeA = newAction(tr("close tab"), "", QKeySequence(tr("Ctrl+W")), [this]
                       { closeTab(pages.indexOf(page)); });
    quitA = newAction(tr("quit"), "close", QKeySequence::Quit, [this]
                      { close(); });

    undoA = setUp(undo.createUndoAction(this, tr("undo")), "undo", QKeySequence::Undo, tr("take back the last change."));
    redoA = setUp(undo.createRedoAction(this, tr("redo")), "redo", QKeySequence::Redo, tr("do it again."));

    copyA = newAction(tr("copy"), "copy", QKeySequence::Copy, [this]
                      { QApplication::clipboard()->setText(QString::fromUtf8(page->doc()->selectionToText())); }, tr("copy the selected parts into the clipboard."));
    cutA = newAction(tr("cut"), "cut_profile", QKeySequence::Cut, [this]
                     {
                         copyA->trigger();
                         page->doc()->deleteSelection(); }, tr("move the selected parts into the clipboard."));
    pasteA = newAction(tr("paste"), "paste", QKeySequence::Paste, [this]
                       {
                           moveA->trigger();
                           page->doc()->paste(QApplication::clipboard()->text().toUtf8()); }, tr("add the parts from the clipboard on the right side."));
    deleteA = newAction(tr("delete"), "", QKeySequence::Delete, [this]
                        { page->doc()->deleteSelection(); });
    selectAllA = newAction(tr("select all"), "", QKeySequence::SelectAll, [this]
                           {
                               QList<int> all;
                               for(int i = 0; i < page->doc()->current().parts.size(); i++)
                                   all.append(i);
                               page->doc()->select(all); });
    switchA = newAction(tr("area ↔ hole"), "hole", QKeySequence(tr("Ctrl+H")), [this]
                        { page->doc()->switchHoles(); });
    rotateA = newAction(tr("rotate"), "rotate", QKeySequence(tr("Ctrl+T")), [this]
                        {
                            bool ok;
                            const double degrees = QInputDialog::getDouble(this, tr("rotate"), tr("Angle in degrees, counter-clockwise:"), 90, -360, 360, 2, &ok);
                            if(ok)
                                page->doc()->rotateSelection(degrees); }, tr("turn the selected parts together about their centre."));
    editA = newAction(tr("edit in the tree"), "", QKeySequence(Qt::Key_F2), [this]
                      {
                          treeA->setChecked(true);
                          page->sideBar()->setCurrentWidget(page->tree());
                          page->tree()->editSelection(); });
    colinA = newAction(tr("copy for Colin"), "node", QKeySequence(tr("Ctrl+Shift+C")), [this]
                       { QApplication::clipboard()->setText(page->doc()->forColin()); }, tr("Copies A, Ix as I, and the height. Paste it in Colin to add the cross section to the library."));

    tools = new QActionGroup(this);
    const auto newDrawTool = [this](part::Type type, const QString &key, const QString &description)
    { drawTools.append(newTool(part::name(type), part::name(type), QKeySequence(key), [=, this]
                               { page->view()->setTool(type); }, description)); };
    newDrawTool(part::Rectangle, tr("Ctrl+R"), tr("Click on two opposite corners."));
    newDrawTool(part::Circle, tr("Ctrl+K"), tr("Click on the centre and on any point of the circle."));
    newDrawTool(part::Sector, tr("Ctrl+B"), tr("A slice of a circle: click on the centre, then on the start and the end of the arc. It runs counter-clockwise."));
    newDrawTool(part::Polygon, tr("Ctrl+G"), tr("Click on all corners. A click on the first one, a double click or Enter closes it. It is split into triangles."));
    roundA = newTool(tr("round corners"), "round", QKeySequence(tr("Ctrl+F")), [this]
                     { page->view()->setRounding(); }, tr("Click on a corner and then as far away from it as the radius, or press Enter to type the radius. Keep Ctrl pressed to choose several corners first. An inner one gets a square, or two triangles, minus a sector. From an outer one the square is subtracted and the sector is added."));
    moveA = newTool(tr("move"), "move", QKeySequence(), [this]
                    { page->view()->setTool(std::nullopt); }, tr("Drag parts, their points or the view. Keep Ctrl pressed to add a part to the selection."));
    moveA->setChecked(true);
    selectA = newTool(tr("select"), "select", QKeySequence(), [this]
                      { page->view()->setSelecting(); }, tr("Click on a part or drag a frame: to the right it selects what is completely inside, to the left all it touches. Keep Ctrl pressed to add to the selection."));

    const auto apply = [this]
    { applySwitches(); };
    holeA = newAction("", "", QKeySequence(tr("Ctrl+D")), [this]
                      {
                          drawHoles = !drawHoles;
                          applySwitches(); });
    snapA = newSwitch(tr("snap"), "magnet", QKeySequence(tr("Ctrl+U")), apply,
                      tr("The mouse snaps to the grid, to the points of the parts and to orthogonal directions."), true);
    const QSettings saved;
    treeA = newSwitch(tr("side bar"), "sidebar", QKeySequence(), apply,
                      tr("show or hide the list of all parts and the steps of the calculation."), saved.value("MainWindow/tree", true).toBool());

    const auto newSymmetry = [this](const QString &name, const QString &icon, bool section::*axis, const QString &description)
    {
        QAction *a = newAction(name, icon, QKeySequence(), [=, this]
                               {
                                   section s = page->doc()->current();
                                   s.*axis = !(s.*axis);
                                   page->doc()->change(s, name, page->doc()->selection());
                                   page->view()->zoomAll(); }, description);
        a->setCheckable(true);
        return a;
    };
    symmetricXA = newSymmetry(tr("symmetric about the x axis"), "symmetric_x", &section::symmetricX, tr("Draw only the upper half, the lower one is its mirror image."));
    symmetricYA = newSymmetry(tr("symmetric about the y axis"), "symmetric_y", &section::symmetricY, tr("Draw only the right half, the left one is its mirror image."));

    zoomAllA = newAction(tr("zoom all"), "zoom_all", QKeySequence(tr("Ctrl+E")), [this]
                         { page->view()->zoomAll(); }, tr("Shows the entire cross section."));
    zoomInA = newAction(tr("zoom in"), "zoom_in", QKeySequence::ZoomIn, [this]
                        { page->view()->zoomIn(); });
    zoomOutA = newAction(tr("zoom out"), "zoom_out", QKeySequence::ZoomOut, [this]
                         { page->view()->zoomOut(); });
    fullScreenA = newAction(tr("full screen"), "", QKeySequence(Qt::Key_F11), [this]
                            { setWindowState(windowState() ^ Qt::WindowFullScreen); });
    newAction(tr("cancel"), "", QKeySequence(Qt::Key_Escape), [this]
              {
                  if(page->view()->escape())
                      return;
                  if(moveA->isChecked())
                      page->doc()->select({});
                  else
                      moveA->trigger(); });
}

// a separator for each nullptr
static void showActions(QWidget *w, const QList<QAction *> &actions)
{
    for(QAction *a : actions)
    {
        if(!a)
        {
            a = new QAction(w);
            a->setSeparator(true);
        }
        w->addAction(a);
    }
}

void MainWindow::initMenu()
{
    showActions(menuBar()->addMenu(tr("&file")), {newA, openA, nullptr, printA, nullptr, saveA, saveAsA, nullptr, closeA, quitA});
    showActions(menuBar()->addMenu(tr("&edit")), {undoA, redoA, nullptr, copyA, cutA, pasteA, colinA, nullptr, selectAllA, nullptr,
                                                  editA, rotateA, roundA, switchA, deleteA});
    showActions(menuBar()->addMenu(tr("&view")), {zoomAllA, zoomInA, zoomOutA, nullptr, snapA, nullptr, treeA, fullScreenA});

    QMenu *settings = menuBar()->addMenu(tr("&settings"));
    showActions(settings, {symmetricXA, symmetricYA, nullptr}); // of the file, the others are for all files
    QStringList units;
    for(const unit &u : unit::all())
        units << tr("lengths in %1").arg(u.name);
    addChoices(settings, units, unitIndex, [this](int i)
               {
                   unitIndex = i;
                   for(filePage *p : pages)
                       p->setUnit(unit::all()[i]); });
    if(appearance::canSwitch())
    {
        settings->addSeparator();
        addChoices(settings, {tr("light or dark like the system"), tr("light"), tr("dark")}, // in the order of appearance::Scheme
                   appearance::instance().scheme(), [](int i)
                   { appearance::instance().setScheme(appearance::Scheme(i)); });
    }

    QMenu *aboutm = menuBar()->addMenu(tr("&about"));
    aboutm->addAction("Colin-cs", this, &MainWindow::aboutMe);
    aboutm->addAction("Qt", qApp, &QApplication::aboutQt);
}

void MainWindow::addChoices(QMenu *menu, const QStringList &names, int current, const std::function<void(int)> &choose)
{
    QActionGroup *group = new QActionGroup(menu);
    for(int i = 0; i < names.size(); i++)
    {
        QAction *a = menu->addAction(names[i], this, [=]
                                     { choose(i); });
        a->setCheckable(true);
        a->setChecked(i == current);
        group->addAction(a);
    }
}

void MainWindow::initToolBar()
{
    cToolBar *bar = new cToolBar(tr("tools"), this);
    bar->setIconSize(svgIcons::iconSize());
    bar->setMovable(false);
    showActions(bar, {treeA, nullptr});
    showActions(bar, drawTools);
    showActions(bar, {holeA, nullptr, symmetricXA, symmetricYA, nullptr, roundA, nullptr, undoA, redoA, nullptr, copyA, cutA, pasteA, nullptr, rotateA, nullptr, moveA, selectA, nullptr, zoomAllA});
    QWidget *spacer = new QWidget(bar);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    bar->addWidget(spacer);
    showActions(bar, {colinA, nullptr, snapA});
    addToolBar(bar);

    snapPanel = new toolPanel(toolPanel::Switches, this);
    snapPanel->addTool(canvas::Grid, svgIcons::svgIcon(canvas::snapIcon(canvas::Grid)), tr("grid"));
    snapPanel->addTool(canvas::Points, svgIcons::svgIcon(canvas::snapIcon(canvas::Points)), tr("points"));
    snapPanel->addTool(canvas::Orthogonal, svgIcons::svgIcon(canvas::snapIcon(canvas::Orthogonal)), tr("orthogonal"));
    snapPanel->setValue(QSettings().value("snap", canvas::Grid | canvas::Points | canvas::Orthogonal).toInt());
    connect(snapPanel, &toolPanel::valueChanged, this, &MainWindow::applySwitches);
    connect(snapA, &QAction::toggled, snapPanel, &toolPanel::setToolsEnabled);
    connect(snapPanel, &QMenu::aboutToShow, tip, &QWidget::hide);
    QToolButton *snapButton = qobject_cast<QToolButton *>(bar->widgetForAction(snapA));
    snapButton->setMenu(snapPanel);
    snapButton->setPopupMode(QToolButton::MenuButtonPopup);

    for(QAction *a : bar->actions())
    {
        const QToolButton *button = qobject_cast<QToolButton *>(bar->widgetForAction(a));
        if(!button) // separators
            continue;
        connect(a, &QAction::hovered, this, [=, this]
                {
                    // the menus have the same actions, but no tooltips
                    if(QApplication::activePopupWidget())
                        return;
                    tip->popup(a->text(), a->whatsThis(), a->icon(), a->shortcut(),
                               button->mapToGlobal(QPoint(0, button->height())),
                               button->mapTo(this, button->rect().center()).x() > width() / 2); });
    }
    connect(bar, &QToolBar::actionTriggered, tip, &QWidget::hide);
    connect(bar, &cToolBar::mouseLeft, tip, &QWidget::hide);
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
    page->sideBar()->setVisible(treeA->isChecked());
}

void MainWindow::actualize()
{
    const bool selected = !page->doc()->selection().isEmpty();
    const areaValues values = page->doc()->current().values();
    undo.setActiveStack(page->doc()->undoStack());
    for(QAction *a : {copyA, cutA, deleteA, rotateA, switchA, editA})
        a->setEnabled(selected);
    colinA->setEnabled(isPossible(values));
    printA->setEnabled(values.A > 0);
    symmetricXA->setChecked(page->doc()->current().symmetricX);
    symmetricYA->setChecked(page->doc()->current().symmetricY);
    pasteA->setEnabled(!QApplication::clipboard()->text().isEmpty());

    QList<tabBar::tab> all;
    for(filePage *p : pages)
        all.append({p->doc()->name() + (p->doc()->undoStack()->isClean() ? "" : "*"), svgIcons::svgIcon("colin-cs")});
    tabs->setTabs(all, pages.indexOf(page));
}

// -------------------------------------------------------------------- tabs

void MainWindow::newFile()
{
    filePage *p = new filePage(this);
    pages.append(p);
    stack->addWidget(p);
    p->setUnit(unit::all()[unitIndex]);
    for(QWidget *w : {static_cast<QWidget *>(p->view()), static_cast<QWidget *>(p->tree())})
        w->addActions({editA, rotateA, switchA, copyA, cutA, pasteA, deleteA});
    connect(p->view(), &canvas::editRequested, editA, &QAction::trigger);
    undo.addStack(p->doc()->undoStack());
    connect(p->doc()->undoStack(), &QUndoStack::cleanChanged, this, &MainWindow::actualize);
    connect(p->doc(), &document::changed, this, &MainWindow::actualize);
    connect(p->doc(), &document::selectionChanged, this, &MainWindow::actualize);
    showFile(p);
}

void MainWindow::showFile(filePage *p)
{
    if(page)
        page->saveLayout();
    page = p;
    page->loadLayout();
    applySwitches();
    tools->checkedAction()->trigger();
    stack->setCurrentWidget(page);
    actualize();
}

void MainWindow::selectTab(int i)
{
    showFile(pages[i]);
}

void MainWindow::closeTab(int i)
{
    filePage *closed = pages[i];
    if(!mayClose(closed))
        return;
    if(pages.size() == 1)
        newFile();
    pages.removeOne(closed);
    if(page == closed)
        showFile(pages[qMax(0, i - 1)]);
    delete closed;
    actualize();
}

// ------------------------------------------------------------------- files

void MainWindow::open(const QString &path)
{
    const QString full = QFileInfo(path).absoluteFilePath();
    for(filePage *p : pages)
        if(p->doc()->path() == full)
        {
            showFile(p);
            return;
        }
    // the empty file of the program start is replaced
    filePage *before = page;
    if(!page->doc()->path().isEmpty() || page->doc()->undoStack()->count() > 0)
        newFile();
    if(page->doc()->open(full))
    {
        showFile(page);
        page->view()->zoomAll();
        return;
    }
    if(page != before)
    {
        closeTab(pages.size() - 1);
        showFile(before);
    }
    QMessageBox::warning(this, tr("open file"), tr("The file \"%1\" can't be opened.").arg(path));
}

bool MainWindow::save(bool newName)
{
    document *doc = page->doc();
    const bool ok = saveWithDialog(this, newName ? QString() : doc->path(), doc->name(), tr("cross sections"), suffix,
                                   [doc](const QString &path)
                                   { return doc->save(path); });
    actualize();
    return ok;
}

bool MainWindow::mayClose(filePage *p)
{
    if(p->doc()->undoStack()->isClean())
        return true;
    showFile(p);
    const int answer = QMessageBox::question(this, tr("save changes?"),
                                             tr("The file \"%1\" has been modified.").arg(p->doc()->name()) + "\n" + tr("Do you want to save your changes?"),
                                             QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save);
    return answer == QMessageBox::Discard || (answer == QMessageBox::Save && save(false));
}

bool MainWindow::hasUnsavedFiles() const
{
    return std::any_of(pages.cbegin(), pages.cend(), [](filePage *p)
                       { return !p->doc()->undoStack()->isClean(); });
}

void MainWindow::closeEvent(QCloseEvent *e)
{
    for(filePage *p : pages)
        if(!mayClose(p))
        {
            e->ignore();
            return;
        }
    saveSettings();
}

void MainWindow::saveSettings() const
{
    page->saveLayout();
    QSettings saved;
    saved.setValue("unit", unitIndex);
    saved.setValue("snap", snapPanel->value());
    saved.setValue("MainWindow/geometry", saveGeometry());
    saved.setValue("MainWindow/tree", treeA->isChecked());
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
                     .arg(page->doc()->name().toHtmlEscaped())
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
