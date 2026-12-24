# Resync plan

Written 21 December 2026; its questions were settled by the author the same day.
It covers bringing this workspace, the six upstream repositories and their mirrors back into agreement after a fortnight of work on both sides.
It belongs to the top level and is never pushed back.

Stages and questions are named by slug, and a reference to one is a link to it.
The order of the stages is a list, so that it can change without a name changing.

## Where things stand

Measured on 21 December 2026, against GitHub, `mimir` and `ceridwen`, all reachable.

### The workspace

- `main` is at `39b7351`, 34 commits ahead of `main` on all three remotes, which are at `551348f`.
  The 34 are six merges made here on 18 December and one commit of 20 December.
- Seven merged branches are still present: `conformance-suite`, `expected-reference-fixes`, `free-value-or-fixes`, `hazard-cases`, `rule-catalogue`, `transcode-fixes`, `typeclass-fixes`.
  `free-value-or-fixes`, `typeclass-fixes` and `transcode-fixes` are on GitHub and on neither mirror.
  `rule-catalog` is local only and fully merged.
- Four branches hold work `main` lacks:

  | Branch | Commits | Where | What |
  |---|---|---|---|
  | `variant-theory` | 1 | all three remotes | `variant-lending` worked through; also merged into `lending-declaration-wording` after that branch had landed |
  | `lwg-optional-rvalue-reference-result` | 1 | all three remotes | a draft LWG issue |
  | `resource-holding` | 2 | this machine only | an open catalogue entry, and one commit under `overload/` |
  | `claude/determined-lovelace-bjik3f` | 1 | GitHub only | catalogue: uses that look safe, with their runs, 15 December |

### The libraries

"Workspace" counts files changed here since the import; "upstream" counts files changed on the upstream branch since the same commit.

| Prefix | Imported at | Upstream now | Workspace | Upstream | Trial merge |
|---|---|---|---|---|---|
| `transcode/` | `cf32117` | `main` unchanged | 24 | 0 | clean |
| `overload/` | `986a22e` | `term-of-a-loan` unchanged; `main` still lacks its 14 commits | 6 | 0 | clean |
| `optional/` | `a3cfc75` | bemanproject `main` at `1023211`, workflow changes only | 0 | 9 | clean |
| `free_value_or/` | `024ac26` | `main` at `f1fc59b`, pull requests 18 and 19 | 8 | 12 | 3 files conflict |
| `typeclass/` | `d6e563e` | `main` at `33c5157`, pull requests 61 and 63 to 66 | 22 | 24 | 5 files conflict |
| `expected/` | `2cd3c8b` | `main` at `883e48c`, pull request 39 | 18 | 19 | 7 files conflict |

In the three that conflict, the same rulings were implemented twice, once on each side.

- `free_value_or`: upstream's pull requests 18 and 19 of 12 December, and the workspace's `c3767ff` of 13 December.
- `typeclass`: upstream's pull requests 63 to 66, and the workspace's `2e1866d`, are the same four lifetime fixes.
  The workspace's `9e41e8c` has no upstream counterpart.
  The workspace changed `error_set.hpp` without regenerating the wording; upstream regenerated it.
- `expected`: upstream's `dc03860` of 12 December, and the workspace's `3e81920` and `46ab9ce` of 12 and 13 December.
  They differ in behaviour in 28 of the 360 cells of the table run on 21 December: upstream accepts 22 calls the rulings refuse, and refuses 6 the workspace accepts.
  Upstream also changed the paper, the generated wording and R3's text; the workspace changed none of those.

The upstream fixes of 12 December predate the rulings of 13 December on the error side and on pointers, and predate the conformance suite.

### Two hazards

- **The `typeclass` import commit is no longer on GitHub's branches.**
  `rebinding-reference-pattern` was rebased onto `main` on 17 December and force-pushed, so `d6e563e` became `1bd63de`.
  `d6e563e` is still on `mimir` and `ceridwen`, and GitHub still serves it by hash, for now.
  `git subtree split` needs it; a split was tried with it present and gives two ordinary commits on top of it.
- **The library mirrors are behind GitHub.**
  The pushes of 17 and 18 December went to GitHub only.
  `typeclass` on `mimir` and `ceridwen`: `main` is 54 commits behind, `rebinding-reference-pattern` is the old commit, and five branches deleted on GitHub are still there.
  `expected` on both: `main` is 3 commits behind.
  `overload`, `free_value_or` and `transcode` were not checked.

## The round trip

One procedure serves every library that has changes on both sides.

1. Branch `<library>-resync` from the workspace's `main`.
2. `git subtree pull --squash --prefix=<library> <upstream> main`, and resolve.
   The commit touches that prefix and nothing else.
3. Check: the library's own tests, `conformance/run.sh` with both compilers, and `catalogue/probes/run.sh`.
4. Merge to the workspace's `main` with a merge commit.
5. `git subtree split --prefix=<library>`, push the result to the library as `reference-review`, and open a pull request to its `main`.
   When its CI is green, land it by merge commit ([pull-request-merging](#pull-request-merging)).
6. `git subtree pull --squash` again.
   The round trip has closed when this changes no file.

The conflicts are resolved once, at step 2, by the rule in [conflict-authority](#conflict-authority).
A split taken after a conflicted pull has not been tried; [free-value-or-reconcile](#free-value-or-reconcile) is the first, and is the smallest on purpose.
If the split does not give a branch that merges cleanly into the library's `main`, the fallback is to rebase the split branch onto that `main` before it is published, and to check that its tree is the workspace's prefix.

## Stages

In order:

1. [mirror-workspace](#mirror-workspace)
2. [pin-import-bases](#pin-import-bases)
3. [unlanded-branches](#unlanded-branches)
4. [transcode-push-back](#transcode-push-back)
5. [overload-push-back](#overload-push-back)
6. [free-value-or-reconcile](#free-value-or-reconcile)
7. [typeclass-reconcile](#typeclass-reconcile)
8. [expected-reconcile](#expected-reconcile)
9. [optional-refresh](#optional-refresh)
10. [vendored-copies](#vendored-copies)
11. [library-mirrors](#library-mirrors)
12. [records](#records)

### mirror-workspace

Push `main` to GitHub, `mimir` and `ceridwen`.
Nothing else here depends on a remote until this is done, and 34 commits exist on one machine.
Allowed by [workspace-main-publication](#workspace-main-publication).

**Done when.** `main` is the same commit on all three.

### pin-import-bases

Give `d6e563e` a name in `steve-downey/typeclass` that a rebase cannot remove, before anything collects it.
`typeclass` already has `archive/cited-commits` for this purpose.
Confirm that the other five import commits are reachable from a branch upstream; on 21 December they were.

**Done when.** A fresh clone of each upstream contains its import commit.

### unlanded-branches

By [unlanded-branch-fate](#unlanded-branch-fate), `variant-theory`, `resource-holding` and `claude/determined-lovelace-bjik3f` land on `main`, each by merge commit, and `lwg-optional-rvalue-reference-result` stays a branch.
`resource-holding` is pushed to the three remotes first, and `claude/determined-lovelace-bjik3f` to the two mirrors.
The merged branches are deleted, here and on the remotes.

**Done when.** Every branch on any remote is either `main` or named in the handoff as unlanded.

### transcode-push-back

No round trip is needed: upstream has not moved.
Split, push `reference-review`, pull request, merge commit, then pull back and expect no change.
The split was tried on 21 December and gives two commits on `cf32117` whose tree is the workspace's prefix.

### overload-push-back

The same, onto `term-of-a-loan`, with the workspace's one commit, and `resource-holding`'s if it landed in [unlanded-branches](#unlanded-branches).
`term-of-a-loan` then lands on `overload`'s `main` by pull request, by [overload-landing](#overload-landing).

### free-value-or-reconcile

The round trip, as the pilot.
Three files conflict: `value_or.hpp`, the tests' `CMakeLists.txt`, and `or_construct_rvalue_view_fail.test.cpp`, which both sides added.
Upstream also changed the paper.

### typeclass-reconcile

The round trip.
For the four fixes both sides made, take upstream's, which have been through CI on every compiler, and keep any workspace test that upstream lacks.
Then `9e41e8c` on top.
Run `make wording` and `make wording-verify` after the merge, since `error_set.hpp` is an input.
The workspace tracks `rebinding-reference-pattern`, which is two commits of documentation past `main`, so the split does not land on `main` as it is.
The review branch is the split's commits cherry-picked onto `main`, and the pull back is of the branch once it holds the new `main`.

### expected-reconcile

The round trip, and the largest.
Seven files conflict: the header, four generated wording files, the tests' `CMakeLists.txt`, and `expected_review_corrections.test.cpp`.
The header is resolved to the workspace's traits and checks.
Upstream's paper, R3 text and negative tests are kept and brought up to that behaviour, and the wording is regenerated, not merged.
R3's text gains `or_else`, which neither copy lists.
The table of 21 December is rerun afterwards, and should show the reconciled header agreeing with the rulings in every cell.
By [expected-open-cases](#expected-open-cases) this does not wait on the four cases the review raised; they are entered in the catalogue as open.

### optional-refresh

`git subtree pull --squash --prefix=optional` from bemanproject's `main`.
Nine workflow files; nothing is pushed back.

### vendored-copies

In `typeclass` and in `free_value_or`, pull the vendored `expected` and `optional` again from what landed in [expected-reconcile](#expected-reconcile) and [optional-refresh](#optional-refresh).
`typeclass/vendor/expected` differs from `expected/` in 100 files today, and `typeclass/vendor/optional` from `optional/` in 2.
Each is a pull request in its own repository, then a pull here.

**Done when.** No nested copy differs from the top-level one.

**Not done, 22 December 2026.**
The stage rests on a premise that is wrong.
The nested copies are pulled by each library's own script (`typeclass/scripts/vendor.sh`, `free_value_or/scripts/vendor-pull.sh`) from `bemanproject/optional` and `bemanproject/expected`, not from the top-level copies' upstreams.
`steve-downey/expected`'s `main` is 96 commits ahead of `bemanproject/expected`'s and two behind, so the review cannot reach a vendored `expected` until that goes to Beman, which is the author's to decide.
`free_value_or` also carries patches on its vendored `optional`, so its copy was never going to equal the top-level one; a trial pull of it conflicts in two places over the spacing of a `requires` clause, and moves a `vendor-base` tag that is published.
What a pull of `optional` alone would bring is workflow files in `typeclass` and eight lines in `free_value_or`, none of it from the review, so it was left for the same decision.

**Decided, 23 December 2026, by the author.**
Pull requests go to the `steve-downey` forks, and nothing goes to the Beman repositories yet: "I'm not ready to publish, yet."
The stage stays not done until the author publishes; the nested copies are not pulled from anywhere else in the meantime.

### library-mirrors

For each of the five `steve-downey` libraries, push `main` and every live branch to `mimir` and `ceridwen`, and delete there what was deleted on GitHub.
`typeclass`'s `reintegrate` branch is on the mirrors and not on GitHub; it is left alone until the author says what it is.

**Done when.** Each library's `main` is the same commit on every remote it has.

### records

- `handoff.md` rewritten: it is dated 10 December and its "Unlanded work" section is now wrong for every library.
- The README's table of imports, with the new commits.
- This file deleted, or kept as the log of what was done.

## When it is done

- For each prefix, the workspace's tree is the tree of the upstream branch it tracks.
- `conformance/run.sh` passes with both compilers.
- `main` is one commit on all three workspace remotes, and each library's `main` is one commit on all of its remotes.
- Every branch that is not `main` is named in the handoff.

## Questions

Each was put to the author on 21 December 2026, with the recommendation recorded here.

### workspace-main-publication

**Question.** May the workspace's `main` be pushed as it stands?
**Status.** SETTLED, 21 December 2026.
**Decision.** Yes, to GitHub, `mimir` and `ceridwen`.
**Decided by.** The author.
**Why.** The six branches it merged are already public on GitHub, so the push publishes the merges and the commit of 20 December and nothing else.

### conflict-authority

**Question.** Where both sides changed the same code, which wins?
**Status.** SETTLED, 21 December 2026.
**Decision.** Behaviour follows the workspace wherever the catalogue has a ruling.
What only upstream has is kept: papers, wording, R3's text, tests, and the names of files already published.
For the four `typeclass` fixes, which are the same on both sides, upstream's text is taken.
**Decided by.** The author, taking the recommendation.
**Why.** The workspace's fixes were written after the rulings of 13 December and against the conformance suite; upstream's predate both.

### push-back-form

**Question.** Does a library's changes go back as one pull request, as several, or straight to a branch?
This was item 2 of the handoff's "What waits on the author".
**Status.** SETTLED, 21 December 2026.
**Decision.** One pull request per library, from the split branch, landed by merge commit.
**Decided by.** The author, taking the recommendation.
**Why.** The split keeps the workspace's commits as they are, so the library's history still shows each thought.

### pull-request-merging

**Question.** Who merges a library's pull request once its checks pass?
**Status.** SETTLED, 21 December 2026.
**Decision.** The agent merges it, by merge commit, when every check is green, and goes on to the next stage.
A failing check stops the chain until it is fixed.
**Decided by.** The author.

### unlanded-branch-fate

**Question.** Which of `variant-theory`, `lwg-optional-rvalue-reference-result`, `resource-holding` and `claude/determined-lovelace-bjik3f` land on `main` now?
**Status.** SETTLED, 21 December 2026.
**Decision.** `variant-theory`, `resource-holding` and `claude/determined-lovelace-bjik3f` land, each by merge commit.
`lwg-optional-rvalue-reference-result` stays a branch and is named in the handoff.
**Decided by.** The author.

### expected-open-cases

**Question.** Does [expected-reconcile](#expected-reconcile) wait on the four cases the review of 21 December raised: a reference side the operation fixes, a view inside a returned `expected`, a reference to an owned lender, and a product of references?
**Status.** SETTLED, 21 December 2026.
**Decision.** No.
Reconcile to the rulings as written, enter the four in the catalogue as open, and fix them afterwards on one copy of the code.
**Decided by.** The author, taking the recommendation.
**Why.** Deciding them first means making each change twice.

### overload-landing

**Question.** Does `term-of-a-loan` land on `overload`'s `main` as part of this?
It has been 14 commits ahead since 6 December, with no pull request open.
**Status.** SETTLED, 21 December 2026.
**Decision.** Yes, by a pull request from `term-of-a-loan` to `main`, merged by merge commit when green.
**Decided by.** The author.

### workspace-end

**Question.** Is this the last push back, after which the workspace is archived, or a checkpoint?
**Status.** SETTLED, 21 December 2026.
**Decision.** A checkpoint.
**Decided by.** The author, taking the recommendation.
**Why.** Five catalogue entries have the status OPEN, and the round trip leaves the workspace able to do it again.

## Log

What was done, by stage.
All of it on 21 and 22 December 2026.

- [mirror-workspace](#mirror-workspace): `main` pushed to GitHub, `mimir` and `ceridwen` at `39b7351`, and after every stage since.
- [pin-import-bases](#pin-import-bases): `d6e563e` is reachable from `archive/cited-commits` in `steve-downey/typeclass`.
- [unlanded-branches](#unlanded-branches): `variant-theory`, `claude/determined-lovelace-bjik3f` and `resource-holding` merged to `main`.
  `lwg-optional-rvalue-reference-result` stays a branch.
- **The lint workflows.**
  Not a stage of the plan: the shared Beman lint workflow failed at startup on every pull request.
  Each library moved to infra-workflows 1.7.6 with lint triggered by `pull_request`, by its own pull request to `main`: `typeclass` directly, `transcode` 196, `expected` 42, `free_value_or` 21 and `overload` 45.
- [transcode-push-back](#transcode-push-back): pull request 195, merged as `d9a29be`.
  The pull back changed nothing.
- [overload-push-back](#overload-push-back): pull request 44 landed `term-of-a-loan` on `main` as `da85c06`, with one more commit so that `make lint` passes ShellCheck.
  The workspace now tracks `overload`'s `main`, and `term-of-a-loan` is deleted.
- [free-value-or-reconcile](#free-value-or-reconcile): the pilot.
  The split after a conflicted pull was a descendant of the library's `main` with the workspace's prefix as its tree, so the fallback was not needed.
  The header is the workspace's; upstream's five refusal tests were kept and expect the workspace's diagnostics; four workspace tests that duplicated them were removed; the paper was brought to the one lending rule.
  Pull request 22, merged as `ed9937f`.
  The pull back changed nothing.
- [optional-refresh](#optional-refresh): pulled to `1023211`.
- [expected-reconcile](#expected-reconcile): the header and the generated wording are the workspace's, byte for byte, so the table of 21 December stands and was not rerun.
  Upstream's eight refusal tests were kept and expect the workspace's diagnostics; five workspace tests that duplicated them were removed; R3's text and the paper name `or_else`, results of a type that lends, and the pointer exception.
  The four open cases were entered in the catalogue.
  Pull request 43, merged as `bbd5a8e`.
  The pull back changed nothing.
- [typeclass-reconcile](#typeclass-reconcile): the four fixes both sides made are upstream's text, and the workspace adds `9e41e8c` and its tests.
  The review branch was the split's commits cherry-picked onto `main`.
  Its first CI run failed on MSVC, Apple Clang and vcpkg, where the library has no `std::optional<T&>`; the tests are now guarded, and three refusal tests build only where the library declares that type a borrowed range.
  Pull request 67, merged as `ebcdb0a`.
  The author then had `main` merged into `rebinding-reference-pattern`, as `5dc79f6`, pushed to all three remotes.
  The pull back of that branch changed nothing.
- [vendored-copies](#vendored-copies): not done; the stage says why.
- [library-mirrors](#library-mirrors): `main` is one commit on every remote each library has.
  `free_value_or`, `expected` and `typeclass` are on GitHub, `mimir` and `ceridwen`; `transcode` on GitHub and `ceridwen`; `overload` on GitHub only.
  On `typeclass`'s mirrors the five branches deleted on GitHub were deleted, after checking that every patch on them is in `main`, and `rebinding-reference-pattern` was moved to GitHub's commit; `reintegrate` was left alone.
- [records](#records): `handoff.md` rewritten, the README's table brought up to date, and this file kept as the log.

### Against "When it is done"

- Each prefix's tree is the tree of the upstream branch it tracks.
- `conformance/run.sh` does not pass, and did not before: 246 of 254 hold with each compiler, and the eight that fail are the `beman-optional` and `std-optional` rows of [value-result-lender](catalogue/rules.md#value-result-lender) and [reference-result-wrapping](catalogue/rules.md#reference-result-wrapping), which record what `optional` does and is not to change.
  The result is the same test for test as before the resync.
  `catalogue/probes/run.sh` gives the same lines as before, and the new probes' lines.
- `main` is one commit on all three workspace remotes.
- The branch that is not `main` and not merged is `lwg-optional-rvalue-reference-result`, named in the handoff.
  Seven merged branches are still present; the handoff lists them.

### After the resync, 23 December 2026

The first change to go round the [round trip](#the-round-trip) after it closed.
The author ruled that the monadic operations state the callable's obligation and do not refuse; the catalogue has the ruling in [reference-result-wrapping](catalogue/rules.md#reference-result-wrapping).
It was made here on a branch, merged to `main`, and sent to `steve-downey/expected` as pull request 45 and to `steve-downey/typeclass` as pull request 68, each merged by merge commit with every check green.
`typeclass`'s `main` was then merged into `rebinding-reference-pattern`.
Both prefixes pulled back with no file change, and each has the tree of the commit it tracks.
The three of [expected-open-cases](#expected-open-cases) that were decided are closed in the catalogue.
