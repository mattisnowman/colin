# Design of Colin and Colin-cs

How the two programs look and behave, for everybody who changes something the user
sees. Values like colors and sizes are in the code, this file says where. It has the
rules the code can't tell, and what was tried and rejected. Change a rule here in the
same commit as in the program.

**Colin** (`core/`, `ui/`) calculates plane frames, **Colin-cs** (`cs/`) cross
sections. `common_ui/` has the parts of the windows that both use.

## 1. Principles

1. **For students.** They can follow the calculation like on paper. Intermediate
   results are a feature.
2. **Calm, but not sterile.** Quiet surfaces, dark ink, few colors, slightly playful
   icons. Rejected: pale blue with black outlines, and a bright color for every area.
3. **Color means something**: a direction, a kind of result, a load set, the
   selection, a mistake. It is no decoration.
4. **No setting for what can be calculated.**
5. **Everything can be drawn with the mouse**, also temperatures (the thermometer).
6. **Native first.** Real menus, combo boxes, sliders and trees of Qt instead of
   painted ones. No overlays that imitate menus, no windows that pop up.
7. **The drawing stays free.** Controls and messages are in its corners, and messages
   only while there is something to say.
8. **Light and dark are equal**, also when the mode changes while the program runs.

## 2. Two programs, one look

Who knows one program knows the other one. Windows, files, tabs, side bar, toolbar,
tree, settings, selection, snap, tooltips and messages are the same. Different is only
what comes from the thing itself: the drawing tools, load sets and results in Colin,
holes, symmetry and rounding in Colin-cs.

`common_ui/` decides how a thing looks and works, the programs only say what is in
it. But shared code is harder to read, so:

1. Share only what has behavior and has to be the same. A few lines that look alike
   are no reason.
2. Stop if the shared code needs a special case for one program.
3. A reader needs only the shared class or only the program to understand a click.

What is the same is `final` or not virtual, what a program has to say is pure virtual.

## 3. Colors

| What | Where |
| --- | --- |
| drawing of Colin | `defaultColors` in `ui/viewportsettings.cpp` |
| drawing of Colin-cs | `colors::settings()` in `cs/ui/colors.cpp`, shared colors have the same values as in Colin |
| directions | `drawing::axisColor()` |
| load sets, areas of Colin-cs | `LoadSet::standardColor()`, `colors::area()`, the same eight muted colors |
| icons | `VARIANTS` and `ACCENTS` in `icons/make_icons.py` |
| everything else | `QPalette` of the widget |

- **Directions and results are fixed**: u and N green, w and Q blue, φ and M red. In
  Colin-cs x is green and y blue. "Moment is always red": do not swap Q and M.
- **The selection is blue.** An object keeps its color and gets a halo (`haloPen()`),
  a row of the tree gets a pale background (`paleColor()`). Orange was rejected, only
  the frame that is dragged with the mouse has it.
- No pure RGB colors. Never write black or white for text and lines.
- `QPalette::Dark` can't be seen on the background of a viewport in the dark mode.
- What is made only once (pixmap, cache, HTML) is made again on `appearance::changed()`.

## 4. Icons

- **Ink** with a vertical gradient and a small shadow. No gray fills, no double lines,
  no invented details.
- **A node** is a filled disc with a ring around it. **A beam** is only the outline
  around it, a free end is a wiggle like an S.
- **The outline** has one width, is never interrupted and has no sharp corners. It
  meets the ring of a node with a round fillet, but there is none between two beams.
  Parts side by side share one outline.
- **Helper lines**, legs of supports and arrows of line loads are single lines.
  **Symbols** (arrows of loads, the profile) are filled with ink.
- **Dashed** is what is taken away or only thought of, like a hole.
- **Color is rare**: green adds, red subtracts, closes or is an error, yellow is a
  warning. A load does not have the color it has in the drawing.
- **The count can be the meaning**: two arrows are a load set, four a combination.
- **It shows what the program works with**: beams and nodes in Colin, profiles and
  points in Colin-cs (`select` and `select_profile`). Icons without an object, like
  undo, are shared.
- It shows the real thing: the magnet is a horseshoe in perspective, the hinge a ball
  bearing. Flat standard symbols (warning triangle, red circle) were rejected.
- **The window icon** is the dark icon of the program on a tile of light paper
  (`svgIcons::windowIcon()`), in both modes: the panel of the desktop can be light or
  dark. All other icons have no tile.

### Making one

Never edit an SVG or .qrc, `icons/make_icons.py` and `cs/icons/make_icons.py` write
them: for light and dark, and with heavier lines in `small/`.

1. Colin: add a function with `@icon('name')` next to similar ones, made of `beam`,
   `node`, `solid`, `stroke`, … The constants at the top are the style, keep them.
   Colin-cs: add SVG elements to `ICONS`. A name must not exist in both.
2. "Add one of these" is `<name>_plus`, the picture for `QIcon::On` is `<name>_on`.
3. Run the script. `git status` shows only the new icon and the .qrc, otherwise
   something shared has changed.
4. Use it with `svgIcons::svgIcon("name")`. Icons of tools and objects of Colin are in
   the map of `ui/colinicons.cpp`. A crossed-out frame means that the name is missing.
5. Look at it next to others at 24 px (from `small/`) and large, in light and dark:
   `inkscape icons/dark/small/beam.svg -w 24 -h 24 -o /some/folder/beam.png`. The
   author of Colin reviews new icons one by one.

## 5. Drawing

`ui/structpainter.cpp` draws structures, `cs/ui/sectionpainter.cpp` cross sections,
`common_ui/drawing` what is the same.

- Sizes are pixels on the screen and do not change with the zoom: beams 3, symbols,
  loads and diagrams 1.5, helper lines 1. Thinner lines look bad on good screens.
- Forces and moments are thick block arrows, displacements and axes thin ones.
- Text is upright on a translucent box. The number of a node has a round frame, the
  one of a beam or a part a square one.
- The deformed structure is drawn normally, the undeformed one thin and gray. Beams,
  nodes and supports move together, they are all part of *u*.
- The numbers of nodes and beams can be hidden in each viewport, by default they are
  only in the first one.
- What does not act in the active combination is faded, not hidden. All active
  combinations are treated alike, never show the values of only the first one. The
  reactions have the smallest and the biggest value, each on its own line.
- The grid stays in the background, the frame between the viewports is stronger. The
  mouse snaps to the lines that are visible.
- In Colin-cs mistakes are hatched in red, the mirrored side is gray.
- Sizes can be zero, and `QPointF / 0` asserts in a debug build. Filling large areas
  and round caps on long lines are slow, most of all in the browser.

## 6. Widgets

| You need | Use |
| --- | --- |
| a window with files, tabs, actions | `programWindow`, `filesWindow` |
| a page in a tab | `page`, `pageTitle`, `pageList`, `pageBox` |
| settings | `settingsPage`, `settingsForm` |
| a tree | `objectTree` with a `treeRow` for each row |
| a panel below a button of the toolbar | `dropDown`, `toolPanel` for tools |
| a context menu with values | `formMenu` with a `menuForm` |
| a button in the corner of a viewport | `selectorButton`, `selectorBox` |
| a tooltip at the mouse | `viewPortToolTip`, `textToolTip` for only a text |
| a warning or an error | `newsLabel` |
| symbols and values | `notebook::symbol()`, `notebook::text()` |

- **New things** go into the menu, the toolbar, the side bar or a tab. A dialog is only
  for a question that blocks or a single number.
- **Actions**: everything the user can do is an action with a name, and in the toolbar
  also with an icon and a description (`whatsThis()`). Its id is the key of the saved
  shortcut, do not rename it. `setToolTip()` has no effect.
- **Hints** with an arrow point at what is hard to find, until it was used once, but
  not in an empty drawing.
- **Escape** first cancels what is in progress, then goes back to the move tool, and
  removes the selection last.
- **Pages** are white like paper: one column that scrolls, aligned to the left, not
  cramped, with short combo boxes and rows of the same height. Settings in tabs or in
  columns were rejected. A setting of the file is not there but in the menu.
- **Tree**: one list for each kind of object, its last row adds one. It can be used
  without the mouse: Tab, the arrows, F2, Enter, Escape, Delete. Rows have no copy of
  the data.
- **Tooltips** are only as wide as their content, without reserved space.

## 7. Calculation page

- It looks like a notebook: squared paper, numbered titles, short sentences. The serif
  font is only here, it needs too much space in tooltips and labels.
- First the formula with symbols, then with numbers, then the result. Every symbol is
  explained. Brackets are only for matrices and vectors.
- It has one consistent system of units: N or kN, m and rad.
- Few colors: in a matrix only the row and the column at the mouse. Colored names
  everywhere were too much.
- The page and the drawing are linked, each shows what is chosen in the other one, with
  the same names: the row of a stiffness is a force, the column a displacement.
- Pointing at a stiffness shows the beams with only the DOF of the column moved, as a
  thin line in its color. The real deformation is hidden meanwhile, there is only one
  deformed shape.
- Readers are bachelor students: technical and short, not childish. No "books do it
  like this" without a source.
- Colin-cs has a formula for every shape and the parallel axis theorem, nothing
  numerical.

## 8. Texts

- English, in `tr()`. Actions, menus, columns, tabs and settings are lowercase
  (`zoom all`), titles on pages start with a capital letter (`Mouse wheel`).
- Descriptions are up to three short sentences with a capital letter and a period. They
  say what to do and where to click, also what can't be seen, like the second click of a
  load. No jokes, no names from the code.
- One word for one thing: *support*, *hinge*, *load set*, *combination*, *cross
  section*, *delete*, *quit*. American spelling: *color*, *center*. A quantity has a
  *value*, not a number. Objects are `#3`.
- Never write a unit into a text. Colin takes a `Unit` from `unitSettings`, its
  `text()` makes the value and the name. Colin-cs has `unit`. Read what the user typed
  with `unitSettings::toNumber()`, Qt also accepts `nan` and `inf`.

## 9. Phone and browser

Both programs also run in the browser. Nothing may only work with hover or the right
button: in Colin a long press opens the context menu. The toolbar wraps into rows.

## 10. Before you are finished

- Start both programs, in light and dark. Does the same thing look and work the same?
- A bug in a window gets a test in `tests/tst_ui.cpp` or `cs/tests/tst_cs_ui.cpp` that
  fails without the fix. What both do in the same way is one function in
  `tests/uitest.h`. The other tests say nothing about the windows.
