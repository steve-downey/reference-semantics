# The decisions as they were put

Twice in the session the author asked to be walked through the open decisions one at a time, interview style.
Each decision was put as a question with two or three options, and the author picked one, sometimes with a note.
The decision logs record the option taken.
This file records the options beside it, because a road not taken is easy to propose again.

The rulings themselves are in `expected/docs/plan/reference-parity.md` and `overload/docs/decisions.md`, under the slugs used as headings here.
Those entries are the authority; this file is the context around them.

## In `expected`, 3 December 2026

Three decisions were answered in one line before the interview, when they were the only ones blocking work:

> 1 a, 2 b, 3 a -- I think that is the coherent set

- `borrow-error`: (a), the error side borrows from an lvalue owner as the value side does.
  The other option was that only the value side lends.
- `injection-payload`: (b), `unexpected<G>` follows the same refusal test as every other construction.
  The other option kept the reference-only rule as a stated departure.
  What prompted it: `optional<int&>` binds from an rvalue `optional<reference_wrapper<int>>`, and `expected<int, int&>` accepts `(unexpect, std::ref(i))`, so `unexpected(std::ref(i))` being refused was the odd one out.
- `thrown-error`, the slicing part: (a), accept and document.
  `expected<int, Base&>` holding a `Derived` throws a `bad_expected_access<Base>` from `value()`.

The author called these three "the coherent set".
They were chosen together and should be reconsidered together if any one is.

### alternatives

For a reference error, is the alternative `E&`, so that `expected<T&, E&>` reads as `T& + E&` and `unexpected<E&>` is only the injection, or is it `unexpected<E&>`?

- **Taken:** `E&`.
- Not taken: `unexpected<E&>` is the alternative.
  It would mean reverting the private holder and the paper's account of the injection.

### sub-lend

Does a handle lend, and does the handle's value category matter?

- **Taken:** yes, in any category.
  The loan is the owner's, so an rvalue handle is as good a source as an lvalue one, and its referent is never moved from.
  This is what `optional<T&>` does.
- Not taken: lvalue handles only.
  Simpler to state; breaks parity with `optional<T&>` and refuses returning a converted handle from a call.
- Not taken: yes, with the hazard stated in the entry and the paper, that a sub-lent handle can outlive the intermediate handle but not the owner, which no type records.
  The hazard is real and is the term of a loan; it was not rejected as false, only not chosen as the wording.

### error-on-borrow

When `expected<T&, E>` with an object `E` borrows from an lvalue `expected<U, G>` holding an error, what happens to the error?

- **Taken:** copy it.
  A lend on the value side and an Own on the error side.
  Costs: the conversion copies an `E`, and is not viable from an lvalue when `E` is move-only.
- Not taken: refuse a half lend, so that only `expected<T&, E&>` borrows from an owner.
  It would make `expected<T&, E>` from an lvalue `expected<T, E>` ill-formed.
- Not taken: copy, and have the paper state the move-only cost explicitly.

### rvalue-owning-source

`expected<const int&, E>` from an rvalue `expected<int, G>` that happens to hold an error: the value side would dangle, but there is no value.

- **Taken:** deleted, decided on types.
  The author's note: behaviour that differs on run-time state was the deciding factor for `optional<T&>` rebinding.
- Not taken: allow it with a precondition, undefined or a contract violation when the source holds the side that would be lent.

### error-storage

Is the stored error an `unexpected<E>` or something private?

- **Taken:** a private, exposition-only holder with its own subclause, `[expected.holder]`.
- Not taken: back to `unexpected<E>`, as the paper first had it.
- Not taken: the holder, described inline in the general subclause with no subclause of its own.

### noexcept-scope

Which declarations get `noexcept`?

- **Taken:** new declarations only.
  The author's note: the paper must call out, very specifically, that existing declarations are not changed, because that needs deeper analysis and motivation.
- Not taken: also strengthen the working draft's object-`E` overloads.
- Not taken: `noexcept` in the implementation only, none in the wording.

### eq-constraints

- **Taken:** as built: a conformance fix in code for the primary and `void` templates, and `[expected.ref.eq]` writes its three operators out in full with their *Constraints*.
- Not taken: `[expected.ref.eq]` as one sentence deferring to the primary template.

### thrown-error, the rest

- **Taken:** `value()` on a reference error throws `bad_expected_access<remove_cvref_t<E>>` holding a copy; the *Mandates* are on the referent type; `bad_expected_access<E&>` is ill-formed.
  The author added: flag the interplay with LWG in the paper.
- Not taken: leave `bad_expected_access<E&>` merely unused, without asserting against it.

## In `overload`, phase 17, 4 December 2026

### owning-definition

Is owning what the destructor destroys, stated on objects, with the per-alternative reading derived from it?

- **Taken:** yes, on objects.
  A wrapper owns an alternative when the wrapper object owns the object the alternative holds.
- Not taken: the destructor's reach, but defined per alternative, matching the own-lend-give table directly.
- Not taken: the destructor's reach is evidence of owning, not its definition.

How are shared owners treated in phase 17?

- **Taken:** out of the fragment, with a note that the definition needs a word for joint owning.
- Not taken: model joint owning now, with a counted owner.
- Not taken: the control block is the single owner and each `shared_ptr` a handle onto it.
  The author's own intuition, stated later the same day, is this third option; see "What owns" in [author-statements.md](author-statements.md).
  It was left out of phase 17 for scope, not because it was thought wrong.

### lending-side

Where do definitions that are not the Standard's live?

- **Taken:** a third side, `Overload/Lending/`, importing the Standard side and imported by nothing on it, with the layering lint extended.
- Not taken: on the Standard side with no citation.
- Not taken: under `Typeclass`.

### pointer-members

How does an object hold a pointer?

- **Taken:** an opaque value beside the bytes.
  It copies whole; its bytes read as indeterminate, a recorded inaccuracy.
- Not taken: a real representation, the address in bytes with provenance beside them.
  Faithful, and touches every existing proof.
- Not taken: a side table, with objects kept free of pointers.

### reference-representation

What is a literal reference in the model's state?

- **Taken:** a binding and no object: no address, no size, no rebinding, no layout entry.
- Not taken: a const pointer object.
  It unifies references with handles and gives a reference an address and a size.
- Not taken: a binding that also reserves pointer-sized storage in its holder, so layout and `sizeof` stay right.

### reference-special-cases

Which special cases are modelled beyond the first list?

- **Taken:** all three offered: a `const&` to a converted temporary, implicit move on return, and forwarding references.
- Not taken: none beyond the list.

### lending-proxy

How does the lending declaration enter the comparison of the refusal test with dangling reads?

- **Taken:** two rule sets of one checker, each compared with the hazard alone and then together.
- Not taken: one combined rule, accepted when the test passes or the source is declared lending.
- Not taken: the refusal test only, with the declaration left a semantic requirement.

### loan-ledger

What standing does the token ledger have, read from the slides and unconfirmed?

- **Taken:** build it, quarantined: a second checker that nothing outside its stage rests on.
- Not taken: defer it until the reading is confirmed.
- Not taken: build it as the foundation, with the warrant derived from it.

How is a copied mutable loan treated?

- **Taken:** shared, said outright.
  The warrant stands as written, and the ledger's rejection is a finding about the ledger.
- Not taken: a weaker warrant for a mutable loan, so that mutable copies are warranted only to refer to the same object.
- Not taken: leave it open and decide after seeing both theorems.

Later the same day the author took the third reading of a copied immunity; see "The ledger" in [author-statements.md](author-statements.md).
The three readings were:

1. The holder issues a further immunity to the copy, so the copy must go back before the original.
   C++ allows the original to be destroyed first, with the copy still good.
2. The copy is a second immunity from the owner.
   The order is free, but the owner was not party to the copy.
3. An immunity is a fact about the object.
   A copy of the handle is a second name for the one fact, nothing is posted, and the loan is out until the last name goes.

The first reading puts an order among the copies, which sits badly with the warrant's "a copy is as good as the original".
The author asked for that to be put gently when it was written up for Lippincott.

## Leanings that were not rulings

These came from the `typeclass` branch and were carried forward as leanings.

- One lending property per type, with the error side not lent by default.
  Superseded in `expected` by `borrow-error`: a wrapper that spells an alternative as a reference has said that it lends it.
- A reference result from `fmap` or `invoke`: decay by default, with a reference result as a second, named, mandated form, in the way `value_or` has `reference_or`.
  A recommendation in the typeclass decision text, never ruled on.
- The three words as operations on an alternative (copy, move, bind) and not as relations of a wrapper to what its read produces.
  The model document prefers the newer reading and narrowed the open point to say so.
