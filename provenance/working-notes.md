# How the work was run

What a session needs to know to work the way this one ended up working.
The libraries' `CLAUDE.md` files and the author's user-level instructions are the rules.
This file is the experience of following them: what the author asked for along the way, and what went wrong mechanically.

## Habits the author asked for

**Record thinking aloud in two layers.** When the author thinks aloud and asks for it to be recorded, the author's points go down in the author's terms, marked as thinking aloud and not settled.
What the agent drew from them goes underneath, under a line saying it is the agent's and unconfirmed.
The two are never merged, and a later edit does not promote an inference to a statement.

**Keep the words.** "Warrant" stays.
"Own", "Lend", "Give" stay.
Check what a word means before leaning on it; do not replace it.

**Reproductions and citable facts.** A claim about what a library does is a program that was run, with the version it was run against, or a citation.
What was not tried is said to be not tried.
The author's recollection is recorded as recollection.

**Decisions by interview.** Open decisions are put one at a time, each with its options and a recommendation, and the author's answer is recorded with any note, with `Decided by`.
A decision that was built before it was confirmed is marked PROPOSED until then.

**Proceed until a decision is needed.** The author's instruction for a planned phase was to work each stage as a stacked pull request and keep going while nothing needed deciding.
A stage that needs a ruling stops and asks.

**Text for a reader outside the work stands alone.** The appendix on the stolen referent exists because the author realized a reader might be meeting the defect for the first time.
Vocabulary such as "alternative" needs a sentence the first time such a reader meets it.
Papers do not cite rule numbers, decision slugs or note filenames.

**The author is "Steve" or "the author".** Not a pronoun.

**What another system owns is borrowed.** Once the draft email was in the author's mail account, the session read it fresh before every change and assumed it had been edited elsewhere.
The same goes for anything handed to a system the author also uses: a pull request body, an issue, a branch another session is pushing to.
The session never sent the email.

**Do not give a correspondent homework.** The author chose the shorter version of the question for Lippincott, trusting the reader to see the implications.

**Flag, do not presume, when acting unasked.** Twice the agent did something outward without being asked, filing `expected#23` and correcting a document after a correction in chat, and said so at once.
The author accepted both.
Filing an issue or opening a pull request unasked is still not the default.

## Landing work

- Merge commits only.
  Fast-forward is for syncing; squash is not used.
- A stack lands in a short-lived feature branch, which lands on `main` by one merge commit and is deleted.
- A fix to a lower branch of a stack is merged upward through each branch above it.
  History is not rewritten.
- A conflict with the base is resolved by merging the base into the head.
- A whole-file reflow or reformat is its own commit, with no change of content in it.
- `main` is releasable, and in `expected` that means three things: the tests pass, the checked-in wording is what the pinned specgen generates, and the paper says what the code does.
- No attribution trailers or footers in anything published, whatever a tool's defaults say.

## `expected`

The default preset wants C++26 and the container had GCC 13, so the build was configured by hand:

```sh
uv run cmake -G Ninja -S . -B .build/manual-gcc13 \
  -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=g++-13 -DCMAKE_CXX_STANDARD=23 \
  -DCMAKE_CXX_FLAGS="-Wall -Wextra" \
  -DCMAKE_PROJECT_TOP_LEVEL_INCLUDES=./cmake/use-fetch-content.cmake \
  -DCMAKE_PREFIX_PATH=$PWD/infra/cmake
uv run cmake --build .build/manual-gcc13
uv run ctest --test-dir .build/manual-gcc13 -j8
```

- The rules probe alone: `.build/manual-gcc13/tests/beman/expected/beman.expected.tests.expected "[rules]"`.
- A warnings check without a build: `clang++-18 -std=c++23 -Werror=all -Werror=extra -Iinclude -Itests -I.build/manual-gcc13/_deps/catch2-src/src -I.build/manual-gcc13/_deps/catch2-build/generated-includes -fsyntax-only <test>`.
- Wording: `make wording`, then `make wording-check`. specgen is the PyPI package `beman-specgen`, run as `uv run specgen`; the PyPI package named `specgen` is something else.
- `pre-commit`'s `beman-tidy` hook fails locally on files under `.build` and `.venv`; that is the environment, not the change.

### specgen traps

- Every entity it sees must be documented, or it reports it as routed to no section.
  A new helper goes after the existing `detail` helpers, or it pulls them out of the root fragment.
- One `\seebelow` per docblock; a second is a failing warning.
- A `static_assert` already generates an "ill-formed unless" paragraph, so a prose sentence saying the same duplicates it.
- Deleted twins take `//! \merge`.
- Docblocks sit on the out-of-class definitions.
- The preprocessor hides a guarded block from it, which is what makes an `_MSC_VER`-guarded in-class definition possible.

### Compiler traps

- MSVC treats two friend templates that differ only by a constraint as a redefinition.
  A defaulted extra template parameter, `T* = nullptr`, separates them.
- MSVC accepts copy-list-initialization through an explicit constructor inside a requires-expression.
- MSVC treats an out-of-class constructor template with a value-dependent `explicit(cond)` as implicit: `expected#23`.
- GCC 16 warns `-Wredundant-move` on `std::move` of a const lvalue; a test that needs a const rvalue makes it with `static_cast<const X&&>`.
- Clang warns on unused friends in an unnamed namespace; test helpers live in a named one.
- `e(expected<int&, int>(i))` declares a function.
- A lambda inside a requires-expression is a hard error where a concept taking the argument is not.
- Catch2's expression templates recurse through a constrained `operator==` on `expected` unless the first parameter is deduced.

## `overload`

```sh
export PATH=$HOME/.elan/bin:$PATH
lake build      # the model, the citation lint, the layering lint, the audits
lake test       # the #guard tests
make citations  # then commit docs/citations.md
make drift-check
```

- Send `make drift-check` to a file and check its exit status.
  Piped into `head` it dies of SIGPIPE and looks like a failure.
- A stage's check set is all four, plus `pre-commit` on the files touched.

### Lean traps

- `Except` has no `DecidableEq` and no `BEq`.
  A theorem about a result is stated through a function that returns an `Option`, or by `match`.
- `decide` runs out of recursion on larger terms; `decide +kernel` does not.
- `scoped` is a keyword.
- A new constructor of `Op` breaks every exhaustive match over it, including the profile checkers, which need a pass-through case and a comment saying the profile has no rule for it.
- A structure update inside a lambda that spans lines needs the lambda's type written out, and commas.
- A `#guard` on a structure literal that spans lines does not parse; compare fields.
- codespell reads identifiers: `cOuter` was rejected and became `cWrap`.
- A recursive function over the rule sets would not show termination; the combined case was inlined.

### Differential testing

A compiler that disagrees with the model is a finding.
It is written up in `docs/findings.md` and then listed in `differential/known-disagreements.txt` under the exact compiler name the workflow uses.
A disagreement listed for `clang++-18` does not cover `clang++-21`; that gap turned a whole stack red until two lines were added.
It is never settled by counting compilers.

## Reading the Standard

The draft is pinned at tag `n5054` of `cplusplus/draft`.
Sentences are counted the way eel.is anchors them.
In the session a clone of the tag and a small script that printed one label's paragraphs by `\pnum` were enough to check a citation before writing it.

## Markdown

One sentence per line, no column limit, a single blank line between paragraphs.
A bold label that opens a field, or the date that opens a log entry, stays on the line of the sentence it introduces.

[reflow.py](reflow.py) is the script that reflowed both repositories.
`reflow.py --check FILE...` renders each file before and after with markdown-it-py and refuses to write one whose rendering changes.
It leaves code, tables, headings, HTML, front matter and lines with hard breaks alone.
Two things it does not do: it does not split a sentence that begins with a lowercase identifier, and it must not be run on generated Markdown such as `overload/docs/citations.md`.

## Working from a cloud container

These are facts about the sessions the work ran in, and may not hold in the next one.

- The author's user-level instructions reach a cloud session through the environment's setup script, which fetches them from the public `dotfiles` repository.
  A session that does not show them loaded should say so.
- Text written to a pull request or issue body through the session's GitHub access gained a "Generated by" footer that the session could not remove.
  The author strips it by hand.
- Deleting a remote branch and force-pushing were both refused.
  Work that would have restarted a branch went to a new named branch.
- A failed CI job gets one re-run at most, and only when the failure is the service's.
  A Coveralls upload returning 502 was that case.
- A stop hook once asked for commits to be re-authored under the tool's name.
  The repository's rule is the opposite, and the rule was followed.
- No LaTeX, GCC 13 and Clang 18 only.
  `typeclass` needs GCC 14 and was read, not built.
