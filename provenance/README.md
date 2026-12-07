# Provenance: the working session of 3 to 5 December 2026

This directory is the record of one long working session between the author and a coding agent.
The session ran from 3 to 5 December 2026 across `expected`, `overload`, `free_value_or`, `typeclass` and `dotfiles`, before this workspace existed.
It was compiled on 7 December 2026 from the session's transcript, as background for whoever continues the review here.

It belongs to the review and to no library.
It lives at the top level and is never pushed back.

## What it is for

The model document and the Lean model's decision log say what was decided.
They do not say what was considered and dropped, what the agent got wrong on the way, which claims were checked and how, or what the author said that was recorded only in part.
This directory holds those, so that the same ground is not walked twice.

## Standing

The libraries' own documents win.
`overload/` and `expected/docs/own-lend-give.md` are the model, as the top-level `README.md` says, and they have moved on since this session ended.
Phase 18 of the Lean model, the `term-of-a-loan` branches and the workspace itself are all later work by other sessions, and nothing here describes them.
Where a file here disagrees with a library's document, the library's document is right and this one is out of date.

Two kinds of text are kept apart throughout.
A block quote is the author's own words, copied from the transcript with their spelling, and broken one sentence to a line.
Everything outside a block quote is the agent's summary, and where it reports the author's thinking it is the agent's reading of it.

Nothing here is a ruling.
A ruling is an entry in a decision log with a `Decided by`.

## The files

- [author-statements.md](author-statements.md) is what the author said, verbatim and dated, grouped by subject, with where each statement landed.
  Read this one first.
- [decisions-as-put.md](decisions-as-put.md) is each decision as it was put to the author, with the options that were not taken.
- [history.md](history.md) is the order the work happened in, and the map of branches, pull requests, issues and outside artifacts.
- [corrections.md](corrections.md) is what the agent got wrong and how it was caught, and the list of claims with how each was checked or that it was not.
- [working-notes.md](working-notes.md) is how the work was run: tools, commands, traps, and the habits the author asked for.
- [loose-ends.md](loose-ends.md) is what was open when the session ended.

## Names used here

Pull request and issue numbers are GitHub's, and are written with the repository, as `expected#29`.
The rule numbers `R1` to `R10` are the names `expected/docs/reference-semantics.md` gives its rules, and are used here only to point at that file.
Decisions are named by their slugs in `expected/docs/plan/reference-parity.md` and `overload/docs/decisions.md`.
