# Rebinding Reference

<!-- SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception -->

A pattern for the author of a type that refers to an object it does not own
and can be reseated to refer to another: `optional<T&>`, `expected<T&, E>`,
`unexpected<E&>`. Status: first draft, assembled from the reference-semantics
work in this repository. It is written to become a paper; the
[sources](#sources-in-this-repository) section is the only part that should
not survive that.

## Summary

A *rebinding reference* binds like a reference, assigns like a pointer, and
refuses what would dangle. A `T&` template argument to such a type asks for
that, and not for a `T&` inside.

Because it rebinds, it cannot hold a reference member; it holds a pointer,
and so every read of the referent is a function its author wrote. A
reference member would have had the right value category and constness for
nothing. An authored read has to restate them by hand, and the
`boost::optional<T&>` defect was that restatement done wrongly.

The pattern is the set of rules that restatement follows. Following them,
the author finds most decisions already made: storage, what construction
binds to and refuses, copying, assignment, constness, the value category of
the read, conversion to an owner, what the value-returning observers return,
what comparison compares, `value_type`, and whether the type lends. What is
left is whether there is an empty state, what the other side of the type is,
and the questions listed under [what is not settled](#what-is-not-settled).

## Context

The type must refer to an object it does not own, and must be reseatable:
assigning one to another changes what it refers to and leaves the referent
alone. That
second requirement is what separates it from a literal reference.

A *literal reference* is a real `T&`, as in `tuple<T&>` or a reference data
member. The language supplies its read, and assignment assigns through to
the referent. A rebinding reference is the other choice: assignment rebinds.
Once it rebinds, it cannot be a `T&` inside, since a reference cannot be
reseated, and it stores a `T*`.

The pattern is about types with reference semantics. A type with value
semantics needs none of it. For `struct { int val; }`, the language already
answers every question below: a member of object type takes the value
category and constness of the object it is read from. A member of reference
type is an lvalue whatever it is read from, with the constness of its own
type. Those two rules are owning and lending, and they come with the
language. A rebinding reference has to say them itself.

## Problem

An authored read can be wrong in a way a reference member cannot.

The defect this work started from is `boost::optional<T&>`. A wrapper bound
to an lvalue was treated as if it owned its referent: its assignment moved
from the referent, which belonged to someone else and was never the
wrapper's to give away. The same shape turned up again in beman.expected's
rvalue error access, spelled `std::move(error())`. That form is harmless
while the error cannot be a reference, and it steals the referent once it
can. The fix there was to move the holder and then ask it,
`std::move(unex).error()`, which yields `E&&` for an object `E` and `E&` for
a reference `E`.

Nothing in the type system catches this. What went wrong is that the author
answered a question about ownership, which a reference member would have
answered for them, and answered it wrongly.

## Forces

**Own, lend, give.** A wrapper stands in one of three relations to what its
read produces. It *owns* it, and may let an rvalue read be moved from. It
*lends* it: the referent is someone else's, and the read is an lvalue
whatever the wrapper's own category. Or it *gives* it: leave to move is
granted, once. `optional<T&>` lends. A hypothetical `optional<T&&>` would
give, as a pointer to an expiring value, where `optional<T&>` is an ordinary
non-owning pointer.

**A lender passes on only what it was granted.** Binding is the grant:
constructing an `optional<T&>` from an lvalue hands the wrapper leave to
refer to it, from whoever had that leave. The wrapper does not warrant "I
own"; it warrants "I pass on what I was given, and no more". Each part of
the warrant is an instance of that:

- The referent lives as long as it would have without the wrapper, and no
  longer. Destroying, moving from or assigning to the wrapper invalidates no
  reference already read from it.
- Constness narrows and never widens. A wrapper over `const T&` passes on
  reading and not writing, and converts from one over `T&`, never to it.
- A copy passes on the same leave, so a reference read from a copy is as
  good as one read from the original.
- An rvalue wrapper reads as an lvalue, because a type that does not own an
  object cannot give leave to move from it.

The warrant does not say the referent is alive, only that the wrapper does
not shorten what it was given. Nor does it promise exclusivity, or
constness beyond what was granted. A consumer gains one permission, that a
reference read from an rvalue wrapper may outlive the call, and loses one,
to move.

The `boost::optional<T&>` defect is then an escalation of privilege. An
owner may move from its object, and may give that leave away once, by
`std::move`. A wrapper bound to an lvalue was never given it. At the other
end, the deleted dangling overloads refuse a grant from a temporary, which
has nothing to back it with.

**Two facts that pull apart.** Whether a read's value may be moved from,
and whether a reference read from the wrapper may outlive the wrapper, are
different facts, and only one of them can be observed.

The first is read off the wrapper. Read it whole, as
`*std::forward<W>(w)` rather than `std::move(*w)`, and the wrapper's own
rvalue accessor decides whether the value expires with it. Generic code that
reads this way needs no case for owning types and cannot steal from a
lender.

The second cannot be read off anything. `unique_ptr<T>` reads as `T&` from
an rvalue and destroys the referent with the wrapper. So whether a type
lends has to be declared, and the default has to be that it does not. That
default must keep meaning only "a reference from this read may not outlive
an rvalue wrapper". It must never come to mean "owned, so an rvalue may be
moved from". The default is safe only because the two facts stay separate.

**A read, not a type.** Lending is a property of one read. `expected<T&, E>`
lends its value and owns its error, and `expected<T, E&>` is the reverse.
However, as C++ stands, nothing distinguishes one read of a wrapper from
another to hang a per-read property on, and an attribute would not do it
either: ignorable, and needing a good deal of reflection machinery to
consult. In practice the number of such reads is two at most, and one for
generic code, which looks at one side, as the default monad over `expected`
does. `Either` and `pair` are too special to generalize from.

**Not a pointer.** The type rebinds like a pointer, but it is no drop-in
for one. Some uses a pointer allows are errors, usually because they would
dangle.

## Solution

Store a pointer, and restate in the type's interface, rule by rule, what a
reference member would have had.

1. **Storage is a pointer.** Nothing constructs a `T` through the wrapper.
2. **Binding is as a reference binds, and never to a temporary.** The
   overloads that would dangle are deleted, not constrained away, so that
   the refusal is visible and diagnosed:

   ```cpp
   int i = 0;
   optional<int&> a = i;             // binds
   optional<const int&> b = 42;      // ill-formed: would bind a temporary
   ```

3. **Assignment rebinds, in every state.** It never assigns through.
4. **Const and value category are shallow.** `*w` is `T&` for a `const`
   wrapper and for an rvalue one. Deep `const` is spelled
   `optional<const T&>`, and converts from `optional<T&>` but not to it.
5. **Copying is sound.** A copy refers to the same object and passes on the
   same leave.
6. **Conversion to an owning wrapper copies** the referent, even from an
   rvalue wrapper. It never moves from it.
7. **Value-returning observers return values**, and `transform` wraps what
   the callable returns, a reference included.
8. **Comparison is of referents.**
9. **`value_type` is `T`.** It names what generic code would hold, and what
   that materializes has to own its storage. The reference is
   `decltype(*w)`. A member type answers one of two questions: what would I
   hold, or what would I rebind with. For the side the type is about,
   generic code asks the first, and `value_type` answers it. For a side the
   type carries, the member keeps the template argument, because the
   carrier rebinds with it: `expected<T, E&>::error_type` is `E&`, and
   `expected<U, error_type>` keeps the reference instead of copying.
10. **The type declares whether it lends, for its main read, and the default
    is that it does not.** One declaration per type, since there is nowhere
    to put a second. A type that spells another alternative as a reference
    argument, as `expected<T, E&>` does, has said that side lends. The
    declaration mirrors P4270's `enable_borrowed_nullable`, and takes its
    value where that trait is available, so the standard library has one
    mechanism for it.

A consumer then follows two rules of its own. It reads a wrapper whole and
takes what the wrapper yields, never adding an rvalue cast to the result.
And it lets a reference out of a call only for a read the wrapper declared
it lends.

## Consequences

The author has few decisions left. The rules above settle every item in the
[summary](#summary) list. What remains is whether the type has an empty
state, what its other side is, if it has one, and the items under
[what is not settled](#what-is-not-settled). That count has not yet been
checked against a type written from the rules. It is read off two that were
written before them, `optional<T&>` and `expected<T&, E>`. Where those two
differ, the working assumption is that the difference is an accident: none
deliberate is known, and many accidental ones have been found.

Consumers need no case for owning types. Reading the wrapper whole is the
value-category rule, and it gives the right answer for an owner and for a
lender alike.

The default costs a copy. A wrapper that does not declare that it lends
gets a copy wherever a reference would have been sound. That is the price
of a default that cannot steal.

The type is not a pointer. Some uses a pointer allows are errors, usually
because they would dangle, so code written against a pointer does not
always port.

## Known uses

- `optional<T&>`, in beman.optional, the model of P2988 and the reviewed
  design. Where the libraries below differ from it, it is the default.
- `expected<T&, E>`, `expected<T, E&>` and `unexpected<E&>`, in
  beman.expected, which is aligning with `optional<T&>`.
- By degrees, `reference_wrapper`, `span` and `function_ref`.

The class is wider than the types spelled with `T&`. Pointers, the smart
pointers, `span` and `reference_wrapper` all have an authored read.
Rebinding is the usual reason a type has one, not the definition: a proxy
that assigns through and still stores a pointer has an authored read too.

## Related patterns

- **Literal reference.** `tuple<T&>` and reference members. The language
  supplies the read and assignment assigns through. This is the pattern a
  rebinding reference is not.
- **Borrowed nullable**, from P4270, *Free Value Or Else*.
  `enable_borrowed_nullable<W>` is `false` by default and `true` for `T*`,
  `optional<T&>` and `expected<T&, E>`. `borrowed_nullable` follows the
  pattern of `borrowed_range`. It is the lending declaration of rule 10,
  stated as a standard trait.

## What is not settled

- **A mutable lender that can be copied.** It is what `optional<T&>` is,
  and the one part of the warrant with no accounting behind it (see the
  correspondence below).
- **A wrapper over `T&&`.** It would give and not lend. Giving differs from
  lending in the two places the warrant is specific: leave to move is
  granted, and it is granted once, so a copy is not as good as the original.
  Whether such a wrapper may be copied at all is open. The standard's two
  precedents for the read disagree: `move_iterator` yields `T&&` whatever
  its own value category, and `tuple<T&&>` yields `T&` from an lvalue tuple
  and `T&&` from an rvalue one. There is still no coherent account of
  `optional<T&&>`, should it ever exist.
- **Which decisions the rules make and which they leave.** Nobody has gone
  through `optional<T&>` and `expected<T&, E>` sorting them. Under the
  working assumption above, every item that turns up is an error to find in
  one type or the other.

## Readings not yet confirmed

These are notes made while the material was worked out, marked in the log as
readings to be confirmed. They are kept here so the draft does not lose
them, and are not part of the pattern until confirmed.

- **Lippincott's accounting.** Lisa Lippincott, *Balancing the Books*,
  C++Now 2025 keynote, read from the slides only. An object has three
  tokens, for its value, its lifetime and its storage, and a token is a
  *right* or an *immunity*, in Hohfeld's sense. The reading: the two facts
  above are two of her columns, value and lifetime. Owning is holding the
  right; lending is issuing an immunity, and a lender that does not own is
  the holder of an immunity issuing a further one. Giving is a transfer of
  the value token not matched by one back. The `boost::optional<T&>` defect
  is a debit with no credit. Where it does not fit: an immunity cannot
  request change, so it is the read-only loan, `optional<const T&>`. A
  mutable loan is the right itself, which cannot be duplicated, and
  `optional<T&>` is copyable. So the warrant as written describes what C++
  lenders do, and the read-only half is the half with an accounting behind
  it.
- **Destructive move.** Steve: destructive move would have made this more
  coherent, though it had its own problems being retrofitted into the
  language. The notes on it: C++'s move transfers the value and leaves
  lifetime and storage with the source, which is why the ledger needs three
  tokens. A destructive move would carry value and lifetime together, so a
  wrapper over `T&&` would mean a right to be used exactly once, and would
  be move-only. It is sound only on something owned by name, and every
  rebinding reference is on the other side of that line.

## Sources in this repository

The material was worked out in the decision log and the reference-semantics
plan, and is indexed under
[rebinding-reference-rules](transpose/decisions.md#rebinding-reference-rules).
The entries it draws on:

- The model's rules: the plan's
  [model section](coordination/reference-semantics-plan.md#the-model), and
  [`reference_model.test.cpp`](../tests/beman/transpose/reference_model.test.cpp),
  which asserts them against the vendored libraries.
- Own, lend and give; the warrant; one property per type; the scope; the
  grant; Lippincott; destructive move: the 2026-12-01 entries under
  [context-family-keying](transpose/decisions.md#context-family-keying).
- The two facts, and P4270:
  [context-family-keying](transpose/decisions.md#context-family-keying), the
  P4270 entry, and the plan's
  [shallow-move](coordination/reference-semantics-plan.md#shallow-move)
  stage.
- `value_type` against `error_type`, and the wrapper over `T&&`:
  [reference-error-grade](transpose/decisions.md#reference-error-grade).
- Differences between the two known uses taken as accidents:
  [model-disagreement](coordination/reference-semantics-plan.md#model-disagreement).
