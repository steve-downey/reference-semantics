# The wording pipeline

<!-- SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception -->

P3200's normative wording is generated from the headers, not written by hand.
`beman.specgen` lowers the specgen markup on each in-scope header to a semantic
IR and renders mpark/wg21 markdown; `papers/D3200R0.md` splices the
fragments in at build time. See [`decisions.md#wording-generation`](decisions.md).

## The loop

```sh
make wording         # regenerate papers/wording from the headers (needs specgen)
make wording-verify  # fail if the headers or fragments changed since (no specgen)
make wording-check   # regenerate into a scratch directory and diff (needs specgen)
make papers          # verify, then build the PDFs
```

`make wording` runs [`scripts/gen-wording.sh`](../../scripts/gen-wording.sh),
which runs specgen through `uv run`. specgen is a dev dependency in
`pyproject.toml`: the PyPI package `beman-specgen`, pinned to one version and
fetched from PyPI itself whatever index uv is otherwise configured with, since
a mirror can lag the release. `make wording` depends on `make venv`, which
installs it. The package is a native executable and its only wheel is x86_64
Linux; to run some other build, set `SPECGEN=` to its path. specgen parses
against the host's own standard library: if GCC's C++26 library is outside the
default search path, set `GCC_TOOLCHAIN=` to its installation prefix. The
generated fragments are checked in, so the paper builds without either.

## What generates what

`specgen` reads only the main file's declaration/comment interleave, so each
header is *parsed* on its own and contributes its own synopsis subclause.
`--root` names that synopsis, which keeps the root fragments distinct in the
shared output directory.

They are *rendered* together. `gen-wording.sh` runs in two phases: each header
emits its document as IR (`generate --emit-ir`), then one `render` takes all
eight (`--from-ir`/`--root` once per document). That is what lets `--validate`
see the paper rather than a header -- the applicative clause specifies
`subsume` in terms of `grade_subsume`, which is specified over in `grade.hpp`,
and a validator scoped to one header calls that a foreign name. The IR is an
intermediate, written to a temporary directory and not checked in.

| header | `--root` | subclauses |
| ------ | -------- | ---------- |
| `apply.hpp` | `transpose.applicative.syn` | `.basis` `.derived` `.grade` `.delegate` `.objects` |
| `optional.hpp` | `transpose.optional.syn` | `.applicative` |
| `traverse.hpp` | `transpose.traversable.syn` | `.ops` `.delegate`, plus `transpose.alg.traverse` `transpose.alg.transpose` |
| `sequence.hpp` | `transpose.range.syn` | `.traverse` |
| `array.hpp` | `transpose.array.syn` | `.applicative` `.tuple` |
| `grade.hpp` | `transpose.grade.syn` | `.subsume` |
| `error_set.hpp` | `transpose.errset.syn` | `.cons` `.obs` `.ops` `.empty` `.lattice` `.recover` |
| `expected.hpp` | `transpose.expected.syn` | `.applicative` `.accumulating` |

`--split` never deletes files an earlier run left behind, so the ordered
manifest is written beside the fragments; it is the record the paper's include
order is reconciled against. One render writes one manifest,
`transpose.manifest`, for the whole paper in paper order -- the per-header
manifests date from when each header was rendered on its own, and are replaced
the first time a render succeeds.

**`make wording` succeeds, and `make wording-check` passes.** The checked-in
fragments are what the headers generate. When a fragment's text needs to
change, change the header's `//!` markup and regenerate; a hand edit to a
fragment is drift by definition, and the September 2026 round of them took a
pass of its own to carry back. Keep the normative text in `//!` and the
rationale beside it in `///`, which is stripped.

To move to a new specgen, change the pin in `pyproject.toml`, run
`make wording`, and commit the pin and the regenerated fragments together;
`transpose.generator` records the version that produced the checked-in
fragments. One specgen gap remains
unreported: a description on a data member in a class body that routes it
nowhere is dropped, without the routing error a member function gets. Put
such wording in the class's own docblock instead, as `vector_traversable_impl`
does.

The render runs with `--warnings-as-errors`, so a warning stops `make wording`.
A warning is something specgen verified, such as authored wording that
contradicts the code. Notes never fail the run; the render is expected to
print exactly one, about `to_variant` in `error_set_of::visit`, which is
machinery no wording names. Read any other note as new: most likely it is a
constraint that needs a `\covers` claim (see below).

`--new-root transpose` marks every `transpose.*` stable name as proposed by
this paper, so the mpark backend writes those headings and cross-references
without `.sref`. With `.sref`, mpark/wg21 would look each one up in the
working draft, warn that it is missing, and link to a page that does not
exist.

Headers outside the proposal carry no markup and are not generated from:
`fold.hpp`, `monad.hpp`, `alternative.hpp`, `monoid.hpp`, `induced_monoid.hpp`, `functor.hpp`,
`sender.hpp`, `zip_list.hpp`, `simd*.hpp`, `config.hpp`. `sender` and
`zip_list` are non-normative demonstration types (see
[`provenance.md`](provenance.md)); Monad, Alternative and Foldable are stated
non-goals, so their instances inside generated headers are `\omit`ted.

## Rules for marking up a header

Comment spelling is significant. `//!` and `/*! */` are specgen docblocks and
become wording; `///` and `/** */` are API documentation and are stripped by
specgen; plain `//` survives as a draft comment where the corresponding source
is rendered. Design commentary belongs in `///` so that it does not land in a
rendered synopsis. Doxygen would read `//!` as a doc comment too, so the API
docs build filters those lines out first
([`scripts/doxygen-input-filter.sh`](../../scripts/doxygen-input-filter.sh),
selected by [`docs/Doxyfile`](../Doxyfile)).
A trailing `// NOLINT(...)` on a declaration renders too, so spell those
`/// NOLINT(...)`: clang-tidy honours the marker in any comment form.

**Declare members in-class, define them out of line.** specgen now splices an
in-class body out of the synopsis whichever entities it names, so this is
recommended rather than required: the definition's lexical position is what
places its wording, which is the reason to keep doing it. Out-of-line
definitions of members with an explicit object parameter are accepted by
GCC 14/15/16 and Clang 21/22, so the pattern costs nothing.

A constraint on an out-of-line definition must be spelled with the *same
tokens* as the in-class declaration's. Class scope is not in effect where the
out-of-line requires-clause appears, so a constraint that names a member
(`contains<E>()`) or the injected class name (`error_set_of`) cannot be
repeated there. Give such a constraint a namespace-scope spelling that works
in both positions -- `error_set_has_v` in `error_set.hpp` is the worked
example.

**`\omit` the implementation machinery a header declares.** A record
definition in the main file lands in the synopsis whether or not it is
documented and whether or not it sits in `detail`, so an unmarked helper
publishes itself as specification. The type-list machinery in `error_set.hpp`,
the grade-lifting helpers in `grade.hpp`, and the Monad and Foldable instances
are all `\omit`ted for this reason. An omitted class also takes its private
members with it, which is what keeps a private alias from being named by a
declaration the elision leaves behind.

**Route members to sections** with a `// \ref{stable.name}, group` comment in
the class body, and declare the section with a `// \rSec3[stable.name]{Title}`
marker at namespace scope. A long `\rSec` title may wrap onto following
plain `//` lines -- specgen joins them back -- but a `\ref{...}` group header
must stay on one line.

**Mark a `detail` entity `\expos` where it is defined**, and its uses render
as the exposition-only spelling with no qualifier -- in the header that defines
it or in any header that includes it. Bodies may name `detail` freely. The
leakage check reports a surviving qualifier wherever the namespace was
declared, so moving machinery into a header under `detail/` does not hide one,
and nothing has to move into the specified namespace to be named by a
declaration. See
[`decisions.md#wording-visible-internals`](decisions.md#wording-visible-internals),
which used to say the opposite.

An exposition-only entity's chain has to stop somewhere. Expose a helper the
entity names when its own definition explains more than it costs -- a
specialization follows its primary's exposition name without a marker of its
own, so a two-case helper like `carrier_value` is exposed whole -- and mask the
definition with `\seebelow` where it does not: `mixed_result_t` renders
`= see below` rather than opening four levels of grade algebra. Either way no
raw implementation name should reach the wording; the audit for that is
grepping the fragments for the helper names.

**Masking is available where the entity cannot move.** Bare `\seebelow` masks
a deduced or an explicit trailing return type, the whole right-hand side of a
type alias, and a namespace-scope variable's declared type -- `error_set` and
`recover` use the first two, `applicative_eval` the third, which is how the
draft spells an object whose type is not specified. A *reference*-typed
variable does not mask cleanly yet (steve-downey/specgen#33), so a forwarding
object is declared rather than a forwarding reference. Both verbatim
markers now *replace* the extracted declaration rather than emitting a second
copy of it, so `\verbatim-synopsis` on a class definition and
`\verbatim-itemdecl` on a declaration are usable; neither is used here, since
an authored synopsis is a hand-maintained one and reintroduces exactly the
drift this pipeline exists to prevent.

**Document namespace-scope entities.** A `//!` docblock on an alias, alias
template, variable, variable template, or concept at namespace scope becomes a
wording item, and `\expos` on one renames it to its kebab-case exposition
spelling at every use -- `traverse-context-t` and `error-set-has-v` are the
worked examples. A docblock on a kind that would produce no wording is an
error rather than a silent drop, unless `\omit`, `\merge` or `\expos` says
the silence is deliberate.

**Describe a class in its own docblock.** A `//!` block on a class or
class-template definition becomes the type's description, rendered as an
itemdescr with no itemdecl after the synopsis -- how the draft writes a general
subclause. An authored `\mandates` there replaces the paragraph derived from
the class's `static_assert`s; `error_set_of` is the worked example. The
`*-equiv` extraction markers and `\verbatim-itemdecl` mean nothing on a class
and are errors.

**Claim each constraint the prose states with `\covers`.** Every
requires-clause and every leading `static_assert` derives a conjunct. When
the item authors its own `\constraints` or `\mandates`, specgen checks that
prose against those conjuncts, and a conjunct it cannot find in the prose is
a note. A predicate spelled in words, such as "`Impl` provides either a `map`
… or an `invoke`", is one specgen cannot read, so the item says which
conjunct the words state:

```cpp
//! \constraints `NARROWER` is non-empty, names a different set, and every one
//! of its alternatives is an alternative of `*this`.
//! \covers sizeof...(NARROWER) > 0
//! \covers !is_same_v<error_set_of<NARROWER...>, error_set_of<ERRORS...>>
//! \covers (error-set-has-v<NARROWER, ERRORS...> && ...)
```

A claim is spelled the way the note prints the conjunct: exposition-only names
in their kebab-case form, `std::` dropped except from `std::forward` and
`std::move`, and a leading `!` for a negated conjunct. Each claim must match
exactly one conjunct, so a stale claim is an error, not something that gets
quietly ignored. A claim must stay on one line. The `.clang-format` files
list `^! \\covers ` in `CommentPragmas`, so `ReflowComments` leaves those
lines alone. A claim is a reviewer's assertion that the prose says what the
code checks. Write one only after reading the prose against the conjunct.

The synopsis no longer shows a requires-clause that an item states as
*Constraints*. specgen drops it from the class body and the header synopsis
alike, so the clause is stated once. Mark a member `\constraints-in-decl` to
keep the clause in both places instead.

## Transclusion

[`papers/filters/transclude.py`](../../papers/filters/transclude.py)
replaces a fenced div carrying the `include` class with the parsed blocks of
the file it names:

```markdown
::: {.include file="wording/transpose.applicative.basis.md"}
:::
```

It is selected by [`papers/defaults.yaml`](../../papers/defaults.yaml), which
MPark.WG21's `base.mk` already layers after its own `doc` and `formatting`
defaults.
A defaults file *replaces* a list-valued key rather than merging into it, so
that file restates the whole filter chain; transclusion runs first, so the
`[x]{.pnum}` spans and the `[stable.name]` headings inside a fragment reach
`wg21.py` exactly as if they had been typed into the paper.

The fragments cannot be prerequisites of the paper directly: `base.mk`
computes its pandoc inputs as `$(filter %.md, $^)` and would hand each
fragment to pandoc as a further input file. [`papers/Makefile`](../../papers/Makefile)
instead reads the `include` divs out of each paper and gives the paper a
dependency-only file, `generated/<paper>.transcluded`, whose prerequisites are
those fragments and the filter; the paper's outputs depend on it. Make remakes
it exactly when a fragment is newer, so the paper is out of date exactly when
its wording is, and nothing but make writes it.

## The generation record

The fragments are checked in because specgen and a Clang 22 development
install are not everywhere the papers are built. A checked-in derived file can
go stale in two ways: a header is edited and the wording is not regenerated,
or a fragment is edited by hand. Make cannot see either -- a fresh checkout
gives every file an arbitrary mtime -- so `make wording` records what it ran
on and what it wrote, by content:

- `papers/wording/transpose.inputs.sha256` -- the SHA-256 of each header the
  wording is generated from and of `scripts/gen-wording.sh`, by path from the
  repository root;
- `papers/wording/transpose.outputs.sha256` -- the SHA-256 of each fragment
  and of the manifest, by name;
- `papers/wording/transpose.generator` -- the specgen version and Clang
  arguments, for the record.

[`scripts/wording-verify.sh`](../../scripts/wording-verify.sh) recomputes
both digests and also reports any `transpose.*` fragment the record does not
list. It needs nothing but `sha256sum`; `make papers` runs it first, and the
pre-commit hook `wording-verify` runs it whenever a transpose header, the
generator, or anything under `papers/wording` is staged. A failure names the
cause and the fix is always the same: `make wording` on a machine with
specgen, then commit `papers/wording`. `make wording-check` remains the full
check for machines that have specgen: it regenerates into a scratch directory
and diffs against what is checked in.

`make wording` renders into a fresh directory and replaces the previous
`transpose.*` set rather than writing over it: specgen's `--split` never
deletes a file, so rendering in place would keep a fragment whose subclause
has since gone.

Building the paper prints `mpark/wg21: stable name transpose.* not found` for
every new subclause. That is expected: the names are not in the C++ draft's
stable-name database, so they render as plain bracketed text rather than as a
link.

One cosmetic defect is open upstream: an exposition-only rename does not
re-flow a continuation line, so a wrapped definition's second line can sit
short of the arguments it should align under (steve-downey/specgen#67, visible
in `mixes-with-model` in `transpose.grade.syn.md`). It is not worked around,
because the workaround would be reformatting the library to suit the generator
-- the thing
[`decisions.md#wording-visible-internals`](decisions.md#wording-visible-internals)
now refuses.

## The vendored framework

MPark.WG21 is a squashed subtree at `papers/wg21`, so it updates with

```sh
git subtree pull --prefix=papers/wg21 wg21-upstream master --squash
```

given a `wg21-upstream` remote pointing at <https://github.com/mpark/wg21>.
The subtree is unpatched, and should stay that way: everything this project
adds lives beside it in `papers/`, which is the layout `wg21/flat.mk`
documents.

[`papers/filters/bibliography-header.py`](../../papers/filters/bibliography-header.py)
is the one shim. `wg21.py` removes an `unnumbered` class from the generated
references header unconditionally, and pandoc 3.9's citeproc does not set it,
so every paper carrying a citation aborts the filter with `ValueError`. A
twelve-line paper with one `[@Pnnnn]` reproduces it. The shim runs between
citeproc and `wg21.py` and puts the class back; delete it once upstream guards
the removal.
