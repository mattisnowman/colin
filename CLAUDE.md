# Rules for working on Colin

Clean code is the priority:

1. Simple code. If shorter and simpler are in conflict, simpler wins.
2. No duplication. Before writing something, look for code that already does
   it. Do not copy a block and change it, make one function of both.
3. Less code. Prefer removing code over adding some. No options, checks or
   abstractions for cases that do not exist.

One commit per bug. The header of the message says what changed, the text below
what went wrong for the user.

Read [DESIGN.md](DESIGN.md) before changing anything the user sees: icons, colors,
widgets, drawings or texts of Colin and Colin-cs.

Read [REVIEW.md](REVIEW.md) before reviewing changes, also your own before calling
them ready.
