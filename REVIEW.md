# Reviewing changes of Colin

For everyone who reviews a patch or a chain of patches, human or not. The rules
for the code are in [CLAUDE.md](CLAUDE.md), the ones for everything visible in
[DESIGN.md](DESIGN.md).

Read the commits in order, one by one, and the code around them in the final
state. A reviewer only reads and reports, the author changes the code.

## What to look for

The main question is whether the first thing that worked was left standing.

1. **Correct results.** Derive formulas or check them with numbers, do not trust
   the comments. Try the edge cases: no loads, several combinations, hinges with
   and without springs, rotated supports, forced displacements, temperature,
   tension and compression, very long or very stiff beams, unstable structures.
2. **Correct program.** Undo and redo, saving and loading, several open files,
   deleting something that is selected or being edited, a calculation that still
   runs in its thread.
3. **Simple code.** For every function, parameter, member and class: what would be
   lost without it? Typical findings:
   - functions that only call another one
   - parameters that one side does not need
   - members that have to be set before a call
   - the same formula or decision in two places
   - values that are calculated again instead of read from the results
   - names that do not say what it is, comments that repeat the code or only make
     sense to those who know the earlier version
   - copies and expensive calls inside of loops
4. **Useful commits.** Each one builds, passes the tests and makes sense without
   the later ones. The message is true for its diff, and nothing in the diff
   belongs to another commit.
5. **Independent tests.** A test compares with something the program does not
   calculate the same way: a known solution, equilibrium, a finer division of the
   beams. It fails without the change. Defaults and plain decisions need no test.
6. **What the user sees.** Texts are clear and correct, icons and colors follow
   DESIGN.md, both programs behave the same.

## How to report

- Verify every finding and say how: reproduced, derived or read. Leave out what
  you cannot support.
- The most important one first, with file and line, the commit, what goes wrong
  for whom, and a short suggestion.
- Keep bugs, remarks on the code and matters of taste apart.
- Mention bugs that were there before separately.
- Say what you have checked and found right, and what you have not looked at.
