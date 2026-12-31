# Design of Colin and Colin-cs

What the code can't tell about the look and behavior of the two programs, and what was
tried and rejected. Change a rule here in the same commit as in the program.

**Colin** calculates plane frames, **Colin-cs** (`cs/`) cross sections. Each has its
calculation in `core/` and everything that is seen in `app/`. `common/` has the parts
that both use.

## Principles

1. **For students.** They can follow the calculation like on paper, intermediate
   results are a feature.
2. **Calm, but not sterile.** Quiet surfaces, dark ink, slightly playful icons.
   Rejected: pale blue with black outlines, a bright color for every area.
3. **Color means something**, it is no decoration.
4. **No setting for what can be calculated.**
5. **Everything can be drawn with the mouse**, also temperatures (the thermometer).
6. **Standard controls first.** Those of Qt Quick in the Fusion style instead of own
   ones, no overlays that imitate menus, no windows that pop up.
7. **The drawing stays free.** Controls and messages are in its corners, messages only
   while there is something to say.
8. **Light and dark are equal**, also when the mode changes while the program runs.

## Two programs, one look

Only what comes from the thing itself is different: drawing tools, load sets and results
in Colin, holes, symmetry and rounding in Colin-cs. `common/` decides how a thing
looks and works (`final` or not virtual), the programs only say what is in it (pure
virtual). But shared code is harder to read:

- Share only what has behavior and has to be the same, not a few lines that look alike.
- Stop if the shared code needs a special case for one program.
- To understand a click, the shared class or the program alone must be enough.

## Colors

Defined in `defaultColors` (`app/viewportsettings.cpp`), `cs/app/colors.cpp` (shared colors
have the same values), `drawing::axisColor()`, `LoadSet::standardColor()` and
`icons/make_icons.py`. Everything else takes the `QPalette` of the widget.

- u and N are green, w and Q blue, φ and M red, in Colin-cs x green and y blue. Do not
  swap Q and M.
- The selection is blue: a halo (`halo()`) around an object that keeps its color, a
  pale background (`paleColor()`) in the tree. Orange was rejected, only the frame
  dragged with the mouse has it.
- No pure RGB colors, no fixed black or white for text and lines.
- `QPalette::Dark` can't be seen on a viewport in the dark mode.
- Pixmaps, caches and HTML are made again on `appearance::changed()`.

## Icons

The start of `icons/make_icons.py` describes how nodes, beams and outlines are drawn.
Its constants are the style, keep them.

- No gray fills, no double lines, no invented details, no fillet between two beams.
- Dashed is what is taken away or only thought of, like a hole.
- Color is rare: green adds, red subtracts, closes or is an error, yellow warns. A load
  does not have the color it has in the drawing.
- The count can be the meaning: two arrows are a load set, four a combination.
- Show the real thing the program works with: beams and nodes in Colin, profiles and
  points in Colin-cs, a horseshoe magnet in perspective, a ball bearing as hinge. Flat
  standard symbols (warning triangle, red circle) were rejected.
- Only the window icon has a tile of light paper, in both modes, because the panel of the
  desktop can be light or dark.

Never edit an SVG or .qrc, `icons/make_icons.py` and `cs/icons/make_icons.py` write them:

1. Colin: add a function with `@icon('name')` next to similar ones. Colin-cs: add SVG
   elements to `ICONS`. A name must not exist in both. `<name>_plus` is "add one of
   these", `<name>_on` the picture for `QIcon::On`.
2. Run the script. If `git status` shows more than the new icon and the .qrc, something
   shared has changed.
3. C++ and QML only use its name, for tools and objects of Colin from the map in
   `app/colinicons.cpp`. A crossed-out frame means that the name is missing there.
4. Look at it next to others, large and at 24 px, in light and dark:
   `inkscape icons/dark/small/beam.svg -w 24 -h 24 -o /some/folder/beam.png`. The author
   of Colin reviews new icons one by one.

## Drawing

What a drawing shows and what the mouse does in it is a `drawingView` in C++: `structureView`
in Colin, `sectionView` in Colin-cs. It knows the file, but not the window. QML shows it:
`Drawing` paints it and sends the mouse, everything else binds to its properties. Buttons
and panels are beside the `Drawing`, not inside, so that it does not get their mouse.

`shapes()` are all lines, areas and texts in pixels, from the bottom to the top, made again
for every picture:
`app/drawnstructure` with a `drawn...` file for each kind of object, `cs/app/drawnsection`,
and for both `common/shapes`. They have to be complete: they are painted in another thread,
which must not read the file or the settings. The grid, the marks at the mouse and small
fixed pictures are QML, in `common/drawing` and `app/drawing`.

- Every path is a call of the graphics card, also the smallest one. Layers in which nothing
  covers something else are merged, see `joined()`.
- What is outside of the viewport is not painted, and no label whose middle is below
  another one.
- Sizes are pixels on the screen, independent of the zoom: beams 3, symbols, loads and
  diagrams 1.5, helper lines 1. Thinner lines look bad on good screens.
- Forces and moments are thick block arrows, displacements and axes thin ones.
- Text is upright on a translucent box. Numbers of nodes have a round frame, those of
  beams and parts a square one, by default only in the first viewport.
- The deformed structure is drawn normally, with its nodes and supports, the undeformed
  one thin and gray.
- What does not act in the active combination is faded, not hidden. Never show the values
  of only the first active combination: reactions have the smallest and biggest value,
  each on its own line.
- The mouse on a line of N, Q or M highlights its combination in all viewports: the other
  diagrams get pale and lose their values, their deformed shapes get gray. The tooltip
  shows the cut beam with this combination only. With one active combination there is
  only the tooltip.
- The grid stays in the background, the frame between the viewports is stronger. The
  mouse snaps to the lines that are visible.
- In Colin-cs mistakes are hatched in red, the mirrored side is gray.
- Sizes can be zero, and `QPointF / 0` asserts in a debug build.
- Do not cut areas with `QPainterPath::intersected()` or `subtracted()`, they sometimes
  lose all of it. `visiblePieces()` finds what is seen of a cross section.

## Controls

| You need | Use |
| --- | --- |
| a window with files, tabs, actions | `ProgramWindow` with a `program` |
| a page in a tab | `ProgramPage` with `PageTitle` and `PageList`, `PaperPage` for a calculation |
| a row of the settings page | `SettingRow` |
| a tree | `ObjectTree` with an `objectModel` |
| a panel below a button of the toolbar | `DropDown`, `ToolPanel` with a `ToolPanel.Choice` for each entry |
| something the user can do | `ProgramAction` in `ColinActions.qml`, `CsActions.qml`, or `ProgramActions.qml` for both |
| an entry of a menu | `ActionItem`, `PictureItem` without an action |
| a button of the toolbar | `ToolBarButton` in a `ToolBarGroup` |
| a context menu with values | `ObjectMenu` with a `Form`, bound to a `StructureObject` |
| a button with a picture | `PictureButton`, `Icon` for the picture alone |
| a tooltip at the mouse | `MouseTip`, `ObjectTip` for what is found there |
| a warning or an error | `NewsPanel` |
| a question for a name or a number | `QuestionDialog`, `NumberDialog` |
| a drawing | a `drawingView` with a `shapeList`, shown by `Drawing` between `DrawingBackground` and `MouseMarks` |
| symbols and values | `notebook::symbol()`, `notebook::text()` |

- C++ is what a file is and what can be done with it, QML is all the user touches: actions,
  menus, toolbars, dialogs. QML binds to properties of C++ and calls its functions. C++
  never gets an item of QML. Signals are only for what happens once, for example where a
  menu was asked for.
- New things go into the menu, the toolbar, the side bar or a tab. A dialog is only for a
  question that blocks or a single number.
- Everything the user can do is an action with a name, in the toolbar also with an icon
  and a `description` for the tooltip. Its `name` is the key of the saved
  shortcut, do not rename it.
- Hints with an arrow point at what is hard to find, until it was used once, but not in
  an empty drawing.
- Escape first cancels what is in progress, then goes back to the move tool, and removes
  the selection last.
- Pages are white like paper: one scrolling column, aligned to the left, not cramped,
  short combo boxes, rows of the same height. Settings in tabs or columns were rejected.
  Settings of the file are in the menu instead.
- Trees have one list for each kind of object, its last row adds one. They work without
  the mouse: Tab, arrows, F2, Enter, Escape, Delete. Rows have no copy of the data.
- Tooltips are only as wide as their content, without reserved space.

## Calculation page

- It looks like a notebook: squared paper, numbered titles, short sentences. The serif
  font is only here, it needs too much space elsewhere.
- First the formula with symbols, then with numbers, then the result, in N or kN, m and
  rad. Every symbol is explained. Brackets are only for matrices and vectors.
- Few colors: in a matrix only the row and the column at the mouse. Colored names
  everywhere were too much.
- The page and the drawing show what is chosen in the other one, with the same names: the
  row of a stiffness is a force, the column a displacement.
- Pointing at a stiffness shows the beams with only the DOF of the column moved, as a thin
  line in its color, instead of the real deformation. There is only one deformed shape.
- Readers are bachelor students: technical and short, not childish. No "books do it like
  this" without a source.
- Colin-cs has a formula for every shape and the parallel axis theorem, nothing numerical.

## Texts

- English, in `tr()`. Actions, menus, columns, tabs and settings are lowercase
  (`zoom all`), titles on pages start with a capital letter (`Mouse wheel`).
- Descriptions are up to three short sentences with a capital letter and a period: what to
  do and where to click, also what can't be seen, like the second click of a load. No
  jokes, no names from the code.
- One word for one thing: *support*, *hinge*, *load set*, *combination*, *cross section*,
  *delete*, *quit*. American spelling. A quantity has a *value*, not a number. Objects
  are `#3`.
- Never write a unit into a text: Colin has `Unit` from `unitSettings`, Colin-cs `unit`.
  Read input with `unitSettings::toNumber()`, Qt also accepts `nan` and `inf`.

## Before you are finished

- Start both programs, in light and dark. Does the same thing look and work the same?
- They also run in the browser and on the phone: nothing may only work with hover or the
  right button. In Colin a long press opens the context menu, the toolbar wraps into rows.
- A bug in a window gets a test in `tests/tst_ui.cpp` or `cs/tests/tst_cs_ui.cpp` that
  fails without the fix, for both programs as one function in `tests/uitest.h`. The other
  tests say nothing about the windows.
