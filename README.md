# Colin

Colin calculates plane frames, beams and trusses, and shows how it is done. It is made
for students of civil engineering: draw a structure, see N, Q and M, and follow every
matrix of the calculation.

**[Open Colin in the browser](https://mattisnowman.github.io/colin/)** – free, nothing
to install, no account.

![A frame is drawn, loaded and changed, the moments follow](doc/draw.gif)

## Follow the calculation

The calculation page has all steps with the values of your structure: degrees of
freedom, stiffness of each beam, global matrix, load vectors, displacements and internal
forces. Point at a value and the drawing shows what it means.

![Pointing at the stiffness matrices highlights the beams](doc/calculation.gif)

## What it can do

- supports in any direction, hinges for N, Q and M, both also with springs
- forces, moments, line loads, temperatures, forced displacements and the weight of the
  beams
- load sets and combinations
- results after every change, also while you drag a node
- all results as tables, to paste them into a spreadsheet or a document
- a library of materials and cross sections, with IPE, HEA and HEB
- the degree of static indeterminacy, and what moves if the structure is unstable
- second-order theory, with the critical load factor

Colin uses the theory of slender beams: small displacements, elastic material, no shear
deformation. Second-order theory is one step with the normal forces of first-order theory.
It does not check a design against any standard. The tests compare
its results with exact solutions, but there is no warranty: check what you build.

## Colin-cs

The partner of Colin calculates cross sections: draw rectangles, circles, sectors and
polygons, and get the area, the center, the moments of inertia and the principal axes.
Every step is shown here, too. A cross section can be copied into the library of Colin.

**[Open Colin-cs in the browser](https://mattisnowman.github.io/colin/Colin-cs.html)** or
[read more](cs/README.md).

![Pointing at a row of the table highlights the part of the cross section](doc/cs-calculation.gif)

## Build it

Both programs also run on the desktop. They need CMake, a C++20 compiler and Qt 6.12 or later
with its add-on Canvas Painter, for example from the [installer of Qt](https://www.qt.io/download-open-source):

    cmake -S . -B ../colin-build -DCMAKE_PREFIX_PATH=~/Qt/6.12.1/gcc_64
    cmake --build ../colin-build --parallel
    ../colin-build/Colin

More about it is at the top of [CMakeLists.txt](CMakeLists.txt).

## Questions and mistakes

Something is wrong, missing or hard to understand?
[Open an issue](https://github.com/mattisnowman/colin/issues). A file of the structure
helps a lot. If you use Colin in a course, I would like to hear about it.

## History

I wrote the first version of Colin in 2011. Its sources are still in the
[old repository](https://svn.clazzes.org/svn/colin/trunk/colin/), and the history here
starts with them. In 2026 I took it up again: Colin moved to Qt 6 and into the browser,
the calculation page and Colin-cs are new. This is the original Colin, and the one that
is maintained.

It is named after Colin, the robot from *Mostly Harmless* by Douglas Adams.

## License

Copyright (C) 2011-2026 Matthias Rauter. The programs and their icons are free under the
[GPL](LICENSE), version 3 or later.
