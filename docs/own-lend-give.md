# Own, lend, give: a model for reference wrappers

**Status:** draft, 2 December 2026, corrected and extended 3 and 4 December.
Partly worked out.
The sections from [Unit](#unit) to [For a typeclass](#for-a-typeclass) carry the model past `expected`, and are less settled than what comes before them.
What is not settled is listed under [Open points](#open-points).
**Used by:** [`docs/plan/reference-parity.md`](plan/reference-parity.md).
Its rules R1 to R10 are read off this model.
**Checked at:** beman.expected `860e981`, beman.optional `a3cfc75`, GCC 13.3 at C++23, and libstdc++ 13.3 for the standard library's own types.
The observations are under [Evidence](#evidence).

## Why a model

`optional<T&>` and `expected<T&, E>` were each specified as overload sets.
Comparing the overload sets ([#128](https://github.com/bemanproject/expected/issues/128)) finds where they differ.
It does not say which of the two is right.
It has nothing to say about the error side of `expected`, which `optional` does not have.
A model says what each overload is for, so a missing one is visibly missing, and it gives the error side something to be checked against.

## The sum reading

A wrapper is a sum of alternatives.
Each alternative is one of three kinds.

- *Owned*: an object type `X`.
  The wrapper holds an `X`.
- *Lent*: a reference type `X&`.
  The wrapper holds a pointer to an `X` that something else owns.
  The wrapper is a *handle* on that side.
- *Unit*: nothing to hold.
  `nullopt`, or the value side of `expected<void, E>`.

| Type | Reading |
| --- | --- |
| `optional<T>` | `T + 1` |
| `optional<T&>` | `T& + 1` |
| `expected<T, E>` | `T + E` |
| `expected<T&, E>` | `T& + E` |
| `expected<T, E&>` | `T + E&` |
| `expected<T&, E&>` | `T& + E&` |
| `expected<void, E>` | `1 + E` |
| `expected<void, E&>` | `1 + E&` |

`+` is notation.
The standard has no sum type whose alternatives can be rebindable references.
`variant<T&>` would be it, and when it exists these rules should be its rules, with `optional` and `expected` as instances.
[`variant`](#variant) says what it adds.

Three things to take from the table.

- A wrapper is not an owner or a handle as a whole.
  `expected<T&, E>` is a handle on the value side and an owner on the error side.
  Every rule below is stated per alternative.
- `expected<void, E&>` is `1 + E&`, which is `optional<E&>` with the bias the other way round.
  So the error side has an `optional` precedent after all, and it can be compared directly.
- The alternatives of `expected<T&, E&>` are `T&` and `E&`.
  They are not `T&` and `unexpected<E&>`.
  `unexpected` is an injection.
  See [The bias and the injection](#the-bias-and-the-injection).

A lent alternative is stored as a pointer, `T* val` in `[expected.ref]`, because it rebinds.
`X&` is the type of the alternative in the model and what the observers yield.
It is not the type of a member.

`expected` is not an either.
Three things about it are not a sum's: the bias, the injection, and the exit by exception.
They are in [Where `expected` is not a sum](#where-expected-is-not-a-sum).

## Three operations

Between a source alternative and a target alternative of the same position there are three operations.

- **Own.** The target ends with an `X` of its own, made from the source's `X` by copying.
  The source is not disturbed.
- **Give.** The target ends with the source's `X`, by moving.
  Only an owner can give, and only when it is on its way out, which is what being an rvalue says.
- **Lend.** The target refers to the source's `X`.
  Nothing is copied or moved.
  The `X` stays where it is and stays the owner's.

Which one happens is decided by the kind of the source alternative, the value category of the source wrapper, and the kind of the target alternative.

| Source alternative | Target owned, `X` | Target lent, `X&` |
| --- | --- | --- |
| owned, wrapper an lvalue | Own (copy) | Lend |
| owned, wrapper an rvalue | Give (move) | refused |
| lent, wrapper in any category | Own (copy, never move) | Lend (the loan is passed on) |

What the table says, a row or a column at a time.

- **Only an owner gives.** An rvalue handle gives nothing, because the `X` is not its to give.
  Converting a handle to an owner copies.
  This is the [`boost::optional<T&>` pitfall](#appendix-the-stolen-referent) stated as a rule, and D4280's "An rvalue `expected` must not let its referent be stolen".
- **An owner on its way out cannot lend.** It can only give.
  A loan from an rvalue owner would outlive the owner, so it is refused, and refused as a deleted overload so that a worse candidate cannot win.
- **The right to lend passes on.** In common English a borrower cannot lend.
  Here it can, because a loan is not exclusive and what is lent on is the owner's `X`, not anything of the handle's.
  The term of the loan is still the owner's.
  So the value category of a handle decides nothing, and `const` on a handle is shallow.
  A handle can pass on fewer rights (`const X&` from `X&`) and never more.
- **A handle never owns by accident.** The only way from a lent alternative to an owned one is a copy that the target type asks for.

The table is per alternative.
A conversion between two `expected` types applies it once on the value side and once on the error side, and the two cells need not be the same operation.

The three are not a wrapper's invention.
There are three things to do with one object: copy it, move it, bind a reference to it.
Own, Give and Lend are those three done to whichever alternative the wrapper holds.
That is why the table needs no row for the wrapper itself, and it is what a typeclass has to be able to say ([For a typeclass](#for-a-typeclass)).

## One mechanism: ask the accessor

Each alternative has a ref-qualified accessor, `*w` on the value side and `w.error()` on the error side.
Forward the source wrapper and ask.

| Alternative | `w` is `W&` | `const W&` | `W&&` | `const W&&` |
| --- | --- | --- | --- | --- |
| owned `X` | `X&` | `const X&` | `X&&` | `const X&&` |
| lent `X&` | `X&` | `X&` | `X&` | `X&` |

The whole table of operations is then two sentences and a caution.

- A target owned alternative is direct-non-list-initialized from what the accessor yields.
  An lvalue copies, an rvalue moves, and a lent source always yields an lvalue, so it always copies.
  A `const` rvalue owner yields `const X&&`, which copies: it is on its way out and still cannot give.
- A target lent alternative binds to what the accessor yields, and is refused when its source would be a temporary.

The caution is how the refusal is tested.
It is not `reference_constructs_from_temporary_v` on the type the accessor yields.
For an owner that is an rvalue the accessor yields `X&&`, an xvalue.
Binding `const X&` to an xvalue materializes nothing, so the trait is `false` there and nothing would be refused.
The type to test is the source alternative's template argument `A`, qualified as the source wrapper is, with an rvalue written as a prvalue.

| | `W&` | `const W&` | `W&&` | `const W&&` |
| --- | --- | --- | --- | --- |
| type tested | `A&` | `const A&` | `A` | `const A` |
| `A` owned, `X` | `X&` | `const X&` | `X` | `const X` |
| `A` lent, `X&` | `X&` | `X&` | `X&` | `X&` |

The target is refused when `reference_constructs_from_temporary_v<Target, tested>` holds.
An owned source on its way out is tested as a prvalue, and a prvalue is a temporary.
A lent source collapses to `X&` in every column and never is one.

That is why the internal idiom is move the wrapper, then access: `*std::move(rhs)`, `std::move(rhs).error()`.
Access then move, `std::move(*rhs)`, skips the accessor, which is the one place that knows whether the alternative is owned.

This is how `optional<T&>` writes it.
Its converting constructors take `optional<U>` for any `U` and test `U&`, `const U&`, `U` and `const U`.
With `U = V&` all four are `V&`, so one overload set serves owners and handles, and the handle's category and `const` drop out.

The test is on types, so it sees through an owned alternative that is itself a handle.
`optional<int&>` binds from an rvalue `optional<reference_wrapper<int>>`.
The blind spot is a type whose conversion returns a reference into itself.
The trait cannot see that.

## What the language can say

The three operations are not equally well written down in C++.
A parameter type can announce that its source is on its way out, and it can make an offer.
It does the two unevenly.

| Form | Departure | Offer |
| --- | --- | --- |
| `X&&` | announced | to give |
| `const X&&` | announced | none |
| `X&`, `const X&` | not announced, and `const X&` accepts one | none |

**Give is nearly a type.** `X&&` is an offer to give, and `std::move` is how one is made.
It is only an offer.
The callee may decline it, and the object stays behind either way, to be destroyed by its owner.
For a lent alternative the offer is void, because the accessor yields `X&` whatever the handle is.

**Lend has no type.** An offer to lend an `X` implies an `X&`.
An `X&` is not an offer to lend.
It may be an alias, an in-out parameter, access for the length of a call, or something the callee keeps, and only the last is a loan.
The term of the loan appears nowhere in the signature.
`const X&` is further from it still, since it binds to a temporary.
So a lend is said in two other ways.
By convention: the constructor of a handle keeps what it is given.
And by proxy: the value category of the source stands in for whether the source will still be there.
The deleted twins are that proxy written out.
It errs toward refusal, and the loan to a parameter under [Instances already in the library](#instances-already-in-the-library) is what it refuses wrongly.

**`const X&&` announces a departure and offers nothing.** `std::move` of a `const X` is a `const X&&`.
That does not bind to `X&&`, so it selects the copy constructor, and no `static_cast` removes the `const`.
An expiring object that cannot be modified can only be copied, which is why a `const` rvalue owner cannot give.

What the form is good for is refusing.
It says "on its way out" without "may be taken from", and that is the one thing a lend has to know.
Leave the `const W&&` overload out of a lend set and a `const` rvalue owner binds to the `const W&` constructor, so the loan is made from an object that is about to go.
For an owned source, the `const&&` constructor of `optional<T&>` has no job except to be the deleted one.
Elsewhere in the library the form mostly has the same two roles.
It passes the qualification along, as the fourth accessor and the fourth converting constructor do, or it is a deleted overload, as for `ref`, `cref` and `as_const`.

## What a lender warrants

Lend has no type, so that an alternative is lent is something the author of the wrapper certifies.
"Warrant" is meant in that sense: an assurance that a fact about the type is true, not a promise of an outcome.
The point of it is where the fault lies.
If the author warrants a fact and it is false, what breaks is the author's fault, and not the fault of the code that relied on it.
A consumer that checks the declaration and then keeps a reference has done all that can be asked of it.
These are the facts, for every value of the type.

- **The referent's lifetime is not the wrapper's.** Destroying the wrapper, moving from it or assigning to it invalidates no reference already read from it.
- **A copy is as good as the original.** A reference read from a copy of the wrapper is the one the original would have yielded.
  That holds for a mutable referent too: a mutable loan is shared.
- **An rvalue reads as an lvalue.** A wrapper that does not own an object cannot give leave to move from it.

It does not warrant that the referent is alive, only that the wrapper does not shorten what it was given.
A referent that dies under a sound handle is the fault of whoever made the loan, not of the type.
It does not warrant exclusivity.
It does not warrant constness.

A consumer gains one permission and loses one.
A reference read from an rvalue wrapper may outlive the call.
It may not be moved from.

The facts are true or false one alternative at a time, like everything else here.
For `expected<T&, E>` they are true of the value side and not of the error side, and for `expected<T, E&>` the reverse.
Declaring them is another matter: a type declares once, for its principal read, or not at all ([Two facts, kept apart](#two-facts-kept-apart)).

### What owns

The model says "owner" throughout and has not said what owning is.
Steve's account, 4 December 2026, offered as a start and not a ruling.

- A `T` owns itself.
- A `T` owns its members, whatever they are.
  A member that is a wrapper, a pointer or a reference is tied to the `T` like any other.
- Perhaps: what a `T` owns is what its destructor destroys.
- Refined the same day: a type owns the things its destructor always destroys.
  That is an as-if rule.
  Real code destroys conditionally, and for the cases that are not broken an object can be invented that does own.

What that gives, read against the rest of this document.

- **A handle owns its pointer and not the referent.** The destructor of `optional<T&>` ends the pointer and leaves the `T` alone.
  Copying, moving and assigning a handle act on what it owns, which is R1.
- **Owning through an indirection is still owning.** The destructors of `unique_ptr<T>`, `indirect<T>` and `vector<T>` destroy objects that are not members.
  So "its members" is too narrow and "what the destructor destroys" is not.
  It is the remark under [Instances already in the library](#instances-already-in-the-library): what makes an alternative lent is who owns the object, and not how the wrapper stores it.
- **It is the first line of the warrant, turned round.** A lender warrants that its destructor does not reach the referent.
  An owner is what does.
- **It is why lending has to be declared.** What a destructor destroys is in its body and not in the type.
  `unique_ptr<T>` and `T*` hold the same member and read the same way, and differ in the destructor alone.
  That is the fact that cannot be observed in [Two facts, kept apart](#two-facts-kept-apart).
- **In the ledger it is the lifetime token.** An owner holds it.
  Give moves the value and leaves the object to be destroyed by the same owner, which is the definition applied: the giver still owns.

Where it needs care.

- **Ownership is transitive, and a loan cuts it.** A `T` owns what its members own.
  The chain stops at a lent alternative.
- **An owner inside a handle.** `optional<unique_ptr<X>&>` lends a `unique_ptr` that owns an `X`.
  Owning is said of an object, and the model asks it one alternative at a time.
- **What the Lean model has shown so far.** Two classes with one `int*` member each, one with a destructor that deletes it and one without.
  The first owns what the pointer points to and the second does not, and their members are the same.
  Owning passes through an owned owner and stops at a handle.
  A give that nulls its source leaves one owner.
  A copy leaves two, and the second destruction is a double delete.
  Each is proved on one run, in [`Overload/Lending/Owning.lean`](https://github.com/steve-downey/overload/blob/main/Overload/Lending/Owning.lean).
  "Always destroys" is a statement over every run, and no theorem makes it yet.
- **And about the literal reference.** In the model a reference is a binding and no object, so it has no address, no size and nothing to own with.
  A class with an `int&` member does not own the referent, the same as the handle.
  The two differ in assignment alone: the handle's rebinds it, and the reference's is deleted.
  A member of type `X&&` reads as an lvalue through every holder, proved for every type and not on one run, so the language supplies no read that gives.
  The rules about references that follow from no account of what one is are listed, fourteen so far, in [`Overload/Object/Reference.lean`](https://github.com/steve-downey/overload/blob/main/Overload/Object/Reference.lean), and a run records the ones it used.
- **And about temporaries.** A reference that extends a temporary owns it: the end of the reference's scope is what destroys the object.
  The same declared type, `const X&`, does three different things by where the binding is written.
  At a variable or a braced aggregate it extends.
  At a parameter, a parenthesized aggregate or a new-initializer the temporary dies with the full-expression.
  In a mem-initializer, a default member initializer or a return statement the binding is ill-formed.
  So whether a reference owns is not in its type, in [`Overload/Object/Temporaries.lean`](https://github.com/steve-downey/overload/blob/main/Overload/Object/Temporaries.lean).
- **Shared owners.** The destructor of `shared_ptr<T>` destroys the referent sometimes.
  Each one keeps the first line of the warrant, since destroying one invalidates nothing read from a copy, and none of them is the owner.
  The as-if rule gives the account: the count is the invented owner, which always destroys the referent when it goes, and each `shared_ptr` is a handle onto it.
  A conditional destruction for which no such object can be invented is the broken case.
  The Lean model built the account on 6 December 2026, and the definition holds unchanged: the count owns the pointee, and a `shared_ptr` that is not the last owns only itself and its pointer.
  The first line of the warrant holds of a `shared_ptr` only while another copy holds the count.
  A reference read through the last one does not outlive its destruction.
  So a `shared_ptr` lends while it is not the last and owns when it is, and which it is is a fact of the state and not of the type.
  Its type cannot make the claim truly, in [`Overload/Lending/Shared.lean`](https://github.com/steve-downey/overload/blob/main/Overload/Lending/Shared.lean).
- **The alternative that is not held.** A sum's destructor destroys the alternative it holds.
  It owns the storage of the others and no object there.
- **A reference member is the hard case, and the difficulty is the language's.** Steve, 4 December 2026: that a reference can be a member and its referent is not destroyed, and that it is hard to speak of the reference apart from the referent, come from references in general.
  The language did not decide what they are, so they are several things, not entirely coherently.
  A reference is not an object.
  It has no address and no size of its own, and every expression that names it means the referent.
  So "a `T` owns its reference member" has nothing to point at, where "a handle owns its pointer" does.
  And a reference does not even keep to one side of the definition: a `const X&` bound to a temporary, as a local or as a member of an aggregate, extends its lifetime, and the temporary is destroyed when the reference goes.
  That reference owns.
  One bound to an lvalue does not, and the type is the same.
  Steve on lifetime extension: it is a pragmatic choice, and everything was worse without it, but it is not well founded.
  It is one more special case because references are magic.
  A rebinding reference is the part of this that can be stated, because what it holds is an object.
- **Nothing owns a temporary by name.** The full-expression destroys it.
  That is the owner on its way out, and the reason it can give and cannot lend.

### Two facts, kept apart

There are two things to know about what an accessor yields, and they are found out in different ways.

- **Whether the `X` may be moved from.** This is read off the wrapper: forward it and ask the accessor ([One mechanism](#one-mechanism-ask-the-accessor)).
  It can be observed.
- **Whether a reference to the `X` may outlive the wrapper.** This cannot be observed.
  `unique_ptr<T>` reads as `T&` from an rvalue, and destroys the referent on its way out.
  So it has to be declared, and the default is that it may not.

A wrapper that declares it lends must read as an lvalue from an rvalue.
A wrapper that reads so has declared nothing.

"Not lent" means only that a reference from this read may not outlive an rvalue wrapper.
It never means "owned, so an rvalue may be moved from".
The default is safe because the two stay apart: a read nobody declared lets no reference out of an rvalue, and `std::move(w).error()` on a reference error still yields `E&`, so nothing is stolen either.
The cost of the default is a copy where a reference would have been sound.

This is the blind spot of [One mechanism](#one-mechanism-ask-the-accessor) seen from both sides.
`reference_constructs_from_temporary_v` cannot see a class that refers elsewhere.
The accessor cannot see a class that owns through an indirection.
Both need the type to say.

A type declares that it lends for its principal read, or not at all.
The declaration is written in a trait: `enable_borrowed_range`, or P4270's `enable_borrowed_nullable`.
It is one fact per type, and it has to be true in every state of the type.

- **Zero, one or all.** `variant` is the test, and which alternative it holds is a fact of the state.
  `variant<A&, B>` cannot make the claim truly.
  A read that can yield any of several alternatives, as `visit` does, lends only when all of them are lent.
- **A reference template argument is not a declaration.** It is what the type's own constructors look at, in R3's test, and they can look at each side.
  The plan's [borrow-error](plan/reference-parity.md#borrow-error), that both sides of `expected` lend, is a statement about those constructors.
- **Another side is reached by an adapter.** For `expected<T&, E>` the declaration speaks for `*e` and is silent on `error()`.
  An adapter that makes the error the principal read is a type with its own declaration.

A generic consumer knows a wrapper through `*` and `bool`, so it sees one read and needs one fact.

### A lender passes on only what it was granted

A handle lends what it does not own.
It can because it was granted that: binding is the grant.
Constructing an `optional<T&>` from an lvalue hands the handle leave to refer to it, from whoever had that leave.
So the warrant is not "I own".
It is "I pass on what I was given, and no more", and each part of it is that sentence again.

- **Lifetime is inherited and not extended.** The referent lives as long as it would have without the handle.
- **Constness narrows only.** A handle over `const X&` passes on reading and not writing.
  It converts from one over `X&` and never to it.
- **A copy passes on the same leave.** That is why copying a handle is sound, by induction on how it was made, and why the right to lend passes on in the [table](#three-operations).

The two refusals in the table are the two ends of this.

- **Giving from a handle is an escalation.** An owner may move from its object, and may give that leave away once, with `std::move`.
  A handle bound to an lvalue was never given it.
  `boost::optional<T&>` used it anyway, as the [appendix](#appendix-the-stolen-referent) shows.
- **A deleted twin refuses a grant from a temporary.** A temporary has nothing to back the grant with.

### The accounting

Lisa Lippincott's *Balancing the Books* (C++Now 2025 keynote) keeps a ledger for the same things.
Steve was at the talk.
The account here is taken from the slides, which Steve trusts over recollection and handwritten notes, and there is no recording.
The correspondence below is a reading that has not been checked with her.
Its account of a right and of an immunity, and its row for a loan passed on, are Steve's reading; the rest of the table has not been confirmed by Steve.

An object has three tokens, for its value, its lifetime and its storage.
A token is held in one of two ways.
A *right* prevents change by others, cannot be duplicated, can be transferred, and is what is handed in to ask for a change.
An *immunity* prevents change, is not valid for asking for one, goes back only to its issuer, and may issue further immunities.
A function interface says which tokens cross the call, and a path whose ledger does not balance is an error path.

| The model | The books |
| --- | --- |
| an owned alternative | the wrapper holds the right |
| Lend, read-only | an immunity is issued |
| a loan passed on | another name for the one immunity; no further one is issued |
| Give | the value token is transferred; lifetime and storage stay |
| may it be moved from | who holds the value token |
| may a reference outlive the wrapper | the lifetime token |
| the declaration, per type | `transfer_reference result = a`, per function |

A loan is passed on by copying the handle.
The talk lets the holder of an immunity issue a further one, and an earlier reading here booked the copy that way.
It put an order on the copies that C++ does not have, and Steve dropped it on 4 December 2026 for the reading of [Values and places](#values-and-places): one immunity for the loan, and each copy a name for it.

Give leaves the lifetime and storage tokens with the owner, who still destroys the object.
The [`boost::optional<T&>` defect](#appendix-the-stolen-referent) is a debit with no credit: a value token spent by something that held only an immunity.

Where it does not fit.
An immunity is the read-only loan, `optional<const T&>`.
A mutable loan is the right itself, transferred and handed back, and a right cannot be duplicated.
`optional<T&>` is copyable, and "a copy is as good as the original" is the second line of the warrant.
For a mutable referent that is what the books would not balance.
So the warrant describes what C++ lenders do, and only its read-only half has an accounting behind it.

A reference read from a lender is a second place it does not fit.
To the warrant it is another name of the loan, good after the handle it came from is gone.
To the books it is an action of the handle, so a read through it after the handle ends is a read by a name that holds nothing, and the run is defined.
Counting the reference as a name of its own would make it a copy, and for a mutable loan a copy duplicates a right.
See [Open points](#open-points).

Destructive move would have made this more coherent.
The move C++ has transfers the value and leaves lifetime and storage with the source, which is why one object needs three tokens.
A destructive move would carry value and lifetime together.
Give would be the whole right changing hands, a wrapper over `X&&` would mean a right to be used exactly once, and moving out through a handle would not compile.
It is unsound through a reference or a pointer, where the owner's scope still expects to destroy the referent, and every handle is on that side.

### What the Lean model says of it

The warrant, the refusal test and the ledger are each built in steve-downey/overload, on runs of its object model.
Every result below is a theorem about particular traces, in [`Overload/Lending/`](https://github.com/steve-downey/overload/blob/main/Overload/Lending).

- **The fault is with the claim.** A consumer that reads from a wrapper, lets the wrapper go, and uses what it read is one trace.
  With a handle and a true claim it is defined.
  With the `unique_ptr` shape and the same claim it reads released storage, and the consumer's trace is the same, operation for operation.
  With no claim the rule refuses both.
  The two classes have the same members and the same read, so the first line of the warrant has to be declared: nothing that can be seen of the type decides it.
- **The refusal test is not sound.** It accepts four lends that dangle: the owner's block ends before the handle's; the owner's alternative changes while lent; a `const&` parameter binds a temporary and a handle made from the parameter is returned; a handle returned by value into storage that is gone.
- **And not complete.** It refuses the loan to a parameter from a temporary, read within the call, and the lent unit.
- **The term is in no type.** The rvalue owner whose handle outlives it and the loan to a parameter have the same target, source wrapper, template argument and value category.
  One run is undefined and the other is defined.
  No rule on those four can be right about both.
- **The argument and not the accessor.** The caution of [One mechanism](#one-mechanism-ask-the-accessor) is a theorem: asked of the type the accessor yields, the trait refuses nothing, and the rvalue owner it lets through dangles.
- **The blind spot.** A class that converts to a reference into itself and a handle that converts to a reference to its referent both declare `operator X&()`.
  The trait answers the same for both.
  One lend dangles and the other does not.
- **The declaration is a different rule.** Asked before a reference leaves an rvalue, it refuses the class that converts into itself, which the trait cannot see, and accepts an lvalue whose binding converts, which the trait refuses.
  Asking both refuses what either refuses and no more.
  The handle returned by value passes both, and the declaration is true of it: it says the referent's lifetime is not the wrapper's, and not that the referent is alive.
- **The ledger is told the term.** Entries are written beside the operations by hand, and they say when a loan goes back.
  Booked that way, read-only loans balance, the four lends above do not, and the loan to a parameter does.
  A copied mutable loan does not balance and its run is defined, as expected.
  A copied read-only loan is one loan under two names.
  The names go back in any order and the loan is out until the last one does.
  That is the reading of [Values and places](#values-and-places), which Steve took on 4 December 2026.
  An earlier one had the copy issued by the handle copied, so that the original could not go back first, though dropping it first is defined.
  It is dropped, and whether it or this one is what the talk means is a question for its author.

Phase 18 of the Lean plan, built on 6 December 2026, takes the term from the run, in [`Overload/Lending/LoanTerm.lean`](https://github.com/steve-downey/overload/blob/main/Overload/Lending/LoanTerm.lean) and beside it.

- **The machine writes the books.** A loan is read off each state, and the ledger audits what the run posts, unchanged.
  Beside which names are handles and which assignments move, both in a program's text, the hand supplies only the claim.
  On every trace booked by hand above, the derived books balance exactly when the hand-written ones do, and refuse the same four lends.
  A false claim shows: the `unique_ptr` shape claimed as a lender destroys its referent under its own loan.
- **The books and the warrant disagree about a reference read from a lender.** The books charge it to the handle it came from, and refuse a read through it once that handle is gone, though the run is defined.
  The second place the accounting does not fit, under [The accounting](#the-accounting).
- **`shared_ptr` does not lend under the warrant as stated.** Under [What owns](#what-owns).
  Claimed, its books fail when the last copy is destroyed alone, as the `unique_ptr` shape's do.
- **The first line holds of the model's handle over every run of a grammar.** This one is a theorem by induction and not about particular traces.
  The grammar is make, copy, assign, move, read and destroy, with operations that touch neither the referent nor its storage between them.
  It leaves out everything that ends a lifetime or reuses storage but the end of a block, `delete` and `memcpy` among them; a write through a pointer; a handle onto any other object; calls of other functions; and references.
  It is said of the model's handle only, and the `unique_ptr` shape fails it.
  For any other type the first line is still a claim.
- **The trait sees a conversion between scalar types.** `reference_constructs_from_temporary_v<const long&, int>` is true, because the binding is to a converted temporary.
  On every pairing of `int`, `long` and `bool` the trait is true exactly when the machine's binding makes a temporary, and GCC and Clang agree with the model on all 218 emitted cases.
  What it still cannot see is how long that temporary lives, which the place the binding is written decides.

### Values and places

Steve, thinking aloud, 4 December 2026, on why a copied handle sits badly in the ledger.
Not a settled position, but for one thing drawn from it: the reading of a copied immunity, which Steve took the same day and which is marked below.

Copy is the strange operation.
The value 5 is never created or destroyed.
An `int` that has the value 5 is in a sense a reference to a member of the class of ints, in the sense the word had before C++ took it, and the machine spells that reference `0x5`.
Destruction matters when a resource is involved, memory most often, because the world is finite.
An object with no resource has a name already: trivial.
How many 5s are there?
The reasonable answers are one or uncountably many, and one may be the more tractable.

The model lives, perhaps uncomfortably, between objects of classes that always exist and the abstract machine of C++, which models a physical one.
It is lowered to code, and the lowering is not an isomorphism.
Code may hold less than the model said, and code may be wrong, which is one of the main reasons to have a model: to rule that some code is incorrect.
In correct code a destructor models what a type owns.
Reading ownership back from a destructor assumes the code is correct.

What follows was drawn from that in the same session and has not been confirmed.

- **An object is a place.** With one 5, an `int` object is a place that denotes it.
  Values are not copied; a copy is a second place denoting the same value.
  Storage, lifetime and destruction are all about places.
  The machine's answer is the other one, a 5 in every object's bytes, and C++ carries both as value and object representation.
- **A handle is a value type whose values are places.** There is one "the place `x`", as there is one 5, and a copy of a handle is a second place denoting it.
  That is the second line of the warrant with no special pleading.
  The one difference from `int`: values are immortal and places are not.
  A dangling handle is a value that outlived the place it denotes, and only a value that denotes a place can.
- **Own, lend and give are about places.** Give cannot transfer a value when there is one of it, and for `int` a move is a copy.
  It transfers the responsibility for a place.
  The three words apply where a value denotes a place, which is what [Which types need the model](#which-types-need-the-model) says from the other side.
- **An immunity is a fact and a right is a capability.** That a place keeps denoting its value is a fact, and a fact has any number of holders, in no order.
  The leave to change what a place denotes is a resource, and resources are what cannot be duplicated.
  So a copied read-only handle issues nothing in the books, where it is one more name for the loan, and a copied mutable handle stays a real disagreement, since C++ duplicates a capability there.
  Steve took this reading for the Lean ledger on 4 December 2026: one immunity for the loan, any number of handles that name it, and the loan out until the last is given back.
- **What the lowering loses.** Who owns, which code shows only in a destructor and only if it is right.
  That a pointer is a loan, which is why the warrant is declared.
  The term of a loan, since a fact about a mortal place holds for an interval and nothing in the value says which.
  The Lean results above are these three, each as a theorem.

C++ makes places first-class, with addresses, sizes and lifetimes, because the machine has nothing else, and recovers values by convention, as regular types.
The model goes the other way: values first, and a place only where a resource forces one.

Steve, later the same day, and again not settled.
Whether places and physical memory are isomorphic is not known.
The tractable answer for a model is probably that they are not.
That may leave important parts out, and every model does, which is why it is called one.

What follows was drawn from that in the session and has not been confirmed.
The Lean object model already takes the answer that they are not, and where it had to choose is the evidence.

- **Several places, one piece of memory.** An object and its first member have one address and are two places.
  The members of a union overlap.
  An array of bytes provides storage for another object.
  And over time, storage that held one object holds another, which is the place reused of [Open points](#open-points): the map from places to memory is not one-to-one once time is counted.
- **A place with no memory.** A reference, which in the model is a binding with no object, no address and no size.
  A temporary that is never materialized, and whatever the as-if rule removes.
- **Memory with no place.** Allocated storage before an object is created in it, and padding.
- **The Standard says they differ.** Two pointers with one address can be two pointer values: one past the end of an object and the start of the next, or a pointer to an object that has been replaced, which is what `std::launder` is for.
  In the Lean model a pointer holds the identity of an object and not an address, so a pointer to released storage and a pointer to an object outside its lifetime are different faults at the same address.

So a place maps to memory and is not the memory.
It has a region, an offset, an extent, a type and an interval of time, and places are told apart only by all of them together.

What that leaves out is what depends on an address being a number.

- Ordering and hashing pointers, and the round trip through an integer.
- The bytes of a pointer.
  The Lean model makes a pointer held by an object an opaque byte that copies whole and cannot be read as a number.
  That is the one point where it was forced to choose.
- The physical machine itself: exhaustion, `volatile` and memory-mapped I/O, atomics, the cache.

Whether any of these is an important part for own, lend and give is not known.
The first is the likely one, where a handle is compared or hashed by address, and it touches [which equality the laws use](#open-points).

Steve, on the order of pointers, the same day and not settled.
For pointers both orders are wanted: a partial order and a total one.
A way out might be that `void*` is special and totally ordered, and any other pointer is only partially ordered, so that some pointers with the same number are not comparable.
There are architectures where that is true of the machine, CHERI among them.
This is open research within the abstract model of C++, and it is where `std::launder` and `std::start_lifetime_as` are growing from.

What follows was drawn from that in the session and has not been confirmed.

- **The Standard has both orders already, as two relations.** The built-in `<` on pointers is partial: it is specified within one array or among the members of one object, and otherwise unspecified ([expr.rel]/4).
  `std::less<T*>` is an implementation-defined strict total order that agrees with `<` where `<` says anything ([comparisons.general]/2).
  Equality has the same seam: a pointer one past the end of one object against a pointer to another complete object is unspecified ([expr.eq]/4), which is two places and perhaps one number.
- **What is missing is a type for each.** A `T*` denotes a place, and places are partially ordered, by position within one object.
  A `void*` denotes memory, which is a number and totally ordered.
  From `T*` to `void*` is the map from places to memory, and it forgets.
  Back from `void*` to `T*` is where that map has no inverse, and that is where `std::launder` and `std::start_lifetime_as` sit: one recovers a place that is there, the other makes one.
- **C++ is not there today.** A `void*` still carries which object it came from, since converting it back gives the original.
  What is only a number is `uintptr_t`, and provenance through integers is the hard part of the research.
- **CHERI suggests three levels and not two.** A capability has an address, bounds and a tag.
  Two with one address can differ in the rest, and exact comparison tells them apart where comparison of addresses does not.
  So: place, capability, address, and `void*` may belong in the middle.
- **The Lean model has neither order.** A pointer holds the identity of an object and two are compared for identity alone.
  The partial order would come easily, since the model knows subobjects and positions.
  The total one would be over region and offset, which is where an implementation-defined choice comes in.
- **Own, lend and give need identity and not order.** Each asks only whether this is the same place.
  Order comes in through a consumer, a handle used as a key or hashed, so it stays at the edge, with [which equality the laws use](#open-points).

Steve, on raw memory, the same day and not settled.
If raw memory has to be talked about, C++ has a partial answer in the `char` types and `std::byte`.
`std::byte` is a primitive exposed as a library type, one a user cannot write.
It removes capabilities from `char`.
That is like `optional<T&>`, which removes capabilities and responsibilities from `T*`, except that a user can write `optional<T&>`.

An aside Steve is obliged to make whenever `byte` comes up, since there is always someone who has not hit the problem or not understood it.
That `std::byte` is a primitive, with the aliasing capabilities that pessimize code generation, is why there will probably have to be a `std::octet` to do I/O with.
That stands apart from this discussion.

What follows was drawn from that in the session and has not been confirmed.

- **Two primitives, each narrowed.** `unsigned char` is a number and a character, has arithmetic, can access any object and can provide storage.
  `std::byte` keeps the bitwise operations, the access and the storage, and drops being a number or a character.
  `T*` has null, rebinding, dereference, arithmetic, indexing, an order, and perhaps owns.
  `optional<T&>` keeps null, rebinding and dereference, and drops arithmetic, indexing and any responsibility to delete.
- **Why one can be written by a user and the other cannot.** `optional<T&>` only removes, and it keeps what it keeps by holding a `T*`.
  `std::byte` has to keep a capability that the language alone grants.
  An object is accessible through a glvalue of `char`, `unsigned char` or `std::byte` type and through no other unrelated type ([basic.lval]/11), and an array provides storage for another object when its elements are `unsigned char` or `std::byte` ([intro.object]/3).
  A user's `enum class : unsigned char` has the same representation and neither rule.
  So a library type can drop the capabilities of a primitive freely, and can carry one the language grants only where the rules name it.
- **A matched pair at the level of memory.** If `void*` is the address of memory, `std::byte` is its content, beside `T*` and `T` at the level of places.
- **An octet is on the value side.** A byte denotes a piece of memory, which is why it must be able to reach every object and why a write through one may change any of them.
  An octet would be a value from 0 to 255 with no claim on memory: the one 5 kind of thing.
  The problem with code generation and the distinction in the model are one fact.
  I/O wants values and is handed memory.
  `char8_t` is a small precedent: a distinct type over `unsigned char` that the access rule does not name.
- **The Lean model has this level.** Storage there is bytes, the rule of [basic.lval]/11 decides which types may read an object, and it treats `unsigned char` and `std::byte` alike where the Standard does.
  It has no octet, and no type that is a number with no memory behind it other than a value read out of a run.

Steve, on the same thing done again, the same day.
In Búzios, November 2026, a handful of library types were made structural, so that they can be constant template parameters, what used to be called non-type ones.
There is to be a way for users to mark a type, probably with an attribute, which is what implementations of the standard library are doing.
(The standard library, and not the STL, which is a small part of it.)
The bug needed fixing now, and LEWG acquiesced.
Steve voted in favor of adoption, having been strongly against while a user had no way to spell it.

What that rests on, as Steve put it afterwards.
The assurances were personal, not a commitment of EWG's.
Library implementers had exactly the concern Steve had as a proposal writer in Beman: actual compiler magic couples the development cycles of compiler and library too closely, and makes it far too easy to break customers who use a slightly different release of a standard library's headers, which is common in the wild.
So today the marker is a private, custom attribute.
That is likely the final mechanism.
Once it is public it cannot be changed or pulled, so everyone is being cautious.
Memories of how hard `std::byte` was to implement correctly linger.

The paper is P3861R1, "Pragmatic approach to standard structural types", by Corentin Jabot, dated 19 November 2026.
What it says, read from the paper:

- **The mechanism is `std::byte`'s.** The definition of a structural type gains "a class type designated as being a structural type in the library Clauses", and `basic_string_view`, `span`, `tuple`, `optional`, `optional<T&>` and `variant` are each designated.
  The paper says this gives standard types capabilities that other types cannot have, and calls itself a stop-gap until there is a design in the language.
- **Each designation states its equivalence.** Two `string_view` or `span` values are template-argument-equivalent when `data()` and `size()` are: the pointer and not the characters.
  The paper's example is two arrays that both hold `"Hello"` and give different specializations, and it remarks that the `==` of `string_view`, which compares the bytes, may or may not be sensible.
- **`optional` is given by alternative, as the sum reading has it.** Two `optional<T>` are equivalent when both are empty, or both hold a value and the values are equivalent.
  Two `optional<T&>` are equivalent when both are empty, or both hold a value and `*x` and `*y` refer to the same object or function.
  `tuple` is the same, element by element: the same object for an element of reference type, equivalent values otherwise.
  `variant` is the same index and then equivalent values.
- **So the language now has an answer to which equality.** For an owned alternative it is the value.
  For a lent one it is the place.
  That is not the `==` of `optional<T&>`, which compares referents, and it is the observational one of [State and time](#state-and-time): two handles are the same when they are the same place.

Drawn from that in the session, and not confirmed.

- **This is the case that can end either way.** A capability the language grants stays a list in the rules, as for `std::byte`, or it is given a spelling, and then a user's type can have it.
  The vote tracks that: against while it could not be spelled, in favor on the promise that it will be.
  The warrant is held to the same test, which is why lending is a declaration any author can make.
- **Not established here.** That there will be a marker for users is Steve's account, of personal assurances, and is in no paper or poll.
  The paper speaks only of a more comprehensive design to come, and three general mechanisms were polled beside it and not forwarded.
- **The attribute is the lowering done with care.** A designation in the rules needs the compiler to know the type by name, which is the coupling the implementers feared.
  An attribute in the header moves the knowledge into the library's own source, so a compiler and a header of different releases still agree.
  It is the same step as from `std::byte` to a type a user can write, taken privately first because a public spelling is permanent.
  The motivation in R1 still says `optional` and `variant` are left out, and its wording has them.

### State and time

Steve, thinking aloud, 4 December 2026.
Not a settled position.

State, and time, is still the hard problem of theory.
In most of mathematics and physics, even when the talk is of state, what is worked with is a function over time.
That is why models of object orientation have been unsatisfying to its theorists.
OO was a pragmatic model and not one from theory, and it has been unreasonably successful.
The recent work on codata is the exception.

And a place being reused is the uninitialized object problem.
It is not part of this work yet, and is noted so that it is remembered.
See [Open points](#open-points).

What follows was drawn from that in the same session and has not been confirmed.

- **The Lean model is on the mathematician's side.** Its machine has state, and no theorem is about a state.
  Every theorem is about a run, a trace, which is the function over time.
  Owning is defined by running the destructor and comparing before and after, and the hazard is a property of a run.
- **A place is a partial function of time, and its lifetime is the domain.** A handle's value names that function, and dangling is applying it outside its domain.
  5 is the constant function, total, so it never dangles and there is one of it.
- **Types are timeless, so the term of a loan cannot be in one.** The rvalue owner that dangles and the loan to a parameter that does not are two runs that differ only in when something happens.
- **The ledger does time without a clock.** Tokens turn "during this interval" into "while this is held".
  That fits the right, which is a resource.
  It strains for the immunity, which is a fact over an interval and not a thing held.
- **Ask the accessor is a definition by observation.** A wrapper is defined there by what is read from it in each of the four ways of holding it, and by nothing about how it was made.
  That is codata.
  An owner is data: made, held and destroyed, with its meaning in its destructor.
  A lender is codata: it is what its read yields.
- **A copy is as good as the original is observational equivalence.** No read tells the two apart.
  That is the equality codata comes with, and it may be why [which equality the laws use](#open-points) has been awkward: for a handle the natural equality is on observations, and a deep `==` is a different relation.
- **The first line of the warrant over every run.** The Lean work left it owed, as an induction over the operations that touch a wrapper.
  If a lender is codata it is an invariant kept by every observation, which is a coinductive statement and a different proof.

### Move, copy and regular types

Steve, thinking aloud on 5 December 2026, after the example below was first written.
Not settled.

The move C++ has is not destructive, and that was a compromise.
It means a copy is a valid move, and a common one.
What a moved-from object is, "valid but unspecified", has a correctness condition, and that condition is a warrant the author of the type must make.
It is part of the type's contract.
The model here is closely aligned with Stepanov's regular types, which `std::regular` and `std::semiregular` are also trying to model.

What was drawn from it in the session, by the assistant, and not confirmed by Steve.

- **Give has a floor and no ceiling.** Give promises the target the value.
  It promises nothing about how much the source loses, and losing nothing is allowed.
  So Own, a copy, is a valid Give, and the [table](#three-operations) orders the two by what the source is permitted to do and not by what it must.
- **A second warrant, on the owner's side.** The lender's warrant is about the referent.
  This one is about the source after a Give: which operations still have their preconditions met, and what they yield.
  The fault falls the same way.
  A consumer that uses a moved-from object only as the contract allows has done all that can be asked.
- **The two warrants meet at the handle.** A handle's move is a copy, the common case above, so its moved-from state is fully specified: it still refers.
  The warrant's third line, an rvalue reads as an lvalue, is the same fact from the reading side.
- **Regular.** Stepanov's copy makes an object equal to the original and independent of it.
  "A copy is as good as the original" is the first half, stated for handles.
  Independence is where a handle parts from an owner: two copies of a handle share a referent, so they are independent only under an equality that compares what they refer to and not the referent's value.
  That is the choice [which equality the laws use](#open-points) leaves open, and [State and time](#state-and-time) reaches the same place from observation.
- **Destructive move.** [The accounting](#the-accounting) says a destructive move would have been more coherent.
  Under it a copy would not be a valid move, and there would be no moved-from state to warrant.

### An example away from the language

For intuition, and no part of the argument.
It came up on 5 December 2026 while this document was being written.

A draft email was written in a session with an AI agent.
The session saved it to a mail service.
The author edited it there, and later asked the agent to change a link in it, adding: always assume the draft was edited outside this session.
The author's reading, in the model's terms: the session owned the draft, gave it to the mail service, and now has to ask the service to lend it.

What follows was drawn out in the session, by the assistant, and not confirmed by the author.

- **Own.** While the draft was being written it existed in the session and nowhere else.
  The session decided what it said and whether it lasted.
- **Give.** Saving it to the service handed that over.
  The service's copy is the draft from then on, and the service decides when it ends, by sending or deleting.
  What the session kept is in the state a moved-from object is in: still there, still readable, and no longer the thing.
  It kept its text exactly, and that is a give all the same.
  C++ move is not destructive, so a copy is a valid move, and a common one.
- **Lend.** To work on the draft again the session asks the owner for it.
  Each read is a new loan, of the draft as it is now.
- **The identifier is the handle.** The service returned one when it took the draft.
  It is a value, it copies freely, and what it denotes is a place.
  If the draft is deleted the identifier dangles: a value that outlived its place.
- **The text the session wrote is a copy of a value.** It never dangles, and after an edit at the owner it is not what the place denotes.
  Treating it as the draft is the mistake the instruction rules out.
  The draft is what a read yields now, which is [ask the accessor](#one-mechanism-ask-the-accessor) and the [definition by observation](#state-and-time).
- **The loan is not exclusive.** The owner goes on editing between the session's reads.
  That is the warrant's "it does not warrant exclusivity", and in [the books](#the-accounting) it is a loan with no immunity issued.
  "Always assume it was edited" is the borrower being told so.
- **A borrower does not give.** Sending ends the draft and passes its contents to someone else.
  That is the owner's operation.
- **A write goes through a mutable loan and can do more than it was asked.** The service replaces the whole body on an update.
  The update that changed the link also discarded the formatted version the service had made of the text.
  The change asked for was made, and so was one that was not.

Where it does not fit.
Nothing is checked by a type or declared by an author, and the service would let the session send or delete.
The loan is kept by instruction alone, which is the position a C++ lender is in without the warrant.

### Which types need the model

Own, lend and give are questions about types with rebinding reference semantics.
A type with value semantics needs none of the three words.
The language already answers for a data member: a member of object type takes the value category and the constness of the object it is read from, and a member of reference type is an lvalue whatever it is read from.
That holds for an `X&&` member too, so the language has an answer for owning and for lending, and none for giving.

- A **literal reference** is a real `X&`: a reference member, an element of `tuple<X&>`.
  The language supplies the read, and assignment assigns through.
- A **rebinding reference** binds like a reference, assigns like a pointer, and refuses what would dangle.
  An `X&` template argument to such a type asks for that, and not for an `X&` inside.
  It is no drop-in for a pointer: some uses a pointer allows are errors.

Rebinding rules out a reference inside.
A pointer inside puts the read in a function the author wrote.
An authored read has to restate by hand, in its ref-qualified overloads, what a reference member has for nothing, and so it has to say whether it owns or lends.
The [`boost::optional<T&>` defect](#appendix-the-stolen-referent) was that restatement done wrongly.

The class is wider than the types spelled with `X&`: pointers, the smart pointers, `span`, `reference_wrapper`.
A proxy that assigns through and stores a pointer has an authored read too, so rebinding is the usual cause and not the definition.
This is the line [Sums and products](#sums-and-products) draws between `tuple<T&>` and `optional<T&>`, from the side of the read where that section has it from the side of assignment.

## The lend, as a law

A reference to a sum gives a sum of references:

```txt
(A + B)&  ->  A& + B&
```

At any moment the sum holds one alternative, so a reference to the sum can be turned into a reference to whichever it holds.
For `optional` this is `(T + 1)& -> T& + 1`, the construction of `optional<T&>` from an lvalue `optional<T>`.
It is the Lend column applied to every alternative at once.
Several things follow.

- **The full lend of an `expected<T, E>` is an `expected<T&, E&>`**, or `expected<const T&, const E&>` from a `const` one.
  This is the canonical map.
  Lending the error is not an extra symmetry.
- **`expected<T&, E>` from an lvalue `expected<U, G>` is half a lend.** It is the lend followed by an Own on the error side.
  It copies the error when the source holds one, so passing an owning `expected` to a parameter of type `expected<T&, E>` is not always a pointer copy, as it is for `optional<T&>`.
  For a move-only `E` it does not exist.
- **Passing a loan on is collapsing.** `(X&)&` is `X&`.
- **The term of the loan is on the alternative, not on the sum.** It ends when the lender changes alternative as well as when the lender dies.
  The types do not check either.
  `optional` has the same hazard with `reset`.
- **There is no way back.** `A& + B&` does not give an `(A + B)&`.

## Where `expected` is not a sum

### The bias and the injection

Left injection is implicit.
An `expected<T, E>` is constructed from a `U` with no tag, and `U` may be the same type as `E`, or convert to both.
So the right injection needs a tag.
There are two: `unexpect`, for construction in place, and `unexpected<G>`, a value that carries the tag until it meets an `expected`.

`unexpected<G>` is the injection reified.
It is not an alternative.
In the working draft it appears only as an argument, of constructors, of assignment, and of `operator==`, and the stored member of `expected<T, E>` is `E unex`.
Nothing in the interface yields an `unexpected`.

Some history, since it explains the shape.

- The early papers did read `expected<T, E>` as a variant of `unexpected_type<E>` and `T` (P0323R0, appendices).
  The standard's exposition did not keep that.
- `make_unexpected` was removed in favour of deduction guides after Toronto 2017 (P0323R3).
  The idiomatic injection became `unexpected(x)`, and the guide takes `E` by value, so it decays.
- `unexpected<E&>` came into D4280 to simplify the template expansion: an `expected` stores an `unexpected<E>`, and `unexpected<E&>` holds the pointer.
  It was not introduced to solve a problem in the domain.

For references this has three consequences.

- **The idiomatic spelling cannot lend.** `unexpected(x)` owns a copy of `x` before any `expected` sees it.
  It is then an rvalue owner, which can give and cannot lend.
  The example in D4280's "An error you do not own" is written that way and does not compile.
- **`unexpected<E&>` has a real job, and it is injection.** It is the only spelling that injects a lent error in a return statement without naming the whole `expected` type.
  `return {unexpect, x};` is refused because that constructor is explicit.
- **An injection forwards its payload.** It is subject to the same rule as a wrapper: bind `E&` to what `std::forward<Src>(u).error()` yields, refused by the same test on `G` qualified as the `unexpected` is.
  Until 3 December 2026 the rule for `unexpected<G>` was stricter than that.
  It required `G` to be a reference, while the value side and the `unexpect` constructor both used the trait: `expected<int, int&>` accepted `(unexpect, std::ref(i))` and refused `unexpected(std::ref(i))`.
  It now accepts both.

The two jobs `unexpected<E&>` does can be separated.
Storage is the template-expansion convenience, and can be a private holder that is an `E` for an object type and a pointer for a reference.
Injection is the public job, and the one D4280 has to justify.

### The exit by exception

`value()` on an `expected` that holds an error throws.
An exception carries owned objects only, and its handler can run after the lender's frame is gone.
So this exit is an Own: the error is copied into a `bad_expected_access<remove_cvref_t<E>>`.
That is what the code does.

`optional` gives no precedent.
`bad_optional_access` carries nothing.

What follows for a lent error.

- The referent has to be copy constructible for `value()` to be usable.
  With an abstract or a move-only referent `value()` fails its *Mandates*.
  `has_value()` and `*e` still work.
- A referent that is a concrete polymorphic base is sliced.
  `expected<int, Base&>::value()` throws `bad_expected_access<Base>`.
- `bad_expected_access<E&>` is never thrown and cannot be constructed.
  The class template instantiates all the same.
  A handler written as `catch (bad_expected_access<E&>&)` matches nothing.
- Everything `bad_expected_access<E>` quietly asks of `E` falls on the referent type: a copy constructor (LWG 3843), construction from an rvalue, since its constructor takes `E` by value and moves, a destructor that is non-throwing by specification, and, if `[exception]`/2 is read literally, non-throwing copy operations (LWG 3688, open).
  A reference `E` otherwise asks nothing of the referent.

This exit is the residue of an older design.
The first `expected` papers let the error type decide how it became an exception: `exception_ptr` was rethrown, and a traits class was an open point for the rest (N4015, N4109).
The standard kept one wrapper that carries a copy.
A lent error is where the cost of that is most visible.

`value_or` and `error_or` are Owns too.
They return by value.

### Direction

A lend goes down the stack.
Its use is passing an owner's contents to a callee without copying.
An error goes up: it is returned, carried through the monadic operations, or thrown.
An `expected<T, E&>` in a return type is safe only when the error already lives somewhere longer-lived than the function, which is the diagnostics-engine case in D4280.
The monadic operations carry the untouched alternative across by the same table: a lent error stays lent, an rvalue owner gives, an lvalue owner is copied.

## Unit

The third kind of alternative has one value and nothing to hold.
For it the three operations are the same operation, and it does nothing: there is nothing to copy, nothing to move, and nothing to refer to.
So a reference to unit is unit, `1& = 1`.
That is why the lend of `expected<void, E>` is `expected<void, E&>`, with `void` on the value side and not a `void&`:

```txt
(1 + E)&  ->  1 + E&
```

C++ cannot say this with `void`.
`void` is inhabited, since a function returning it returns.
It is not an object type, there is no `void&`, and nothing can hold one or be initialized from one.
So the unit alternative cannot be reached by the mechanism that serves the other two kinds.
There is no accessor to ask.
Everything that forks on `void` follows from that.

- `expected<void, E>` is a second template, `[expected.void]`, where a sum with a regular unit would be the primary template.
- `operator*` and `value()` return `void`, `emplace()` takes nothing, and the monadic operations call `f()` where the primary calls `f(*x)`.
- `expected<void, E>` and `expected<T, E>` do not compare.
  The equality operators are split on `is_void_v<T2>`.
- Generic code over `expected<T, E>` forks wherever `T` may be `void`.

The library spells unit four ways, and they are not interchangeable.

| Spelling | Where | Regular |
| --- | --- | --- |
| `void` | the value side of `expected<void, E>` | no: not an object type |
| `nullopt_t` | `optional`'s empty state | no: not default constructible, no `==` |
| `monostate` | a `variant` alternative | yes |
| `tuple<>` | the empty product | yes |

`monostate` is what `variant` did about it.
`variant<monostate, T>` needs no rule for unit, because its unit is an owned alternative of an ordinary type that costs nothing to copy.
`expected<monostate, E>` is the primary template today and has none of the forks above.

A regular `void` (P0146) would make the unit kind unnecessary.
There would be two kinds, owned and lent, and unit would be an owned alternative whose Own and Give are free.
`expected<void, E>` wants that.
What the model adds is what a regular unit should do when it is lent.

- **A lent unit should be unit.** A `void&`, or a `const monostate&`, is a handle with an address and no information.
  It has a term and can dangle, and it protects nothing.
- **R3 over-refuses for unit.** `reference_constructs_from_temporary_v<const monostate&, monostate>` is `true`, so `variant<const monostate&, T&>` from an rvalue `variant<monostate, T>` would be refused on the `monostate` alternative, for the sake of an address nobody reads.
- **The fix is in the lend, not in the trait.** The lend of `1 + A` is `1 + A&`, and a wrapper that wants it should say so: the lent form of a unit alternative is the unit alternative.
  `expected<void, E&>` already has this, by accident of `void`.

`optional` hides its unit as a state, so none of this arises there.
`expected<void, E>` and `variant<monostate, ...>` are where it shows.

## Sums and products

The lend law has a twin for products, and the library already has it:

```txt
(A + B)&  ->  A& + B&
(A x B)&  ->  A& x B&
```

`tuple<int&, long&>` is constructible from an lvalue `tuple<int, long>`, and `tuple<const int&>` from a `const` one.
A handle source lends in any category: `tuple<const int&>` from an rvalue `tuple<int&>`.
A non-`const` target is refused from an rvalue owner because `int&` does not bind an rvalue, and the working draft deletes the `const` one by the same trait R3 uses (P2255; libstdc++ 13.3 does not have that yet).
So the Lend column is the same for both.

Assignment is not.
A product of references assigns through, and a sum of references rebinds.

- `pair<int&, int&> p(a, b); p = r;` writes to `a` and `b`.
  `p` still refers to them.
- `tuple<int&>` is assignable when `const`, which a `tuple<int>` is not.
  It is a proxy, and the `tie` idiom and `zip` depend on that.
- `reference_wrapper<int>`, `optional<T&>` and `expected<T&, E>` rebind.

The difference is forced, not chosen.
Every component of a product is always there, so assigning through is defined for every pair of products.
A sum holds one alternative.
When the source holds a different one, there is nothing to assign through to, and the only thing assignment can do is rebind.
Assigning through when the alternatives agree and rebinding when they differ makes the meaning of `a = b` depend on the state of `a`.
That is the argument P2988 settled for `optional<T&>`, and it is an argument about sums.

Two consequences.

- **R1 is a rule of sums.** "Assignment rebinds" is not the rule for a reference inside a library type in general.
  `tuple<T&>` is right as it is.
  A product of references is a reference to a product, and it behaves like one.
- **A sum of products of references is where they meet.** `variant<tuple< int&, long&>>` assigned from another holding the same alternative: the sum's rule says rebind, and `tuple`'s own assignment writes through.
  See [`variant`](#variant) for which wins and why it matters to `std::execution`.

## `variant`

`variant<Ts...>` with reference alternatives is the model with *n* alternatives.
Every rule is already per alternative, so most of it carries over unchanged.
Read against `[variant]` as it stands, it comes out in three parts.

What comes out by reference collapsing, with nothing to specify.

- **Access.** `get<I>(variant&&)` is declared to return `variant_alternative_t<I, variant<Types...>>&&`.
  For a lent alternative `X& &&` is `X&`: an rvalue handle does not give.
  The `const` overloads collapse the same way, since `const` applied to `X&` is `X&`.
  That is R2 and R5 with no wording.
- **`visit`.** It forwards `get<I>(std::forward<V>(v))`, so the visitor is handed what the accessor yields.
  `visit` is "ask the accessor", for a sum.
- **Equality and ordering.** Index, then the held values.
  R7.

What has to be respecified, because the present text assigns through.

- **Assignment from another `variant`.** When both hold the same alternative, `[variant.assign]` assigns the contained value.
  Observed for `variant<int, long>`: the object stays where it is and takes the new value.
  For a lent alternative that writes through the handle.
  It has to rebind (R1).
- **Assignment from a value, `operator=(T&&)`.** The same sentence, the same change.
- **`swap`.** Same alternative: swaps the contained values today.
  Lent: swaps the pointers.
- **`emplace`** destroys and constructs, so it rebinds already.

What `variant` has that neither `optional` nor `expected` has.

- **Injection is by overload resolution.** The converting constructor picks an alternative with the imaginary overload set `FUN`, one function per alternative.
  A lent alternative `X&` beside an owned `X` makes an lvalue argument ambiguous: `F(int&)` against `F(int)`.
  An rvalue selects the owned one.
  `X&` beside a different owned type is fine.
  So `variant<T&, T>` cannot be injected into implicitly from an lvalue, and needs `in_place_type` or `in_place_index`.
  The bias of `expected` is this problem solved by fiat for two alternatives.
  `variant` has no bias, and needs a rule so that a temporary does not select `const X&` and dangle.
  R3's deleted twin is not that rule.
  A deleted function stays in `FUN`, so beside an owned alternative it leaves the call ambiguous, and the owned alternative is never chosen: `variant<const long&, long>` from an `int`, or `variant<const string&, string>` from a prvalue `string`.
  Taking the candidate out of `FUN` lets the owned alternative through.
  See [How `FUN` refuses a temporary](#open-points).
- **No conversion between `variant` types.** `variant` has no constructor from a `variant<Us...>`.
  The lend, `variant<A&, B&, C&>` from an lvalue `variant<A, B, C>`, is the first one it would get.
  By position it is the table, once per alternative.
  By type it is injection again, with the ambiguity above.
- **The valueless state.** A unit nobody declared, entered when a constructor throws during a change of alternative.
  A lent alternative cannot throw on being stored (R6), so a `variant` of lent alternatives only is never valueless.
  The lend of a valueless `variant` is valueless.
- **Duplicate alternatives.** `variant<T&, T&>` is two alternatives distinguished by index.
  Nothing new.

The nested case from [Sums and products](#sums-and-products): a `variant` whose alternative is `tuple<int&, long&>` holds an owned `tuple`, as far as the `variant` knows.
Its assignment assigns the contained `tuple`, and the `tuple` writes through.
The `variant` is not a handle on that alternative.
The `tuple` is.
That is consistent, and it is the case to state plainly, because `std::execution` builds exactly this type: the completion signatures of a sender are a sum of products, and `into_variant` and `sync_wait` decay every element, which is an Own of everything.
A sender that completes with `set_value_t(T&)` is lending, and the place the loan is turned into a copy is where its term stops being a question.

## Instances already in the library

The model was read off two types.
It describes several more that predate both, and comparing them shows which rules are the pattern.

**`views::all` is the table with the Own cell left out.** An lvalue range gives `ref_view`, a pointer to it: Lend.
An rvalue range gives `owning_view`, which moves it in: Give.
A view, which is already a handle or cheap, passes through as itself.
Nothing is copied on any path.
`owning_view` is not copyable, so a given range cannot be owned twice.
`ref_view` is not constructible from an rvalue of its range, `const` or not, and that refusal is spelled the way R3 spells it: an overload set `FUN(R&)` and a deleted `FUN(R&&)`.
`reference_wrapper` uses the same device.

**Handle-ness has a trait, and it is opt-in.** `borrowed_range` says a range's iterators may outlive it, which is the model's "this is a handle".
`vector<int>` is not one, `vector<int>&` is, and `span` and `string_view` are by `enable_borrowed_range`.
This is the declaration the model's blind spot needs: `reference_constructs_from_temporary_v` looks at types and cannot tell a class that refers elsewhere from one that owns.
`ranges` asks the type to say.
Its refusal is also a different device.
An algorithm on an rvalue that is not borrowed returns `ranges::dangling`, so the call compiles and the result cannot be used.

**Some handles lend from an owner on its way out, on purpose.** `string_view` is constructible from an rvalue `string`, and `span<const int>` from an rvalue `vector<int>`.
R3 would refuse both.
They are right for a function parameter and wrong for a variable, and the type cannot tell which it is.
A parameter's loan ends with the full-expression, and the temporary lives that long.
This is [Direction](#direction) again: a lend goes down the stack, and down the stack a temporary is a sound lender.
`const T&` as a parameter has always allowed it.

That is a real gap in R3 as stated.
`optional<const T&>` as a parameter type refuses an rvalue `optional<T>` argument that would be safe for the length of the call.
The rule protects the variable and the return value at the parameter's expense.
`optional<T&>` chose that, `string_view` chose the other way, and the rules document has to say that it is a choice, and which uses it costs.

| Type | Kind | Assignment | Lends from an rvalue owner |
| --- | --- | --- | --- |
| `reference_wrapper<T>` | one lent alternative | rebinds | no, deleted |
| `ref_view<R>` | one lent alternative | rebinds | no, deleted |
| `owning_view<R>` | one owned alternative, Give only | move only | does not lend |
| `optional<T&>` | `T& + 1` | rebinds | no, deleted |
| `expected<T&, E>` | `T& + E` | rebinds | no, deleted |
| `string_view`, `span<const T>` | a lent sequence | rebinds | yes |
| `tuple<T&...>`, `pair<T&, U&>` | a product of lent | assigns through | deleted in the draft |

Types the rules would bind next, in the order they look ready.

- **`variant<Ts...>` with reference alternatives.** Above.
- **`single_view<T&>`.** `views::single` decays and owns.
  A lent `single` is `ref_view` for one element, and `optional<T&>` is already a range of at most one.
- **`any`.** A sum over every type, owned.
  A lent `any` is a typed pointer with a type identity, and it has the unit problem: an empty `any` is a unit.
- **The callable wrappers.** `function` owns, `move_only_function` is given, `function_ref` is lent, and it lends from a temporary by design, as a parameter type.
  They are the table for one alternative already, as three types.

`indirect` and `polymorphic` are owners that store a pointer.
They show that what makes an alternative lent is who owns the object, and not how the wrapper stores it.

Outside C++, Rust has the lend law as library functions, and on both sides: `Option::as_ref` is `&Option<T> -> Option<&T>` and `Result::as_ref` is `&Result<T, E> -> Result<&T, &E>`.
`cloned` is the Own back from a handle.
That is the full lend of [The lend, as a law](#the-lend-as-a-law), and it bears on the plan's `borrow-error`.

## For a typeclass

A typeclass over wrappers, a functor in the first place, has to decide what it means when the type argument is a reference.
The model gives it the terms.
This section is a proposal for the work on beman.typeclass and its Lean model, and nothing has been built against it.
The typeclass work that came before it, and what that work decided differently, is under [Where the model came from](#where-the-model-came-from).

- **The argument ranges over references.** `optional` applied to `T&` is an instance of the same constructor as `optional` applied to `T`.
  A typeclass that treats `optional<T&>` as a different type constructor cannot state the lend, which goes between the two.
- **`fmap` asks the accessor.** It hands the function what the ref-qualified accessor yields from the forwarded wrapper.
  Mapping over an rvalue owner passes `X&&`.
  Mapping over an rvalue handle passes `X&`.
  An instance written as `f(std::move(*w))` has R5's bug.
- **The plain verb decays a reference result, and a named form keeps it.** `fmap` with a function `X& -> Y&` gives `F<Y>`, a value, whatever the operand.
  A separate, named form gives `F<Y&>`, so a member access keeps the loan.
  From an rvalue operand that does not lend, a result that refers into it is the caller's to use before the operand is destroyed, and the named form does not refuse it, as the member operations below do not.
  The caller asks for the copy by choosing the verb, so the decay is not an Own the caller did not ask for.
  Passing the function makes its warrant, with no mark on it: a returned reference lasts as long as the shortest-lived of its arguments' referents.
  Steve ruled this on 7 and 8 December 2026, and an earlier draft of this section had the plain verb keep the reference.
  The named form was refused on such an operand until Steve ruled on 25 December 2026 that it follows the member operations.
- **A member operation is not the algorithm.** `transform` on `expected` keeps a reference result in every value category of the owner, as `transform` on `optional` does and as the working draft requires.
  From an rvalue owner that does not lend, a result that refers into the callable's argument is the caller's to use before the owner is destroyed, and the operation does not refuse it.
  Steve ruled on 10 December 2026 that the call was ill-formed, and withdrew that on 23 December 2026: value category is not lifetime, and the type of the result does not say whether the reference is into the argument.
  The obligation is stated in place of the refusal, as the warrant of a function is above.
- **A handle returned by value is the same loan.** A function that returns `optional<const Y&>` or `string_view` into its argument is not decayed by anything.
  From 9 December 2026 a value result whose type declares that it lends was ill-formed from an rvalue that does not.
  By the ruling of 23 December 2026 `fmap` and `bind` accept it, as the member operations of `expected` do, and it is the caller's to use before the operand is destroyed.
  `kleisli` still refuses it: the operand it binds is the result of its first function, a temporary the caller never holds.
  The declaration is still what a fallback is tested against, where `value_or` converts one, and that is how Ranges decides with `borrowed_range`.
- **The three operations are `fmap` of the three primitives.** Lend is the one that needs the instance: `lend : F<A>& -> F<A&>`.
  Then Own is `fmap(copy)` after `lend`, and Give is `fmap(move)` on an rvalue.
  So a typeclass needs one new member, and the law that Own factors through Lend is what makes "half a lend" a derived notion and not a primitive.
  For a wrapper of two arguments it is the same on each.
- **`lend` is natural.** Mapping a function over the owner and then lending is lending and then mapping the function on references.
  That is the law to state and the one a differential test can check.
- **The laws have to say which equality.** A handle's `==` compares referents, and its assignment rebinds.
  `fmap(id)` on a handle returns an equal handle whether or not the instance copied the referent on the way.
  Under `==` the identity law cannot see an accidental Own.
  The law that can is stated on addresses: the named reference form of `fmap`, with a function returning its argument by reference, yields a handle to the same object.
- **Unit forks the instance.** `expected<void, E>` needs its own instance for the reason it needs its own template ([Unit](#unit)).
  With a regular unit there is one.
- **Products are the other instance.** `tuple<T&...>` has the same `lend` and the opposite assignment ([Sums and products](#sums-and-products)).
  A typeclass that includes assignment in its laws needs to know which it has.

The Lean model has the first piece: a class holding a pointer keeps value nature and one holding a reference does not (`pointer_member_keeps_value_nature`), which is R1 against the proxy reading.
What it lacks for the rest is in the plan's [Lean check](plan/reference-parity.md#lean-check).

## Where the model came from

The model was first worked out in beman.transpose, the typeclass library, on 1 December 2026, when its functor and monad instances met `optional<T&>` and `expected<T&, E>`.
It is on that repository's `reference-semantics` branch, read here at `9b27736`: the plan [`reference-semantics-plan.md`](https://github.com/steve-downey/typeclass/blob/9b27736/docs/coordination/reference-semantics-plan.md) and, in [`decisions.md`](https://github.com/steve-downey/typeclass/blob/9b27736/docs/transpose/decisions.md), the logs of `context-family-keying` and the index entry `rebinding-reference-rules`.
[What a lender warrants](#what-a-lender-warrants) is carried forward from there.
This document is the later statement, and where the two differ this one is meant.

What changed on the way.

- **The three words name operations now.** There, own, lend and give were three relations of a wrapper to what its read produces: a wrapper owns, lends or gives.
  A wrapper that gives was one over `T&&`.
  Here the relation is the kind of the alternative, owned or lent, and the words name what happens between a source and a target: copy, bind, move.
  Give is what an owner on its way out does, and no kind of alternative.
  That reading is why the table needs no third row, and it leaves a wrapper over `X&&` as an [open point](#open-points) and not a third kind.
- **The lending fact is per alternative.** The leaning there was one property per type.
  See [Two facts, kept apart](#two-facts-kept-apart).
- **The defects it worked around are fixed.** That branch vendors beman.expected at `eb4a636` and lists three places it broke the model: no binding to an lvalue owner, no `noexcept` on rebinding, and an unconstrained `operator==`.
  All three are fixed here, by the plan's stages [borrow](plan/reference-parity.md#borrow), [noexcept](plan/reference-parity.md#noexcept) and [eq](plan/reference-parity.md#eq).
- **The statement exists.** That plan says the model is not written down upstream.
  This document is that.

What is still decided there and not here.

- **A reference result.** For `invoke` and `fmap` over a function that returns a reference, its entry `reference-result-wrapping` has three options: decay the result, keep the reference, or keep it and be ill-formed when an operand is an owning rvalue.
  Its recommendation was to decay by default and offer the reference result as a second, named and mandated form, as `value_or` and `reference_or` are.
  Steve ruled that way on 8 December 2026, with the named form refused on an rvalue that does not declare that it lends, and [For a typeclass](#for-a-typeclass) now says so.
  The refusal was withdrawn on 25 December 2026.
- **Reading the wrapper whole.** Its instances forward the operand and dereference, `*std::forward<Operand>(operand)`, which is "ask the accessor" under another name, and its tests `reference_model`, `reference_current_state` and `reference_shallow_move` assert the properties of the beman types that the table here is read off.

What it was for.
The index entry asks for the rules of a rebinding reference type to be pulled out and stated apart from any one implementation, as a pattern: something the author of a new such type can follow and find that most of the decisions have been made.
Its test is to hand the rules to someone writing one and count what is left to decide.
Read off the two types written before the rules, what is settled is storage, what construction binds to and refuses, copying, assignment, constness, the value category of the read, conversion to an owner, what the value-returning observers return, what comparison compares, and the lending declaration.
What is left is whether there is an empty state and what the other alternatives are.
That count has not been checked against a type written from the rules.
A difference between `optional<T&>` and `expected<T&, E>` is taken to be an accident until one is shown to be deliberate.

## The rules, from the model

| Rule in the plan | In the model |
| --- | --- |
| R1 It is a handle | a lent alternative is a pointer; copy, move, assignment and `swap` act on the pointer |
| R2 Access is shallow | the accessor of a lent alternative yields `X&` whatever the wrapper is |
| R3 No referent is a temporary | an owner on its way out can give and cannot lend |
| R4 A lent alternative may borrow | the Lend column, per alternative, from an owner lvalue or from a handle |
| R5 Copying out never moves out | only an owner gives |
| R6 What only stores a pointer cannot throw | Lend stores a pointer; Own and Give cost what `X` costs |
| R7 The rest is the owning template's | whatever is not in the table is the sum's |
| R8 The referent is a non-array object type | a stated departure from `optional<T&>` |
| R9 What leaves by exception is owned | the exit by exception is an Own |
| R10 An injection forwards its payload | `unexpected<G>` is an argument, read through its accessor |

## Open points

- **The three words.** Own, lend and give are used here as operations: Own makes a copy, Give moves from an owner that is an rvalue, Lend binds.
  The earlier reading, three relations of a wrapper to what it reads, is retired in favour of this one ([Where the model came from](#where-the-model-came-from)).
  Whether "Own" is the right word for the copy, when "owned" is also a kind of alternative, and whether Give should also name the exit by exception, is not settled.
- **What owning is.** Settled, 4 December 2026: what an object owns is what its destructor destroys, said of objects.
  A wrapper owns an alternative when the wrapper object owns the object the alternative holds.
  A type owns what its destructor always destroys, and a shared owner is a handle onto an invented one.
  The first Lean results are in: an object owns itself and its subobjects and nothing beside it.
  Lean plan: [owning-definition](https://github.com/steve-downey/overload/blob/main/docs/decisions.md#owning-definition).
  Shared owners are built, 6 December 2026, and the definition needed no change: the count owns.
  `shared_ptr` does not lend under the warrant as stated, since the first line fails at the last copy ([What owns](#what-owns)).
  Lean: [shared-owners](https://github.com/steve-downey/overload/blob/main/docs/decisions.md#shared-owners).
- **The special cases of literal references.** To be called out and modelled, one at a time, as what they are: rules the language has for references that follow from no account of what a reference is.
  Lifetime extension is the first, an owning reference with the type of a lending one.
  The model takes the rebinding reference as its primitive, a pointer object with an authored read, and states each of these as an exception to it, so that what is principled and what is special are kept apart.
  A literal reference is a binding there and not an object.
  A first list is made and is not known to be complete: [reference-special-cases](https://github.com/steve-downey/overload/blob/main/docs/decisions.md#reference-special-cases).
  It has seventeen since 6 December 2026: the temporaries of a range-based `for`, those of a structured binding, and the backing array of an `initializer_list` joined it.
  Lifetime extension now runs through a reference member of a temporary aggregate, a cast, a base, the backing array, the range-based `for` and the structured binding, each with the outcome the Standard gives, and GCC and Clang agree on every one.
  An `initializer_list` kept in a variable keeps its array alive, and one returned from a function dangles.
  Subscripting, `.*`, the conditional and the comma extend too, and are not modelled, since the model has no expressions.
  Lean: [lifetime-extension-reach](https://github.com/steve-downey/overload/blob/main/docs/decisions.md#lifetime-extension-reach).
- **A mutable lender that can be copied.** `optional<T&>` is one.
  "A copy is as good as the original" is in the warrant, and for a mutable referent it is the part with no [accounting](#the-accounting) behind it: two handles can each write, and neither knows of the other.
  Settled, 4 December 2026: a mutable loan is shared and not exclusive, and the model says so outright.
  The warrant stands as written, since it never warranted exclusivity.
  That the ledger does not balance for it is a finding about the ledger.
  Lean plan: [loan-ledger](https://github.com/steve-downey/overload/blob/main/docs/decisions.md#loan-ledger).
  With the books computed from the run, 6 December 2026, a copied mutable handle still does not balance, and a moved one does: a move hands the right on.
  The books also disagree with the warrant about a reference read from the handle, under [The accounting](#the-accounting), and that is a question for the ledger's author with the rest.
- **A wrapper over `X&&`.** It would give and not lend.
  The standard's precedents for the read disagree: `move_iterator` yields `X&&` whatever its own value category, and `tuple<X&&>` yields `X&` from an lvalue tuple and `X&&` from an rvalue one.
  It is not as good when copied, since leave to move is granted once.
  Without destructive move it has no reading as a right used once.
  Not a kind of alternative here until it has one.
- **A value result that is itself a lender.** An Own is taken to end the loan.
  It does not when what is copied out is a handle.
  `value_or(optional<string>, string_view)` returns a `string_view` by value, into a `string` that is on its way out ([free_value_or#14](https://github.com/steve-downey/free_value_or/issues/14)).
  `reference_constructs_from_temporary_v` does not see it, for the reason it does not see a conversion that returns a reference into its source.
  Settled, 9 December 2026: the declaration of [Two facts](#two-facts-kept-apart), asked of the result type, is enough.
  A value result whose type declares that it lends may not be made from an rvalue that does not, and the call is ill-formed with a diagnostic.
  For a fallback that stands.
  For the result of a function handed to `fmap`, `bind` or a member operation it was withdrawn on 23 December 2026: see [For a typeclass](#for-a-typeclass).
- **A reference result from `fmap`.** Settled, 8 December 2026: decayed by the plain verb, and lent by a second named form, as `value_or` and `reference_or` are; see [For a typeclass](#for-a-typeclass).
- **What the rules leave to an author.** The count under [Where the model came from](#where-the-model-came-from) is read off two types that predate the rules.
  Nobody has written a type from them.
- **Lending from an lvalue `unexpected<G>`.** Settled, 3 December 2026: R10 allows it, and it is built.
  Nobody keeps an `unexpected` as an lvalue, so it follows from the uniform rule and has little use.
  Plan: [injection-payload](plan/reference-parity.md#injection-payload).
- **Slicing on the exit by exception.** Settled, 3 December 2026: accepted and documented.
  Plan: [thrown-error](plan/reference-parity.md#thrown-error).
- **The stored error.** Was `unexpected<E> unex`; is a private holder, `error-holder<E> unex`, since stage `holder`.
  Plan: `error-storage`.
- **Assignment.** The table is stated for construction.
  Assignment is conversion followed by copy or move assignment of the wrapper, which rebinds a lent alternative.
  Whether every assignment `expected` declares agrees with that reading has not been checked.
- **`variant`.** [Looked at](#variant) against `[variant]` as it stands.
  Nothing is built.
  The rule for injection, below, and whether the lend between `variant` types is by position or by type, are not settled.
- **How `FUN` refuses a temporary.** Open.
  R3 refuses a lend that would bind a temporary by deleting the overload, and D4280 gives the reason: the dangling call is ill-formed, rather than silently dropping the candidate and letting a worse overload win.
  That reason assumes fixed positions, as in `expected`, `optional`, `tuple` and `pair`, where a deleted overload has no rival.
  `variant` chooses an alternative by overload resolution over `FUN`, and a deleted function still takes part in it.
  The probe in [`probes/variant-fun.cpp`](probes/variant-fun.cpp) builds `FUN` three ways, with the reference candidate bound, deleted, or absent, on GCC 16.2 and Clang 23.1, which agree.
  Where an owned alternative is also viable, bound and deleted are both ambiguous, and the deleted function's message is not the error; absent selects the owned alternative.
  Where no owned alternative is viable, bound dangles, deleted refuses with its message, and absent refuses with no matching function.
  An lvalue of the referenced type is ambiguous under all three, which is the case [`variant`](#variant) already names.
  So R3's principle carries to `variant` and its mechanism does not: the candidate leaves `FUN`, and the message, if there is one, comes from a constructor declared for the case where no alternative is viable and a reference alternative failed only because it would bind a temporary.
  Three things are open.
  Whether an owned alternative should take what cannot be lent, which is the "worse overload wins" that D4280 refuses for `expected`.
  How the separate constructor is specified.
  And whether D4280 should say that its mechanism is for types with fixed positions, so that it and a `variant<T&>` paper do not appear to disagree.
  Raised 3 September 2026 in `papers/D4280-issues.md` on the branch `claude/epic-brown-88rk9y`, which was never merged; probed again 4 December 2026.
- **A lent unit.** The model says the lent form of a unit alternative is unit.
  No wrapper can say that today except by `void`, and R3 refuses a harmless `const monostate&`.
  Whether to state it as a rule, and for which types, is open.
  It depends on what happens to P0146.
- **A loan to a parameter.** R3 refuses a lend from an owner on its way out.
  For a parameter that lend is sound, and `string_view` and `function_ref` allow it.
  Whether the rules document states R3 as a choice with a cost, or the wrappers get a second, parameter-only form, is open.

  Steve's account of the choice, 3 December 2026.
  The conversion from a temporary is safe for one particular call stack and unsafe in general, so `optional<const T&>` and `expected<const T&, E>` do not automate it: the caller has to spell it out.
  The handle made from a temporary cannot lend on, cannot safely be copied or stashed, and does not carry over to an asynchronous call, at least not without async scopes.
  The choice was guided in part by the failures `string_view` has produced.
  Lend may be the more principled way to say it: what `string_view` takes from a temporary is a loan whose term is the full-expression, and nothing in its type says so.
  To be explored, and formalized if it holds up, once the concepts for `expected` are settled.
  It is the same question as "The term of a loan" below.
- **Which equality the laws use.** [For a typeclass](#for-a-typeclass) needs a law stated on addresses to see an accidental Own.
  Whether a handle with deep `==` and shallow assignment is regular in the sense the typeclass laws assume has not been worked out.
  P3861R1 gives a second equality for `optional<T&>` in the language itself, template-argument equivalence on the place and not the referent, so the handle now has a shallow equality with a name.
  See the end of [Values and places](#values-and-places).
- **The Lean plan.** Written, 4 December 2026, as [phase 17, owning and lending](https://github.com/steve-downey/overload/blob/main/docs/plan.md#phase-17-owning-and-lending), in steve-downey/overload.
  It is on `main` there since 5 December 2026.
  All nine stages are built: destructor bodies with owning as the destructor's reach, pointers held by objects with the handle and the `unique_ptr` shape, references as bindings with their special cases, temporaries and lifetime extension, the warrant, the refusal test and the ledger.
  The results are under [What owns](#what-owns) and [What the Lean model says of it](#what-the-lean-model-says-of-it).
  What it leaves owed is in its [handoff](https://github.com/steve-downey/overload/blob/main/docs/handoff.md).
  Phase 18, [the term of a loan](https://github.com/steve-downey/overload/blob/main/docs/plan.md#phase-18-the-term-of-a-loan), was written on 5 December 2026 and built on 6 December 2026, all nine stages.
  It is on a feature branch there, and lands on `main` when that branch merges; the links to it here resolve from then.
  It computes the term of a loan from the run, extends temporaries along more paths, builds shared owners, proves the first line of the warrant for the model's handle over every run of a grammar, and teaches the trait the conversion between scalar types.
  The results are under [What owns](#what-owns), [What the Lean model says of it](#what-the-lean-model-says-of-it) and the open points here.
- **A place reused.** Storage that held one object and then holds another is the uninitialized object problem: a value that denotes a place says nothing of which object is there now.
  Steve, 4 December 2026: not to be worked on yet as part of this, and not to be forgotten.
  The Lean object model has the machinery, in storage reuse and transparent replacement, and [State and time](#state-and-time) is where it came up.
- **The term of a loan.** Computed from the run, 6 December 2026, once the type's author has claimed the warrant.
  The claim is the only thing the hand supplies that a program does not already say.
  The Lean model reads the loans off each state: a holder of a claimed type, or a binding, and the object it points into, with every holder of one pointer value a name of one loan.
  The term is the stretch of the run in which the loan is there.
  Through copies of a handle it lasts until the last is destroyed or overwritten, a move ends the source's part, and a binding's lasts as long as the binding.
  The ledger of [The accounting](#the-accounting) audits books written that way, unchanged, and they agree with the hand-booked ones on every trace: the same four lends refused, the loan to a parameter accepted.
  Two other facts went in beside the claim, which names are handles and which assignments move, and both are in a program's text: a declared type and a value category.
  No rule on types sees the term, as before.
  Lean: [loan-term](https://github.com/steve-downey/overload/blob/main/docs/decisions.md#loan-term).
  See the plan's [Lean check](plan/reference-parity.md#lean-check).

## Evidence

Each line was compiled or run at the commits in the header.

Precedent, `optional<T&>`:

- `optional<int&>` from `optional<int>&` and `optional<const int&>` from `const optional<int>&` are constructible.
  From `optional<int>&&` it is not.
- `optional<const int&>` from `optional<int&>&&` is constructible: a handle passes the loan on in any category.
- `optional<int&>` from `const optional<int&>&` is constructible: `const` on a handle is shallow.
- `optional<int&>` from `optional<reference_wrapper<int>>&&` is constructible: the test is the trait, on types.
- The `&&` and `const&&` constructors test `reference_constructs_from_temporary_v<T&, U>` and `<T&, const U>` (`optional.hpp` lines 1642, 1659, 1708, 1724).

The trait itself:

- `reference_constructs_from_temporary_v<const int&, int>` and `<const int&, const int>` are `true`.
- `<const int&, int&&>`, `<const int&, const int&&>` and `<const int&, int&>` are `false`.

`const` and expiring:

- `std::move` of a `const X` has type `const X&&`.
  `X&&` is not constructible from `const X&&`, and `static_cast<X&&>` of a `const X` is ill-formed.
- `X a(std::move(cx));` with `cx` a `const X` runs the copy constructor.
  With a non-`const` source it runs the move constructor.
- A handle with constructors from `W&` and `const W&` and a deleted one from `W&&` is constructible from `const W&&`.
  Adding a deleted constructor from `const W&&` is what refuses it.
- `std::ref`, `std::cref` and `std::as_const` are not callable with a `const int&&`.

The mechanism in miniature, an owner `W<T>` and a handle `W<T&>` with the four lend constructors and their deleted twins:

- Written with the test on the template argument, every cell of the table comes out, and `W<const int&>` is not constructible from `W<int>&&` or from `const W<int>&&`.
- Written with the trait on the type the accessor yields, the other cells are unchanged and `W<const int&>` is constructible from both.

`expected` at `860e981`, before the lend was built.
The lines on lending from an owner, on a mixed source and on `unexpected(std::ref(i))` describe what was missing.
Each now holds the other way, and is checked by `tests/beman/expected/expected_borrow.test.cpp`:

- Handle from handle works on both sides: `expected<const int&, int>` from `expected<int&, int>&&`, and `expected<int, const int&>` from `expected<int, int&>&&`.
- No lend from an owner lvalue on either side: `expected<int&, int>` from `expected<int, int>&`, `expected<int, const int&>` from `expected<int, int>&`, and `expected<void, int&>` from `expected<void, int>&` are all not constructible.
  The last is the case `optional<E&>` accepts.
- A mixed source is not accepted: `expected<const int&, const int&>` from `expected<int&, int>&`.
- `unexpected(x)` deduces `unexpected<int>` from an `int&`.
- For a function returning `expected<int, int&>`: `return unexpected<int&>(i);` compiles, `return {unexpect, i};` is refused as using an explicit constructor, and `return unexpected(std::ref(i));` selects a deleted constructor.
  `reference_constructs_from_temporary_v<int&, reference_wrapper<int>>` is `false`, and `expected<int, int&>(unexpect, std::ref(i))` and `expected<int&, int>(std::ref(i))` are accepted.
- The parser example of D4280's "An error you do not own", `return std::unexpected(d.report(s));` for an `expected<Node&, Diagnostic&>`, selects a deleted constructor.
- `expected<int, Base&>` holding a `Derived`: `error().name()` is `Derived`; `value()` throws `bad_expected_access<Base>` whose `error().name()` is `Base`.
- `value()` on `expected<int, Abs&>` with `Abs` abstract, and on `expected<int, unique_ptr<int>&>`, fails the static assertion on `is_copy_constructible_v`.
- `sizeof(bad_expected_access<int&>)` compiles.
  `bad_expected_access<int&> b{i};` does not.
- `transform` on `expected<int, int&>`, lvalue or rvalue, returns an `expected<long, int&>` whose error is the same object.
  Converting an rvalue `expected<int, string&>` to `expected<int, string>` leaves the referent intact.
  `transform` on an rvalue `expected<int, string>` moves the error out.

Working draft, `papers/expected-base.tex`: the exposition-only member of `expected<T, E>` is `E unex`.
D4280's wording has `unexpected<E> unex`; the generated wording has `error-holder<E> unex` since stage `holder`.

The standard library, libstdc++ 13.3 at C++23, 3 December 2026.
One translation unit of static assertions and a short run; it is not checked in.

Products:

- `tuple<int&, long&>` from `tuple<int, long>&`, `tuple<const int&>` from `const tuple<int>&`, `tuple<const int&>` from `tuple<int&>&&`, and `pair<int&, long&>` from `pair<int, long>&` are constructible.
  `tuple<int&>` from `tuple<int>&&` is not.
- `tuple<const int&>` from `tuple<int>&&`, and the `pair` like it, are constructible in libstdc++ 13.3.
  The working draft deletes them (P2255).
  That was read, not run.
- `const tuple<int&>` is assignable from one.
  `const tuple<int>` is not.
- `pair<int&, int&> p(a, b); p = r;` leaves `&p.first == &a` and changes `a`.
  `reference_wrapper<int>` assigned from another refers to the new object and leaves the old one unchanged.

`variant`:

- `variant<int&>` fails libstdc++'s static assertion "variant must have no reference alternative".
- With `void F(int&); void F(int);`, `F` of an lvalue `int` is ambiguous and `F` of an rvalue is not.
  With `G(int&)` and `G(long)` both are fine.
- `variant<int, long> v(1), u(2); v = u;` leaves `get_if<int>(&v)` at the same address, holding 2: same alternative, assigned through.
- `X& &&` is `X&`, and `add_const_t<int&>` is `int&`.

Ranges and the other handles:

- `views::all_t<vector<int>&>` is `ref_view<vector<int>>`, of a `const` one `ref_view<const vector<int>>`, and `views::all_t<vector<int>>` is `owning_view<vector<int>>`.
  `views::all_t` of a `ref_view` or a `span` is itself.
- `owning_view<vector<int>>` is move constructible, not copy constructible, and not constructible from an lvalue.
  `ref_view` is copy constructible, and not constructible from `vector<int>&&`, nor `ref_view<const vector<int>>` from `vector<int>&&` or `const vector<int>&&`.
- `reference_wrapper<int>` from `int&&`, and `reference_wrapper<const int>` from `int&&` and from `const int&&`, are not constructible.
- `borrowed_range` is `false` for `vector<int>` and `true` for `vector<int>&`, `span<int>` and `string_view`.
  `ranges::find` on an rvalue `vector<int>` returns `ranges::dangling`, and on an rvalue `span<int>` an iterator.
- `string_view` from `string&&` and `span<const int>` from `vector<int>&&` are constructible.
  `span<int>` from `vector<int>&&` is not.

Unit:

- `monostate` and `tuple<>` model `regular`.
  `nullopt_t` does not.
  `void` is neither an object type nor a reference.
- `reference_constructs_from_temporary_v<const monostate&, monostate>` is `true`.

Not run here: `function_ref`, `indirect` and `polymorphic`, which libstdc++ 13.3 does not have; anything about `std::execution`; and the Rust signatures, which are from its documentation.

## Appendix: the stolen referent

The document calls on the `boost::optional<T&>` defect in four places and describes it in none.
This is the description.
The places are [Three operations](#three-operations), [A lender passes on only what it was granted](#a-lender-passes-on-only-what-it-was-granted), [The accounting](#the-accounting) and [Which types need the model](#which-types-need-the-model).

### What happens

An `optional<T&>` refers to an object it does not own.
Converting one to an `optional<T>` makes a new `T` from the referent.
If the `optional<T&>` is an rvalue, `boost::optional` through 1.90 makes the new `T` by moving from the referent.
The caller's object is left moved-from, and the caller only ever handed out a reference to it.

```cpp
std::string s = "a string long enough to live on the heap";

boost::optional<std::string&> ref{s};               // refers to s, owns nothing
boost::optional<std::string>  owner{std::move(ref)}; // an owner, from the handle

// Boost 1.90:  *owner is the text, and s == ""
// Boost 1.91:  *owner is the text, and s is unchanged
```

`std::move(ref)` says the handle is finished with.
It says nothing about `s`, which the handle was never given leave to move from.
Nothing in the code that owns `s` mentions a move.

### Run it

<https://godbolt.org/z/9T1bacreK> runs the program below twice, with
GCC 16.2 at `-std=c++26`, against Boost 1.90 and Boost 1.91.

```cpp
#include <boost/optional.hpp>
#include <boost/version.hpp>
#include <iostream>
#include <optional>
#include <string>
#include <utility>

int main() {
    std::cout << "Boost " << BOOST_LIB_VERSION << '\n';

    // The caller's string. Nobody is given leave to move from it.
    std::string s = "a string long enough to live on the heap";

    {
        boost::optional<std::string&> ref{s}; // refers to s, owns nothing
        // Converting an rvalue optional<T&> to an optional<T>.
        boost::optional<std::string> owner{std::move(ref)};
        std::cout << "boost, construct: owner = \"" << *owner << "\"\n"
                  << "                  s     = \"" << s << "\"\n";
    }

    s = "a string long enough to live on the heap";
    {
        boost::optional<std::string&> ref{s};
        boost::optional<std::string>  owner;
        owner = std::move(ref);
        std::cout << "boost, assign:    owner = \"" << *owner << "\"\n"
                  << "                  s     = \"" << s << "\"\n";
    }

#if defined(__cpp_lib_optional) && __cpp_lib_optional >= 202506L
    s = "a string long enough to live on the heap";
    {
        std::optional<std::string&> ref{s};
        std::optional<std::string>  owner{std::move(ref)};
        std::cout << "std, construct:   owner = \"" << *owner << "\"\n"
                  << "                  s     = \"" << s << "\"\n";
    }
#endif
}
```

What it printed on 5 December 2026.

- **Boost 1.64 to 1.90, construction.** `s` is empty.
  Eleven releases in that range were run, the oldest that Compiler Explorer carries among them.
- **Boost 1.91 and 1.92, construction.** `s` is unchanged.
  The change in Boost that did it was not looked up.
- **Assignment, every release run.** `s` is unchanged, for the one assignment in the program.
  Other assignments, and conversions that reach one by another route, were not tried.
- **`std::optional`, C++26, libstdc++ 16.** `s` is unchanged.

### How it is written

It is one line.
Boost's was not read for this.
This is beman.optional's, which had the same defect, from [the issue that reported it](https://github.com/bemanproject/optional/issues/92) in December 2024:

```cpp
template <class T>
template <class U>
inline constexpr optional<T>::optional(optional<U>&& rhs)
    requires detail::enable_from_other<T, U, U&&> && std::is_convertible_v<U&&, T>
{
    if (rhs.has_value()) {
        construct(std::move(*rhs));
    }
}
```

`std::move(*rhs)` reads first and moves second.
The read yields an lvalue whatever `rhs` is, and `std::move` then makes an rvalue of whatever the read yielded.
While every `optional<U>` owned its `U`, that was the owner's own object and the move was the owner giving.
With `U` a reference the read yields the referent, and the same line moves from an object the wrapper was lent.

The constraint did not catch it.
With `U` a reference, `U&&` collapses to `U`, so the `requires` clause asks whether a `T` can be made from an lvalue, which is a copy.
The body then moves.
The issue's reporter saw that the two disagreed.

The repair moves the wrapper and then reads: `*std::move(rhs)`.
The value category is decided by the ref-qualified accessor, which is the one function that knows whether it owns.
An owning `optional` yields `U&&` and the move still happens.
A lending one yields `U&` and the conversion copies.
That is [ask the accessor](#one-mechanism-ask-the-accessor).

### What `std::move` warrants

Writing `std::move(e)` is a warrant in the sense of [What a lender warrants](#what-a-lender-warrants): the author certifies that what `e` denotes is theirs to give.
The certificate is about `e`, and `e` can change what it denotes with no edit at the place that says `std::move`.
Here it did.
`*rhs` denoted an owned object for as long as `optional` had no reference specialization, and the line was right.
The specialization was added somewhere else, and the line became wrong without changing.

A change of value category is not local.
It changes which overloads are viable, so a different function is called, and the code still compiles and is now incorrect.
Nothing is reported at the line that moved, at the overload it now selects, or in the caller whose object is emptied.

### In the model's words

- **Own, lend, give.** Converting a handle to an owner is Own, a copy.
  The defect is Give from a lent alternative, which the [table](#three-operations) refuses.
- **The grant.** A handle bound to an lvalue was never given leave to move from it, so it has none to pass on.
- **The books.** The value token was spent by something that held only an immunity.
- **The warrant.** Its third fact, that an rvalue reads as an lvalue, is this defect ruled out.
  A wrapper whose author makes the warrant has an rvalue accessor that yields `X&`, and `*std::move(rhs)` then copies.

## References

- Alexander Stepanov and Paul McJones.
  *Elements of Programming*.
  Authors' edition.
  Semigroup Press, June 2019.
  ISBN 978-0-578-22214-1.
  First published by Addison-Wesley Professional, June 2009, ISBN 978-0-321-63537-2. <https://elementsofprogramming.com>.
  BibTeX key `Stepanov_Elements_of_Programming` in [`papers/mybiblio.bib`](../papers/mybiblio.bib).

## Revisions

- 2026-12-02. First draft.
- 2026-12-03. Corrected the refusal test in "One mechanism".
  The first draft applied `reference_constructs_from_temporary_v` to the type the accessor yields, which is `false` for an owner that is an rvalue and would have let the refused cell of the table compile and dangle.
  Found in review; see the plan's [Review findings](plan/reference-parity.md#review-findings).
- 2026-12-03. Carried the model past `expected`.
  New sections: [Unit](#unit), [Sums and products](#sums-and-products), [`variant`](#variant), [Instances already in the library](#instances-already-in-the-library), [For a typeclass](#for-a-typeclass).
  The three operations are stated as copy, move and bind done to the held alternative.
  Open points gain the lent unit, the loan to a parameter, and which equality the laws use.
- 2026-12-03. The lend is built on both sides, and the injection follows R3's test.
  "The bias and the injection" and the header of the `expected` evidence say so.
- 2026-12-03. Added [What the language can say](#what-the-language-can-say): `X&&` is an offer to give, an `X&` is not an offer to lend, and `const X&&` announces a departure with nothing on offer, which is what a deleted `const&&` overload is for.
- 2026-12-04. Carried the typeclass work forward.
  New sections: [What a lender warrants](#what-a-lender-warrants), with what owns, the two facts, the grant, the accounting and the scope, and [Where the model came from](#where-the-model-came-from).
  Open points: the three words are narrowed to the operation reading, and the copyable mutable lender, a wrapper over `X&&`, a value result that is itself a lender, the reference result of `fmap`, and what the rules leave to an author are added.
  The ledger is named as a way to state the term of a loan.
- 2026-12-04. [What owns](#what-owns): a reference member is the hard case for the definition, because a reference is not an object and can own by lifetime extension.
- 2026-12-04. What "warrant" means: certifying a fact, with the fault on the one who certified it when it is false.
- 2026-12-04. Open points settled with the Lean plan: owning is on objects, and a mutable loan is shared.
  The plan is linked.
- 2026-12-04. Owning as an as-if rule: what the destructor always destroys, with an invented owner for a shared one.
- 2026-12-04. What the Lean model has shown about owning, after its first two stages.
- 2026-12-04. And about the literal reference, after the third.
- 2026-12-04. And about temporaries.
  What the Lean model says of the warrant, the refusal test and the ledger, with all nine stages built.
- 2026-12-04. [Values and places](#values-and-places): one 5, an object as a place, and what that says of a copied handle.
  Thinking aloud, and marked as such.
- 2026-12-04. [Values and places](#values-and-places), at its end: places and physical memory are probably not isomorphic, where the Lean model already says so, and what that leaves out.
- 2026-12-04. The same section, after that: the order of pointers, partial for a place and total for memory, with `void*` as the special case.
- 2026-12-04. The same section, after that: raw memory, `std::byte` as `char` with capabilities removed, and the aside on `std::octet`.
- 2026-12-04. The same section, after that: the structural types of P3861R1, adopted in Búzios, and what its equivalence for `optional<T&>` says about which equality.
- 2026-12-04. [State and time](#state-and-time): a run as the function over time, and ask the accessor as a definition by observation.
  A place reused is noted under Open points, for later.
- 2026-12-04. The reading of a copied immunity is settled: one loan, any number of names, no order among them.
  The Lean ledger follows it.
- 2026-12-04. [The accounting](#the-accounting): Steve was at the talk; the slides are the source because Steve trusts them over memory.
- 2026-12-04. [`variant`](#variant): R3's deleted twin does not go in `FUN`; the sentence that said it did is corrected.
  New open point, how `FUN` refuses a temporary, with the probe in `probes/variant-fun.cpp`.
- 2026-12-05. [Appendix: the stolen referent](#appendix-the-stolen-referent): the `boost::optional<T&>` defect in words and code, with a program to run, and what `std::move` of an expression warrants.
- 2026-12-05. [An example away from the language](#an-example-away-from-the-language): a draft email the session owned, gave to a mail service, and now has to be lent, for intuition.
- 2026-12-05. [Move, copy and regular types](#move-copy-and-regular-types): a copy is a valid move, the moved-from state as a warrant, and Stepanov's regular types.
- 2026-12-05. [References](#references), with *Elements of Programming*.
- 2026-12-05. Sentences about the author no longer use a gendered pronoun.
- 2026-12-06. Phase 18 of the Lean model cited back.
  The term of a loan is computed from the run once the warrant is claimed.
  A shared owner is a handle onto a count, and `shared_ptr` does not lend under the warrant as stated.
  A reference read from a lender is a second place the accounting does not fit.
  The special cases of literal references gain the new extension paths and contexts.
- 2026-12-08. What declares a loan, as Steve ruled on 7 December: a type, for its principal read, or not at all, and truly in every state.
  [What a lender warrants](#what-a-lender-warrants) had the warrant made per alternative, and now says that of the facts only.
  [Two facts, kept apart](#two-facts-kept-apart) had a reference template argument as a declaration, and it is not one.
- 2026-12-10. [For a typeclass](#for-a-typeclass) follows Steve's rulings of 7 to 10 December: the plain verbs decay a reference result and a named form keeps it, the warrant of a function is assumed, a member `transform` is refused on an rvalue owner that does not lend, and a value result that declares it lends is refused from an rvalue that does not.
  The open points on a reference result from `fmap` and on a value result that is itself a lender are settled.
- 2026-12-22. [The accounting](#the-accounting) follows the reading of a copied immunity taken on 4 December.
  Its table had a loan passed on as a further immunity issued by the holder, which is the reading that was dropped.
- 2026-12-23. [For a typeclass](#for-a-typeclass) follows Steve's ruling of 23 December: a monadic operation does not refuse a result that refers into an rvalue owner, and the obligation is stated.
  The refusals at a constructor, a conversion and a fallback stand.
  The account of a right and of an immunity is marked as Steve's reading, and [Values and places](#values-and-places) says which of its points is settled.
- 2026-12-25. [For a typeclass](#for-a-typeclass) follows Steve's ruling of 25 December: the named form that keeps a reference result does not refuse one from an rvalue operand.
