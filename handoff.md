# Handoff

The state of the review at the end of the last session, for the next one to read after [README.md](README.md).
Rewritten when a stage closes; the dated line says which.

## Where things stand, 22 December 2026

The review's changes have been pushed back to every library, and the workspace and its upstreams agree again.
The workspace is a checkpoint, not an archive: review goes on here ([workspace-end](resync.md#workspace-end)).

Each library took one pull request, landed by merge commit.
[`resync.md`](resync.md) is the plan that was followed, with the author's rulings on it and a log of what was done.

| Prefix | Tracks | At | Pushed back by |
|---|---|---|---|
| `transcode/` | steve-downey/transcode, `main` | `d9a29be` | pull request 195 |
| `overload/` | steve-downey/overload, `main` | `da85c06` | pull request 44, which landed `term-of-a-loan` |
| `free_value_or/` | steve-downey/free_value_or, `main` | `ed9937f` | pull request 22 |
| `typeclass/` | steve-downey/typeclass, `rebinding-reference-pattern` | `5dc79f6`, which holds `main` at `ebcdb0a` | pull request 67, to `main` |
| `expected/` | steve-downey/expected, `main` | `d78a85e` | pull requests 43 and 44 |
| `optional/` | bemanproject/optional, `main` | `1023211` | nothing; it is not ours to change |

For every prefix the workspace's tree is the tree of the commit named, and a `git subtree pull` brings no change.

`main` is on GitHub (`origin`), `mimir` and `ceridwen`; a push goes to all three.
There is no CI here, on purpose.

The work is on the author's workstation, which has the release and trunk compilers of GCC and Clang, and Lean.
`/usr/bin/g++-16` there is a pre-release snapshot; the release is `~/.local/bin/g++-16`.

## What was decided, and by whom

All by the author.
Each ruling is in its catalogue entry with `Decided by`; this is the list.

- **The workspace is a subtree collection, temporary, to be pushed back.**
- **The order of trust**: the Lean model, then the model document, then the library records ([`catalogue/README.md`](catalogue/README.md#which-source-is-trusted)).
- **`optional` has shipped and is not to change.**
  A finding against it is something not to repeat, or a library issue.
- **Upstream means the `steve-downey` repositories first**, the Beman ones second.
- [lending-declaration](catalogue/rules.md#lending-declaration): a type declares for its principal read or not at all, true in every state; zero, one or all.
  The declaration stays in `free_value_or`'s adapters for now.
- [callable-warrant](catalogue/rules.md#callable-warrant): a returned reference lasts as long as the shortest-lived argument's referent; an argument is good for the call; the plain verbs decay and a named form keeps a reference; the warrant is assumed.
- [value-result-lender](catalogue/rules.md#value-result-lender): a value result whose type declares that it lends is refused, ill-formed, from an rvalue that does not.
  The error side follows the same rule, and a pointer result is left to convention.
- [reference-result-wrapping](catalogue/rules.md#reference-result-wrapping): member `transform` and `transform_error` refuse a reference result on an rvalue owner that does not lend; `optional`'s difference is marked for closer examination.
- [element-handover](catalogue/rules.md#element-handover): for an lvalue operand the function is handed the element itself.
- [deferred-continuation](catalogue/rules.md#deferred-continuation): derived monad operations keep operands as `views::all` does.
- **How the resync ran**: the eight questions in [`resync.md`](resync.md#questions).
  The one that outlasts the resync is [conflict-authority](resync.md#conflict-authority): where the workspace and an upstream both changed the same code, behaviour follows the workspace wherever the catalogue has a ruling.

## What was found

The [audit](catalogue/audit.md#result) has the table.
In short: no operation moves from the referent of a wrapper that truly lends.
What failed was defects that needed only fixing, in `free_value_or`, `typeclass`, `expected` and `transcode`, and three candidate library issues against the working draft's `optional`.
The fixes are now in each library's `main`.
Each finding has a probe, and [`catalogue/probes/run.sh`](catalogue/probes/run.sh) runs them.

Found since, and not fixed:

- Four loans `expected` still lets out of an rvalue owner, or refuses though nothing dangles: [fixed-result-side](catalogue/rules.md#fixed-result-side), [wrapped-lender-result](catalogue/rules.md#wrapped-lender-result), [owned-lender-reference](catalogue/rules.md#owned-lender-reference) and [reference-product-element](catalogue/rules.md#reference-product-element).
  They came from a reader's note on `or_else` and a table of the four monadic operations against eight input shapes.
- A result of `std::optional<T&>` is not refused by `expected` or `typeclass` under libc++, which has the type and does not declare it a borrowed range.
  It is in the log of [lending-declaration](catalogue/rules.md#lending-declaration), with the probe `handle-declared-lender`.

## What waits on the author

1. **The four open `expected` entries.**
   Each has the agent's recommendation, unconfirmed: accept and document the reference side the operation fixes; refuse a view inside a returned `expected`; refuse a reference to an owned lender, which `expected`'s `main` refused before the reconcile and now accepts; and the product of references is the author's to rule on.
   `steve-downey/expected` issues 40 and 41 are candidate library issues against `std::expected` on the same ground, and each says that beman's primary template keeps the draft's behaviour.
   After pull request 43 it does not: run against the reconciled header, both reproducers of issue 40 are refused, and so are the `transform` and `transform_error` reproducers of issue 41; its `and_then` reproducer still compiles and is a heap-use-after-free.
   Neither issue has been edited or commented on.
2. **Which declaration `expected` and `typeclass` read for `optional<T&>`.**
   The recommendation in the log is that each declares the type for itself until the Standard does, as `free_value_or` does.
3. **The vendored copies.**
   `typeclass/vendor/` and `free_value_or/include/beman/{optional,expected}` are pulled by each library's own script from `bemanproject/optional` and `bemanproject/expected`, not from the `steve-downey` repositories, and `free_value_or` carries patches on its copy.
   `steve-downey/expected`'s `main` is 96 commits ahead of `bemanproject/expected`'s and two behind, so the vendored `expected` cannot take the review until that goes to Beman.
   Nothing was done: see [vendored-copies](resync.md#vendored-copies).
   The author ruled on 23 December 2026 that pull requests go to the `steve-downey` forks and nothing goes to the Beman repositories yet: "I'm not ready to publish, yet."
   So the vendored copies stay as they are until the author publishes.
4. **The papers changed.**
   `free_value_or/papers/free_value_or.tex` now states the one lending rule throughout, the Mandates included, in place of the payload-type rule; its PDF was not regenerated.
   `expected/papers/D4280R0.tex` now says the reference implementation refuses, in the primary template, calls that `std::expected` accepts, and does not decide whether the proposal should.
5. **The reply to the reader's note** that began the `or_else` work.
   It was drafted and not sent.
   It can now say the fix is on `steve-downey/expected`'s `main`.
6. **Whether the `optional` issues go upstream.**
   The three implementation defects and the three candidate library issues in the [audit](catalogue/audit.md#optional-not-to-repeat) are filed in the author's fork, `steve-downey/optional`, issues 123 to 128.
   Still open: the closer look at `optional`'s `transform` that [reference-result-wrapping](catalogue/rules.md#reference-result-wrapping) asks for.
   On 22 December the author reported that LWG has little appetite for changing the monadic operations, so the route is a paper for LEWG that sets out the uses a change would prohibit; `lookup` on an rvalue map may be an easier case.
   The entry's log has the objections, and [`lookup-lifetime-examples.md`](catalogue/lookup-lifetime-examples.md#what-a-refusal-would-prohibit) the start of that list.
   The draft LWG issue on the branch `lwg-optional-rvalue-reference-result` was written before this.
7. **Merged branches still present here**: `hazard-cases`, `rule-catalogue`, `rule-catalog`, `transcode-fixes`, `variant-theory`, `resource-holding` and `lending-declaration-wording`, each with a worktree.
   The author was asked whether to remove them and has not answered.

## What comes next

1. **Rule on the entries above**, then fix `expected` once, here, and push it back by the [round trip](resync.md#the-round-trip).
2. **The other open entries**: [giving-wrapper](catalogue/rules.md#giving-wrapper), [variant-lending](catalogue/rules.md#variant-lending), [reference-read-accounting](catalogue/rules.md#reference-read-accounting), [literal-reference-cases](catalogue/rules.md#literal-reference-cases), [borrowed-iteration](catalogue/rules.md#borrowed-iteration) and [resource-holding](catalogue/rules.md#resource-holding).
   None blocks a fix; they are the theory `variant` needs.
   [`catalogue/variant.md`](catalogue/variant.md) works through variant-lending one question at a time; its open questions are the author's.

## Unlanded work

Checked against GitHub on 22 December 2026.

- Here: `lwg-optional-rvalue-reference-result`, one commit, a draft LWG issue for references from the monadic operations of an rvalue `optional`.
  It stays a branch by [unlanded-branch-fate](resync.md#unlanded-branch-fate), and is on all three remotes.
- `steve-downey/expected`: pull request 31 is open and not in the workspace; it corrects the model document's `variant` section: a deleted twin in `FUN` makes the call ambiguous.
- `steve-downey/typeclass`: `rebinding-reference-pattern`, two commits of documentation that are not on `main`, and `reference-move-stealing`, which is in a worktree on the author's workstation and which the author asked to have left alone.
  Its `reintegrate` branch is on `mimir` and `ceridwen` and not on GitHub, and was left alone.
- `steve-downey/transcode`: its own `dependabot-auto-merge.yml` fails at startup on every pull request.
  It is not one of the shared Beman workflows and was not touched.

## How the work runs

- One prefix per commit, or the top level, never both.
- Commits are authored as the repository's owner, with no attribution or session trailers.
- Markdown is one sentence per line.
- A catalogue entry keeps its slug when its answer changes, and every reference to one is a link.
- A claim about code is compiled before it is called a finding.
  The survey that seeded the catalogue read code and did not compile it, and one of its three leading candidates was wrong.
- A cited Lean theorem is checked to exist under that name.
  The Lean plan's target names are not always the names built: `loan_passes_on` and `not_lent_is_not_movable` are in the plan and not in the model.
- A change goes back to its library by the [round trip](resync.md#the-round-trip).
  A split taken after a conflicted pull is a descendant of the library's `main` and has the workspace's prefix as its tree; this was the untried step, and it held for `free_value_or` and `expected`.
- `typeclass` is the exception, because its prefix tracks a branch that is not `main`.
  Its review branch was made by cherry-picking the split's commits onto `main`.
  The author then had `main` merged into `rebinding-reference-pattern`, and the pull back was of that.
- A commit that will be split into a library's history is worded for a reader of that library: it does not say "the workspace", and it cites no catalogue slug.
- A library's CI builds on compilers this workstation does not have.
  MSVC, Apple Clang and GCC 15 have no `std::optional<T&>`, and the review's tests in `typeclass` are guarded for it.
- `overload/` builds here with `lake`: copy `.lake` from a checkout of the same tree to skip the first build.
