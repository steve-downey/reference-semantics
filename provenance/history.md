# The order things happened in

Dates are UTC.
Hashes are as they were when the session ended and are given so that a commit can be found, not as a promise that history was never rewritten.

## Before the session

The session opened by continuing an earlier conversation the author pasted in.
What that conversation had done, by its own summary:

- Written the plan `docs/plan/reference-parity.md` and the model document `docs/own-lend-give.md` in `expected`, on a branch `reference-parity`, as `59c6675`.
- Checked every observation the model cited against `expected` at `860e981` and `bemanproject/optional` at `a3cfc75` on GCC 13.3.
- Read the three words as Own copies, Give moves from an owner that is an rvalue, Lend binds, and listed that reading as its own, the first open point.
- Found two things: that the injection `unexpected(std::ref(i))` was refused where every comparable construction was accepted, and that `expected<int, Base&>` slices on `value()`.
- Read `overload` at `0ab9bef` and listed what the Lean model lacked for the conversions: constructor templates, conversion functions returning a reference, `reference_constructs_from_temporary`, and conditional `explicit`.
- Then corrected an error a reviewer caught, as `9f5b3a9`: the refusal test had been stated on the type the accessor yields, where it must be on the source's template argument qualified as the wrapper is.
  See [corrections.md](corrections.md); it is the most important correction in the whole record.

## 3 December: `expected`

1. **Equality constraints.** The equality operators were constrained as the working draft has them.
   Constraint recursion with Catch2's expression templates was fixed by deducing the first parameter.
   On the way, `specgen` turned out not to be installed through `uv`; it was pinned as `beman-specgen` in `pyproject.toml`.
   `expected#14`.
2. **The stages of the plan, as stacked pull requests.** `rules` wrote `docs/reference-semantics.md`.
   `probe` checked in a test with one case per rule, pending cases written as the negation of what should hold.
   `noexcept` marked the operations that only store a pointer.
   `holder` replaced the stored `unexpected<E>` with a private `error_holder<E>`.
3. **A detour into process.** The author's position on feature branches and merge commits, quoted in [author-statements.md](author-statements.md).
   The stack was retargeted onto two short-lived feature branches, `reference-rules` and `reference-borrow`.
   The author's user-level instructions were moved into `steve-downey/dotfiles` so that cloud sessions load them.
4. **Three decisions**, then stage `borrow`: one overload set per template, over `expected<U, G>` in four value categories, with a deleted twin where a lent side would bind a temporary.
   MSVC failed six explicit-ness checks, which turned out to be a compiler defect and became `expected#23`.
5. **Stage `wording`**: the paper's hand-marked wording and D4280's prose brought up to the code.
6. **The interview** over the eight proposed decisions; see [decisions-as-put.md](decisions-as-put.md).
   Then the three claims in the logs that had not been checked were checked against P1683, LWG 3688 and `optional`.
7. Another session's commit to the theory document was pulled in from `reference-parity`: the realization about value category and lending that became "What the language can say".

## 4 December: the feature branches land, and the model turns to Lean

1. `reference-rules` and `reference-borrow` were synced with `main` and landed as `expected#28` and `expected#29`.
2. **`free_value_or`** was read for lending mistakes; three issues filed.
3. **`typeclass`** was read, first `main`, then the `reference-semantics` branch at `9b27736`.
   Its warrant, its two facts kept apart, its rule that a lender passes on only what it was granted, and its accounting were carried into the model document as "What a lender warrants" and "Where the model came from".
4. **What owns** was defined, from the author's statement.
5. **Phase 17 of the Lean model**, "owning and lending", was planned in `overload/docs/plan.md`, its seven decisions settled by interview, the Lean toolchain installed, and its stages built in order: `destruction-period`, `pointer-members`, `references`, `temporaries`, `lending-warrant`, `lending-proxy`, `loan-ledger`, `lending-docs`.
   The author's instruction was to work each stage as a stacked pull request and to proceed while no decision was needed.
   None was, until the ledger.
6. **The ledger and the copied immunity.** The agent raised the copied immunity as an open question.
   The author's thinking aloud followed: values and places, how many 5s, state and time, places and memory, pointer order, raw memory, structural types.
   Each was recorded in the model document as it was said.
   The author then took the third reading and the theorem `ledger_orders_the_returns` was dropped.
7. A question for Lisa Lippincott was drafted as an email.

## 5 December: landing and tidying

1. `overload#9`, the object model's own pull request, was blocking the stack with a conflict in `differential/known-disagreements.txt`; it was resolved and the author merged the stack.
2. The model document's link from `overload` was repointed at `expected`'s `main`.
3. **The appendix on the stolen referent** was written, with a Compiler Explorer program, and the two review guides corrected.
4. **The draft-email example**, **move, copy and regular types**, and the **References** section were added to the model document.
5. **One sentence per line** was adopted for Markdown in `expected`, `overload` and the user-level instructions, and every Markdown file reflowed, verified by rendering before and after.
6. Gendered pronouns for the author in the agent's text were replaced with the name.

## The pull requests

### `expected`

| Number | Branch → base | What |
|---|---|---|
| 14 | `ccr-2a666569-5tbcud` → `main` | Equality constraints; specgen through `uv` |
| 15 | `reference-parity-base` → 14's branch | Merge of `specgen-0.58` under the stages |
| 16 | `reference-parity-rules` → `reference-rules` | The rules document |
| 17 | `reference-parity-probe` → 16's | The probe |
| 18 | `reference-parity-noexcept` → 17's | `noexcept` on pointer-only operations |
| 20 | `reference-parity-holder` → `reference-borrow` | The private error holder |
| 21 | `claude-md-landing-work` → `main` | `CLAUDE.md` |
| 22 | `reference-parity-borrow` → 20's | The borrowing overloads |
| 24 | `reference-parity-wording` → 22's | Paper wording and prose |
| 28 | `reference-rules` → `main` | Lands 16 to 18 |
| 29 | `reference-borrow` → `main` | Lands 20, 22, 24 |
| 30 | `own-lend-give-warrant` → `main` | The warrant, what owns, and everything recorded on 4 December |
| 32 | `own-lend-give-appendix` → `main` | The appendix, the guides, and the later sections |
| 33 | `semantic-line-breaks` → `main` | One sentence per line |
| 34 | `author-pronouns` → 33's | The pronouns |

All merged by the author, by merge commit.

Issues: `expected#19`, run `make wording-check` in CI; `expected#23`, the MSVC defect.
Both open when the session ended.

### `overload`

| Number | Branch | What |
|---|---|---|
| 9 | `claude/cpp-object-model-lean-gec6xk` | Phase 16, the object model; not this session's work, but the base of the stack |
| 18 | `lending-plan` | The plan for phase 17 and its decisions |
| 19 | `destruction-period` | Destructor bodies and owning |
| 20 | `pointer-members` | Pointers held by objects |
| 21 | `references` | References as bindings, and the special cases |
| 22 | `temporaries` | Temporaries and the sites a reference binds at |
| 23 | `lending-warrant` | The warrant as a semantic requirement |
| 24 | `lending-proxy` | The refusal test against a dangling read |
| 25 | `loan-ledger` | The token ledger |
| 26 | `lending-docs` | Closing the phase |
| 29 | `model-document-link` | The link to the model document |
| 30 | `semantic-line-breaks` | One sentence per line |

Each of 18 to 26 was based on the one before.
All merged.

### Elsewhere

- `free_value_or#14`: `value_or` can return a view into an expiring nullable.
- `free_value_or#15`: `value_or` and `or_invoke` accept an explicit reference result type.
- `free_value_or#16`: an lvalue nullable is not always safe, since a `const&` parameter hides a temporary from `reference_or`.
- `dotfiles#2`: "How work lands" in the user-level instructions.
- `dotfiles#8`: the Markdown rule.
- `dotfiles#3` to `#7`: issues about the cloud setup script, auditing it, skills for cloud sessions, a review of actions, and Forgejo Actions.

## Outside artifacts

- The MSVC reproducer for `expected#23`: <https://godbolt.org/z/6119ans4o>.
- The stolen-referent program: <https://godbolt.org/z/9T1bacreK>, GCC 16.2, `-std=c++26 -O1`, Boost 1.90 beside Boost 1.91.
- `bemanproject/optional#92`, the issue the stolen referent came in as.
- P3861R1 and `cplusplus/papers#2465`, structural types.
- P1683R0, the survey of reference-wrapper behaviour.
- LWG 3843 (in C++23) and LWG 3688 (open when checked).
- P0146, regular void; P4270R1, `enable_borrowed_nullable`.
- Lisa Lippincott, *Balancing the Books*, C++Now 2025 keynote, slides.
- Stepanov and McJones, *Elements of Programming*; the BibTeX entry is in `expected/papers/mybiblio.bib`.

## The question for Lippincott

The email was drafted in the author's mail account and was unsent when the session ended.
The author owns it there and may have edited or sent it since; this is only what was asked.

It gives the author's reading of a right and of an immunity, then asks what the books show when the holder of an immunity is copied, offering the three readings in [decisions-as-put.md](decisions-as-put.md) and saying the author has settled on the third.
It asks whether "goes back only to its issuer" carries something the third reading loses.
It then says why it matters, which is the warrant's "a copy is as good as the original", and asks the second question: `optional<T&>` is copyable and both copies can write, which duplicates a right, so the books do not balance for code that is well defined; is that the verdict intended, or is there an entry for shared mutable access that was missed?
It links the model document and the appendix, and warns that the document is work in progress and not all written by hand.

An answer to either question bears on `loan-ledger` and on "The accounting".
