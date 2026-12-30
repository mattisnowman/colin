# Rules for working on Colin

Clean code is the priority:

1. Simple code. Simpler wins over shorter.
2. No duplication. Look for code that already does it, and make one function of
   both instead of a changed copy.
3. Less code. No options, checks or abstractions for cases that do not exist.

One commit per bug. The header says what changed, the text below what went wrong
for the user.

Read [DESIGN.md](DESIGN.md) before changing anything the user sees, and
[REVIEW.md](REVIEW.md) before reviewing changes or calling your own ready.
