# Human Design Review Guide: `beman::expected`

**Target Audience:** Human reviewers, WG21 participants, and anyone deciding whether this code should become standard library wording.

## What This Is

A complete implementation of `std::expected` (C++26) extended to allow `T` and/or `E` to be reference types, proposed for C++29.
This is a new `expected<T&, E>` specialization for a reference value, a relaxation of the primary and `void` templates to admit a reference error `E`, and a new `unexpected<E&>` — three `expected` class templates in all, each accepting an object or reference error.
The reference semantics follow P2988 (`optional<T&>`): rebind on assignment, shallow const, dangling prevention via deleted constructors.

**File count:** 3 headers, 3,413 lines in `expected.hpp`, 19 positive test files with 688 Catch2 `TEST_CASE`s, and 59 negative compile tests.

**This guide is not a checklist.** It's a map of the decisions that shaped this code.
Some are obviously correct.
Some are defensible but debatable.
Some might be wrong.
Your job is to decide which is which.

---

## Decision 1: Three Class Templates, Reference Errors Folded In, Zero Abstraction

### What was done

The implementation provides three complete, independent `expected` class templates, plus two `unexpected` templates.
Reference *error* types are not separate specializations: each `expected` template permits `E` to be an object type *or* an lvalue reference, and stores the error as an `unexpected<E>` — which is the pointer-holding `unexpected<E&>` when `E` is a reference.
So a single `expected<T&, E>` covers both `expected<T&, E>` and `expected<T&, E&>`, and the primary covers `expected<T, E>` and `expected<T, E&>`.

| Template | Value storage | Error storage |
|----------------|-------|---------|
| `expected<T, E>` (primary) | `union { T val_; detail::error_holder<E> unex_; }` + bool | `error_holder<E>` (pointer when `E` is `E&`) |
| `expected<void, E>` | `union { detail::error_holder<E> unex_; }` + bool | `error_holder<E>` |
| `expected<T&, E>` | `union { T* val_; detail::error_holder<E> unex_; }` + bool | `error_holder<E>` |
| `unexpected<E>` | — | `E` by value |
| `unexpected<E&>` | — | `E*` |

The static assertion that used to read "`E` must not be a reference" now reads "`E` must not be an *rvalue* reference," which is the whole of what admits reference errors.
Each template is a self-contained class with its own constructors, assignment operators, observers, swap, equality, and monadic operations.
There is no shared base class, no CRTP, no mixin, no macro that generates them.

### Why this matters

The total is 3,413 lines of template code in a single header.
A factored implementation using a common base or policy template could plausibly cut this substantially.
The monadic operations alone account for 4 operations x 4 ref-qualified overloads across the three templates — dozens of method definitions that share structural similarity.

### The argument for the current approach

- Standard library implementations (libstdc++, libc++, MSVC STL) use flat specializations for `optional` and `expected`.
  Inheritance-based factoring produces incomprehensible error messages.
- Each specialization can be read and audited independently against whatever future standard wording emerges.
- When constraints differ subtly between templates (and they do — `T&` doesn't need `is_nothrow_move_constructible` checks, and a reference `E` accepts `unexpected<G>` construction only when `E` can bind to its error without dangling), a shared base must either disable features via SFINAE or push complexity into the base, which hides it rather than removing it.

### The argument against

- **Maintenance burden.** A bug in `and_then` must be fixed in three templates.
  A new monadic operation (hypothetical `or_transform`) must be added 12 times (4 overloads x 3 templates).
- **Consistency risk.** Are all three templates actually consistent, across both object and reference `E`?
  Small divergences creep in when hand-copying constraint clauses.
  The only way to verify is exhaustive side-by-side comparison.
- **Review fatigue.** A reviewer looking at 3,413 lines of structurally similar code will inevitably skim.
  The 95th `requires` clause gets less scrutiny than the 5th.

### What to decide

Is the flat structure appropriate for a reference implementation intended to validate proposed wording?
Or should this be refactored before being held up as "this is how it should look in a standard library"?

---

## Decision 2: Rebind Semantics (Not Assign-Through)

### What was done

Assignment to `expected<T&, E>` rebinds the internal pointer to point at a different object.
It does not assign through the reference to modify the original referent.

```cpp
int a = 1, b = 2;
expected<int&, int> e(a);
e = expected<int&, int>(b);  // e now points to b; a is unchanged
```

### Why this is the only defensible choice

P2988 settled this for `optional<T&>` after years of debate.
JeanHeyd Meneide's research demonstrated that assign-through semantics are a persistent source of bugs in practice, and every production optional-with-references implementation that tried assign-through was eventually abandoned or revised.
The same logic applies to `expected`.

### What to discuss anyway

- **Wrapper precedent.** `std::reference_wrapper::operator=` also rebinds.
  The remaining wrapper drawbacks are `.get()` friction, wrapper identity in generic interfaces, and adaptation before monadic callables receive `T&` directly.
- **`emplace` also rebinds.** `e.emplace(new_ref)` rebinds, which is the only sensible behavior, but it differs from `expected<T, E>::emplace(args...)` which constructs in-place.
  The name `emplace` is arguably misleading for reference types since nothing is being "emplaced" — a pointer is being reassigned.
- **Swap rebinds both sides.** Two `expected<T&, E>` objects swap their pointers, not the values they point to.
  This is consistent with rebind semantics but will surprise users who think of references as aliases.

---

## Decision 3: Shallow Const

### What was done

`const expected<T&, E>` still returns a non-const `T&` from `operator*()`.
The constness of the `expected` container does not propagate to the referent.

### Why

This matches `T* const` (const pointer to non-const T), `std::reference_wrapper`, and P2988 `optional<T&>`.
A `const expected<T&, E>` is an expected whose *binding* cannot change, not an expected whose *referent* is immutable.

### What to discuss

- **`const_cast` concerns.** If someone passes a `const expected<T&, E>&` to a function, that function can modify the referent.
  This is correct behavior, but it may violate the expectations of API designers who use `const&` parameters to express "I won't modify your data."
- **`expected<const T&, E>` exists as the alternative.** Users who want deep const must spell it.
  This is well-established in C++ but not universally known.

---

## Decision 4: `unexpected<G>` Construction for `E&` Specializations — Bind to What the `unexpected` Yields, Unless It Would Dangle

### What was done

For `expected<T, E&>`, `expected<T&, E&>`, and `expected<void, E&>`, construction and rebinding assignment from `unexpected<G>` bind `E&` to what `std::forward<Src>(u).error()` yields.
There is one overload for each value category of the `unexpected`, and each is `= delete`d when `E&` cannot bind to what that category yields without dangling.
The test is `reference_constructs_from_temporary_v<E, GF>` (Decision 5), with `GF` being `G&`, `const G&`, `G` or `const G`.

```cpp
int err = 42;
expected<int, int&> a(unexpect, err);                 // OK: unexpect_t ctor takes an lvalue
expected<int, int&> b(unexpected<int&>(err));          // OK: source holds a reference to external err
expected<int, int&> c(unexpected(42));                 // ERROR: deleted — an rvalue that owns its error
unexpected<int> u(7);
expected<int, int&> d(u);                              // OK: binds to the error inside u, an lvalue
expected<int, int&> e(unexpected(std::ref(err)));      // OK: reference_wrapper is itself a handle
```

### Why

`unexpected<G>` is not an alternative of `expected`.
It is the argument that says "this is the error", and it is held to the rule every other source is held to (rules R3, R4 and R10 of `docs/reference-semantics.md`).
An `unexpected<E&>` stores a *pointer* to an external object, so it lends in any value category.
An `unexpected<G>` for a *value* `G` owns its `G`: as an lvalue it can lend it, and as an rvalue it is on its way out and cannot.

This supersedes two earlier rules.
The original blanket deletion ("Option A") deleted *all* `unexpected<G>` construction for reference `E`.
The rule after it ("Option B") allowed a reference `G` only, which was stricter than the value side and stricter than the `unexpect` constructor: `(unexpect, std::ref(i))` was accepted and `unexpected(std::ref(i))` was deleted.
The current rule is the plan's decision [injection-payload](plan/reference-parity.md#injection-payload), of 3 December 2026.

### What to discuss

- **The lvalue case has little use.** Nobody keeps an `unexpected`.
  The case is there so that the rule has no exception, not because it is wanted.
- **The rvalue cliff.** `expected<T,E&>(unexpected<int&>(g))` works; `expected<T,E&>(unexpected(42))` does not.
  The second is still the likely FAQ, because `unexpected(x)` decays and owns a copy; the `= delete` diagnostic names it.
- **Assignment.** Rebinding assignment follows the same rule.
  Its body repoints `unex_` via `construct_at` rather than `unex_.error() = …` (which would mutate the old pointee), and copies the pointer with no move — see the move-steal hazard in Decision 11.

---

## Decision 5: Dangling Prevention via `reference_constructs_from_temporary_v`

### What was done

A `detail::reference_constructs_from_temporary_v` concept (lines 88-100 of `expected.hpp`) guards every constructor where `T&` or `E&` could bind to a temporary.
When the concept detects a dangling risk, a deleted overload with a diagnostic message catches the call.

### The subtlety

`reference_constructs_from_temporary_v<int&, int>` is **false** — a non-const lvalue reference simply cannot bind to a temporary, so the concept says "no, this doesn't construct from a temporary."
The construction fails anyway via SFINAE ("no matching function"), but the deleted overload with its nice message doesn't fire.

The deleted overload with its diagnostic fires for cases like `const int&` binding to a prvalue `int`, where `reference_constructs_from_temporary_v` is **true**.

### What to discuss

- **Two failure modes, two diagnostics.** Binding `int&` to `42` gives "no matching function."
  Binding `const int&` to `42` gives the deleted message.
  Both are correct rejections, but the user experience differs.
  The negative tests handle this with regex alternation (`"binding a temporary|no matching function"`).
  Is this acceptable or should the overload set be restructured so the diagnostic is always the deleted message?
- **Compiler support.** `reference_constructs_from_temporary_v` is a C++23 feature.
  The implementation provides a fallback (line 88-100).
  Is the fallback correct for all edge cases?
  The trait relies on compiler built-ins (`__reference_constructs_from_temporary`) when available.

---

## Decision 6: `= delete("message")` as a Diagnostic Strategy

### What was done

Every deleted operation carries a C++26 `= delete("message")` string explaining **what** is wrong and **what to do instead**:

- `"expected<T&,E>: no default constructor; T& cannot be null"`
- `"expected<T,E&>: no constructor from unexpected<G>; use (unexpect, lvalue_ref)"`
- `"expected<void,E&>: no value_or for void specialization"`

### What to discuss

- **C++26 feature.** `= delete("message")` is not available in C++23 or earlier.
  The project targets C++20 and uses a macro that emits a diagnostic message only when `__cpp_deleted_function` advertises support, otherwise spelling a plain deleted function.
- **Message quality.** Are the messages actionable?
  Do they guide the user to the correct alternative?
  Review each message for clarity and accuracy.
- **Is this the right mechanism?** An alternative is `static_assert(false, "message")` inside a constrained-away-but-still-instantiable template.
  That would work in C++23 but is arguably worse.
  The `= delete("message")` approach is cleaner and should be preferred if C++26 is truly the floor.

---

## Decision 7: `value_or` Deleted for `expected<void, E&>`

### What was done

`expected<void, E&>::value_or()` is `= delete("no value_or for void specialization")` rather than simply not being declared.

### What to discuss

- **Why not just omit it?** The primary `expected<void, E>` doesn't declare `value_or` at all (there's no value to return).
  The `void, E&` specialization explicitly deletes it.
  This inconsistency should be intentional — is it?
  Does the delete give a better error message than "no member named 'value_or'"?
- **Precedent.** Does `expected<void, E>` (the standard one) have `value_or`?
  If not, mimicking that by omission would be more consistent.

---

## Decision 8: Monadic Operations on Reference Specializations

### What was done

All four monadic operations (`and_then`, `or_else`, `transform`, `transform_error`) are provided for all three `expected` templates, with four ref-qualified overloads each (`&`, `const&`, `&&`, `const&&`), for both object and reference `E`.

For reference specializations, the callable always receives `T&` (dereferenced pointer), regardless of the expected object's own value category.
This means:

```cpp
expected<int&, int> e(x);
auto f = [](int& r) { return expected<int&, int>(r); };
std::move(e).and_then(f);  // f still gets int&, not int&&
```

### What to discuss

- **Is four ref-qualified overloads correct for reference types?** Since the stored value is a pointer, the expected object's value category doesn't affect how the referent is passed.
  All four overloads do the same thing for the value path.
  Should there be only one, or is the four-overload pattern maintained for API consistency?
- **Error forwarding for `E&` specializations.** When `and_then`'s callable is not invoked (error case), the error must be forwarded to the result.
  For `E&`, this always passes `E&` (dereferenced error pointer).
  The expected object's rvalue-ness doesn't move the error.
  Is this clearly documented?
- **Return type inference.** When `transform(f)` is called on `expected<T&, E>`, and `f` returns `U&`, does the result become `expected<U&, E>` or `expected<U, E>`?
  This depends on how `std::invoke_result_t` deduces the return type.
  Verify the tests cover this case.

---

## Decision 9: Test Architecture

### What exists

- 19 positive test files with 688 Catch2 `TEST_CASE` entries
- 59 negative compile tests (`_fail.test.cpp`) each with a `PASS_REGULAR_EXPRESSION` regex
- Separate constraint test files for primary and `T&` specializations
- Hardened precondition tests under `BEMAN_EXPECTED_HARDENED`

### Gaps to discuss

- **Reference-error constraints are distributed.** `expected<T, E&>`, `expected<T&, E&>`, and `expected<void, E&>` assertions live in their behavioral files and `expected_review_corrections.test.cpp`, rather than dedicated constraint files.
  Review both locations together.
- **Monadic constraints remain concentrated.** `expected_monadic_constraints.test.cpp` is the systematic matrix; the reference behavioral files add specialization-specific checks.
  Confirm any new monadic constraint is represented in both relevant layers.
- **Triviality is configuration-dependent.** Pointer-only `T&`/`E&` combinations have direct trait assertions.
  `expected<T&, E>` still inherits object-`E` properties, so it is not unconditionally trivial.
- **Monadic tests are embedded in general test files** rather than having dedicated `_monadic.test.cpp` files for reference specializations.
  This makes it harder to verify completeness.

### What to decide

Is the test suite sufficient for standardization review?
The positive coverage is good — every operation has basic tests.
But the systematic constraint/SFINAE testing that exists for the primary template and `expected<T&, E>` is absent for the reference-error (`E&`) configurations of the primary and `void` templates.
This gap should be closed before submitting to WG21.

---

## Decision 10: Single Header vs Multi-Header

### What exists

Everything is in `expected.hpp`.
The `unexpected.hpp` and `bad_expected_access.hpp` are separate (matching the standard's `[expected.syn]` structure), but all three `expected` templates live in one file.

### What to discuss

- **3,413 lines in one file.** This is at the boundary of manageable.
  A reviewer can `grep` and navigate, but side-by-side comparison of class-template forms requires tooling.
- **The standard doesn't mandate file structure.** But for a reference implementation intended to demonstrate proposed wording, would splitting `expected_ref.hpp` (or similar) improve reviewability?
- **Compile times.** Every translation unit that includes `expected.hpp` parses all three templates.
  For users who only need `expected<T, E>`, this is wasted work.
  The module build path (`expected.cppm`) mitigates this but is opt-in and not the default.

---

## Decision 11: Shallow Conversions Must Not Steal — the Move-Then-Deref Idiom

### What was done

Converting from a reference-holding `expected` (or `unexpected`) to a value-holding one **copies** the referent; it never moves out of it, even from an rvalue source.
Given `std::string s = "bar"; expected<std::string&, int> r{s};`, both `expected<std::string, int>{std::move(r)}` and `o = std::move(r)` leave `s == "bar"`.
The internal idiom is **move the wrapper, then access** — `*std::move(rhs)`, `std::move(rhs).error()`, `std::move(e).error()` — never **access, then move** — `std::move(*rhs)`, `std::move(rhs.error())`, `std::move(e.error())`.

### Why this matters

`std::move(*rhs)` (deref-then-move) forces an rvalue onto whatever the accessor returns.
For a reference specialization the accessor is *shallow*: it yields a reference to an **external** object the wrapper does not own, so the `std::move` steals from a caller's object that was only lent by reference.
This is the exact `boost::optional<T&>` pitfall: through Boost 1.90, `optional<string&> r{s}; optional<string> o{std::move(r)};` moved `s` out from under the caller.
It was the converting constructor that stole.
The matching assignment, `o = std::move(r)`, copied in every release that was run.
The [appendix to the model document](own-lend-give.md#appendix-the-stolen-referent) has a program to run.

`*std::move(rhs)` (move-then-deref) delegates the value-category decision to the ref-qualified accessor, which is the one place that knows ownership: deep (`T&&`) for owned values, shallow (`T&`) for references.
So genuine value moves still move; reference conversions copy.
This is the same idiom `optional<T&>` uses (`construct(*std::move(rhs))`).

### What to discuss / watch in review

- **`std::move(*x)` and `std::move(x.value()/error())` are the anti-pattern**, and they are *not* locally distinguishable by eye from the safe form — both compile, and the difference surfaces only as a moved-from referent at runtime.
  Treat every `std::move(<deref-or-accessor>)` as suspect; the safe forms wrap the whole object: `*std::move(x)`, `std::move(x).accessor()`.
- **The invariant it rests on:** rvalue accessors must stay shallow for reference specializations and deep for value ones.
  If someone makes `operator*() &&` / `error() &&` deep on a reference spec, the idiom silently breaks.
  Behavioral regression tests in `expected_review_corrections.test.cpp` cover both directions (referent survives; owned value still moves).

---

## How to Approach Your Review

When giving feedback, focus on the rationale behind these macro-level decisions rather than just line-by-line nitpicks.
Consider the following when leaving comments:

- **If something feels off:** What alternative design would you prefer, and what trade-offs does it bring?
- **If you agree with a constraint:** Did we actually implement it faithfully, or are there hidden loopholes?
- **Ergonomics:** Will standard C++ developers be able to understand the error messages and API bounds?

Please don't review this code as if it were a typical pull request.
Review it as proposed standard library wording rendered into C++.
The core question is not just "does it compile and pass tests?" — it does.
The question is: *"Should this be how `expected<T&, E>` works for every C++ programmer for the next 30 years?"*
Your human perspective and architectural judgment are exactly what we need to answer that.

---

## References & Citations

- **P2988 (`std::optional<T&>`)**: [https://wg21.link/p2988](https://wg21.link/p2988) — The baseline proposal establishing rebind semantics and shallow const for reference wrappers.
- **P3168 (Give `std::optional` Range Support)**: [https://wg21.link/p3168](https://wg21.link/p3168) — Related context by JeanHeyd Meneide on the widespread failures of assign-through semantics in practice.
- **P2573 (`= delete("should have a reason");`)**: [https://wg21.link/p2573](https://wg21.link/p2573) — The C++26 feature enabling customized diagnostic messages on deleted functions.
- **P2255 (A type trait to detect reference binding to temporary)**: [https://wg21.link/p2255](https://wg21.link/p2255) — The C++23 feature (`reference_constructs_from_temporary_v`) used for dangling reference prevention.
