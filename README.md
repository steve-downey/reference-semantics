# reference-semantics

A temporary workspace.
It holds one pinned snapshot of the libraries that carry rebindable reference semantics, beside the Lean model that states what those semantics are, so that they can be reviewed against one set of rules and changed together.
When the review is done, each library's changes are pushed back to its own repository and this one is archived.
The first push back was on 22 December 2026, as a checkpoint; the review goes on.
The proposals proceed from their own repositories.

## What is here

Each library is a squashed `git subtree`.
The commit that imported it records the upstream commit in a `git-subtree-split` trailer.

| Prefix | Upstream | Imported at | Now at |
|---|---|---|---|
| `overload/` | steve-downey/overload, `main` | `986a22e`, on `term-of-a-loan` | `da85c06` |
| `expected/` | steve-downey/expected, `main` | `2cd3c8b`, on `term-of-a-loan-results` | `bbd5a8e` |
| `typeclass/` | steve-downey/typeclass, `rebinding-reference-pattern` | `d6e563e` | `1bd63de`, and `main` at `ebcdb0a` |
| `free_value_or/` | steve-downey/free_value_or, `main` | `024ac26` | `ed9937f` |
| `optional/` | bemanproject/optional, `main` | `a3cfc75` | `1023211` |
| `transcode/` | steve-downey/transcode, `main` | `cf32117` | `d9a29be` |

Three of the six were imported from branches that had not landed on `main`.
Two have landed since, by merge commit, and their prefixes now track `main`.
`typeclass/` still tracks its branch, which is two commits of documentation past `main`.

"Now at" is as of 22 December 2026, when the review's changes were pushed back to each library and pulled in again; [`handoff.md`](handoff.md) has the state and [`resync.md`](resync.md) the record.
For each prefix the workspace's tree is the tree of that commit; for `typeclass/` it is the tree of the branch with `main` merged in.

`overload/` is the model: own, lend, give, checked in Lean.
`expected/docs/own-lend-give.md` is the model document it checks.
Where another document here disagrees with those two, the other document is out of date until shown otherwise.

`optional/` has shipped.
It is here as the fixed point the model has to explain, not as something to change.
What the review finds against it is recorded as a thing not to repeat, or as a library issue where the wording is at fault.

## Rules of the workspace

- A commit touches one prefix, or the top level, and never both.
  A change across libraries is several commits under one merge.
  This is what lets `git subtree split` give each repository a clean branch.
- What belongs to the review and to no library lives at the top level and is never pushed back: this file, `catalogue/`, `conformance/`, `provenance/`.
  `provenance/` is the record of the working session of 3 to 5 December 2026 that came before the workspace: what the author said, the options not taken, what was checked and what was not.
  It is background, and where it disagrees with a library's document the library's document is right.
- Links inside a library keep pointing at that library's own repository on GitHub.
  They have to be right after the push back, not here.
- `typeclass/vendor/` and `free_value_or/include/beman/{optional,expected}` are vendored copies of libraries that are also at the top level.
  They stay in place so their prefixes push back unchanged.
  The workspace build points both at the top-level copies, and a difference between a nested copy and the top-level one is a finding.
  Each library pulls its copies from the Beman repositories with its own script, so a nested copy changes only when the change has reached Beman.

## Moving things in and out

```sh
# refresh a library from its upstream
git subtree pull --squash --prefix=expected https://github.com/steve-downey/expected main

# carry the workspace's changes to a library back as a branch on its history
git subtree split --prefix=expected -b expected-push-back
git push https://github.com/steve-downey/expected expected-push-back:reference-review
```

`split` needs the imported upstream commit to be present, so fetch the upstream first in a fresh clone.

## Continuous integration

There is none at the top level, on purpose.
The workflows under each prefix do not run from here, since GitHub reads only the root `.github/workflows`.
Each library is still tested by its own repository's CI once its changes are pushed back.
If a workflow is added here it is one job, started by hand or by a change under `conformance/`, on one compiler, with superseded runs cancelled.

## The review

1. **Rule catalogue**, in `catalogue/`.
   The rules are now in four documents that disagree in places: `expected/docs/own-lend-give.md`, `expected/docs/reference-semantics.md`, `typeclass/docs/rebinding-reference-pattern.md` and `typeclass/docs/coordination/reference-semantics-plan.md`.
   One list of rules, each with a slug and a standing: proved in the model, owed as a warrant, a design choice, or open.
2. **Audit matrix**, type by rule.
   The rows are `optional<T&>`, `expected<T&, E>`, `expected<T, E&>`, `unexpected<E&>`, the `free_value_or` functions and `borrowed_nullable`, the transpose instances, the fingertree and tree_algorithms handles, and the transcode views.
   A cell holds with a test, fails with a reproducer, or does not apply.
3. **Conformance suite**, in `conformance/`: the catalogue's checkable rules as one set of tests instantiated for each wrapper.
4. **Model extensions**, in `overload/`, for the rows the model cannot yet judge.
5. **Push back**, per library, and the vendored copies pulled again from what landed.
   Done for the libraries on 22 December 2026; the vendored copies wait on Beman.
