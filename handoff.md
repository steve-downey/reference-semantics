# Handoff

The state of the review at the end of the last session, for the next one to read after [README.md](README.md).
Rewritten when a stage closes; the dated line says which.

## Where things stand, 29 December 2026

The review's changes have been pushed back to every library, and the workspace and its upstreams agree again.
The workspace is a checkpoint, not an archive: review goes on here ([workspace-end](resync.md#workspace-end)).

Each library took one pull request, landed by merge commit.
[`resync.md`](resync.md) is the plan that was followed, with the author's rulings on it and a log of what was done.

| Prefix | Tracks | At | Pushed back by |
|---|---|---|---|
| `transcode/` | steve-downey/transcode, `main` | `afb0cf1` | pull request 195; the workspace has changed nothing since |
| `overload/` | steve-downey/overload, `main` | `834e9e0` | pull request 44, which landed `term-of-a-loan`; 48, the special cases of literal references; and 49, their differential cases |
| `free_value_or/` | steve-downey/free_value_or, `main` | `7fe7276` | pull requests 22 and 23, and the author's template updates, 24 and 25 |
| `typeclass/` | steve-downey/typeclass, `rebinding-reference-pattern` | `dbfa352`, which holds `main` at `ce4dee8` | pull requests 67, 68 and 69, to `main`, and the author's template updates, 70 and 71 |
| `expected/` | steve-downey/expected, `main` | `51419eb` | pull requests 43, 44, 45, 31, 46 and 47, and the author's template updates, 48 and 49 |
| `optional/` | bemanproject/optional, `main` | `d213e09` | nothing; it is not ours to change |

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
- [value-result-lender](catalogue/rules.md#value-result-lender): a value result whose type declares that it lends is refused, ill-formed, where a fallback or the owner's element is converted to it from an rvalue that does not.
  Since 23 December 2026 it does not reach what a function handed to a monadic operation returns.
  The error side follows the same rule, and a pointer result is left to convention.
- [reference-result-wrapping](catalogue/rules.md#reference-result-wrapping): ruled again on 23 December 2026.
  The member operations of `expected`, and `fmap` and `bind` in `typeclass`, do not refuse a result that refers into an rvalue operand; they state the callable's obligation.
  The ruling of 10 December, that they refuse, is withdrawn in full, and `expected` and `optional` now agree.
  The author's ground is in the log of [temporary-refusal](catalogue/rules.md#temporary-refusal): value category is not lifetime, and a refusal belongs at a construction or a conversion.
- [fixed-result-side](catalogue/rules.md#fixed-result-side), [wrapped-lender-result](catalogue/rules.md#wrapped-lender-result) and [owned-lender-reference](catalogue/rules.md#owned-lender-reference): accepted, by that ruling.
- `expected` declares `optional<T&>` a lender for itself ([lending-declaration](catalogue/rules.md#lending-declaration)).
- Nothing goes to the Beman repositories until the author publishes; pull requests go to the `steve-downey` forks.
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

- Three of the four `expected` cases found on 21 December were decided on 23 December as accepted; the fourth, [reference-product-element](catalogue/rules.md#reference-product-element), was closed on 25 December as outside the catalogue.
- Fixed on 25 December 2026: under libc++ `typeclass`'s `kleisli` let an `optional<T&>` through, since it read `ranges::enable_borrowed_range` alone and libc++ does not declare that type a borrowed range.
  `typeclass` now declares the type itself, as `expected` does, by the author's ruling of that day; pull request 69 on the fork.
  It is in the log of [lending-declaration](catalogue/rules.md#lending-declaration), with the probe `handle-declared-lender`.

## What waits on the author

1. **`kleisli` in `typeclass`** keeps its refusal: the author ruled on 25 December 2026 in [composition-operand-loan](catalogue/rules.md#composition-operand-loan).
   Nothing changes in the code.
2. **The warning trial**, in the log of [callable-warrant](catalogue/rules.md#callable-warrant).
   Ruled on 25 December 2026: nothing lands in a library, and D4280 describes the narrow form as implementation experience.
   The paragraph is written, in the section on the monadic operations, and the author has not read it; it stays in the workspace until then.
   `[[clang::lifetimebound]]` on an overload chosen when the result keeps a loan warns, on Clang only, on a result into the argument that is kept, and is silent on the uses that are sound by where they are used.
   It also warns on a reference to another object, the case the refusal was withdrawn for.
   The typeclass named form that keeps a reference follows the member operations: ruled on 25 December 2026, and the model document now says so; the form is not built.
   [reference-product-element](catalogue/rules.md#reference-product-element) was closed the same day as outside the catalogue.
3. **The vendored copies.**
   `typeclass/vendor/` and `free_value_or/include/beman/{optional,expected}` are pulled by each library's own script from `bemanproject/optional` and `bemanproject/expected`, not from the `steve-downey` repositories, and `free_value_or` carries patches on its copy.
   `steve-downey/expected`'s `main` is 96 commits ahead of `bemanproject/expected`'s and two behind, so the vendored `expected` cannot take the review until that goes to Beman.
   Nothing was done: see [vendored-copies](resync.md#vendored-copies).
   The author ruled on 23 December 2026 that pull requests go to the `steve-downey` forks and nothing goes to the Beman repositories yet: "I'm not ready to publish, yet."
   So the vendored copies stay as they are until the author publishes.
4. **The papers changed.**
   `free_value_or/papers/free_value_or.tex` now states the one lending rule throughout, the Mandates included, in place of the payload-type rule; its PDF was rebuilt on 25 December 2026, pull request 23.
   `expected/papers/D4280R0.tex` no longer says a reference result from an rvalue is ill-formed: its section on the monadic operations states the obligation, with the dangling and the sound uses side by side.
   It still says the reference implementation refuses a temporary fallback in the primary template, where `std::expected` accepts it.
   The edit to the paper is the agent's, in the author's register, and has not been read by the author.
5. **The reply to the reader's note** that began the `or_else` work.
   It was drafted and not sent.
   The ruling of 23 December reverses what the draft said: `or_else` is not under R3, and neither are the other three operations.
6. **Whether the `optional` issues go upstream.**
   The three implementation defects and the three candidate library issues in the [audit](catalogue/audit.md#optional-not-to-repeat) are filed in the author's fork, `steve-downey/optional`, issues 123 to 128.
   Still open: the closer look at `optional`'s `transform` that [reference-result-wrapping](catalogue/rules.md#reference-result-wrapping) asks for.
   On 22 December the author reported that LWG has little appetite for changing the monadic operations, so the route is a paper for LEWG that sets out the uses a change would prohibit; `lookup` on an rvalue map may be an easier case.
   The entry's log has the objections, and [`lookup-lifetime-examples.md`](catalogue/lookup-lifetime-examples.md#what-a-refusal-would-prohibit) the start of that list.
   The draft LWG issue on the branch `lwg-optional-rvalue-reference-result` was written before this; the author ruled on 25 December 2026 that it is kept as a record, superseded by the ruling of 23 December, as the log of [reference-result-wrapping](catalogue/rules.md#reference-result-wrapping) says.
7. **`resource-holding`** is three commits of 24 December, not merged: notes from work on BDE allocator models, read against the own and lend model.
   The author ruled on 25 December 2026 that they are held to the side for now.
   The other merged branches and their worktrees were removed that day, at the author's direction.

## What comes next

1. **The sweeps of 27 December wait on the author.**
   [`catalogue/literal-reference-sweep.md`](catalogue/literal-reference-sweep.md) classes forty-one reference rules not in `Special`; the author ruled on the twenty-two unclear ones on 28 December.
   They are built: `steve-downey/overload` pull request 48 added seven constructors of `Special` and widened the descriptions of `convertedTemporary` and `forwardingReference`, in `overload/Overload/Object/Reference.lean`.
   Pull request 49 added fourteen differential cases for them, stated by hand; GCC 16 and Clang 23 agree with all of them, and Clang 17 to 21 accept a reference bound through null in constant evaluation, filed in `overload/docs/findings.md`.
   `expansionStatementTemporaries` has no case, since expansion statements are C++26.
   `overload` has no mirror on `mimir` or `ceridwen`; the fork on GitHub is its only copy.
   The probes under [borrowed-iteration](catalogue/rules.md#borrowed-iteration) found no borrowed range that faults while its referent lives.
   [`catalogue/probes/baseline.txt`](catalogue/probes/baseline.txt) is the full probe run of 27 December; `run.sh` says how to diff a later run against it.
   D4280's monadic section, with the warning paragraph, landed as `steve-downey/expected` pull request 47.
   `steve-downey/expected` issue 40 stays a candidate library issue, for the fallback; issue 41 is reworded as a record of the obligation and marked as not going forward.
2. **Variant theory**, by interview, is the next line of work: the author ruled so on 25 December 2026, and on 26 December held it until they resume it.
   The other open entries: [giving-wrapper](catalogue/rules.md#giving-wrapper), [variant-lending](catalogue/rules.md#variant-lending), [reference-read-accounting](catalogue/rules.md#reference-read-accounting), [literal-reference-cases](catalogue/rules.md#literal-reference-cases), [borrowed-iteration](catalogue/rules.md#borrowed-iteration) and [resource-holding](catalogue/rules.md#resource-holding).
   None blocks a fix; they are the theory `variant` needs.
   [`catalogue/variant.md`](catalogue/variant.md) works through variant-lending one question at a time; its open questions are the author's.

## Unlanded work

Checked against GitHub on 24 December 2026.

- Here: `lwg-optional-rvalue-reference-result`, one commit, a draft LWG issue for references from the monadic operations of an rvalue `optional`.
  It stays a branch by [unlanded-branch-fate](resync.md#unlanded-branch-fate), and is on all three remotes, kept as a record: the ruling of 23 December superseded it.
- `steve-downey/expected`: pull request 31 landed as `7fb9929` and is in the workspace; it corrects the model document's `variant` section: a deleted twin in `FUN` makes the call ambiguous.
- `expected/docs/own-lend-give.md`: the named-form change of 25 December landed as pull request 46.
- `expected/papers/D4280R0.tex`: the warning paragraph of 25 December landed as pull request 47, after the author's review; `expected/` equals the fork's `main` at `908c061`.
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
  Name the compiler: on this workstation `g++` is GCC 15 and there is no `clang++`, so a script that calls them by default does not run the reference compilers, `g++-16` and `clang++-23`.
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
