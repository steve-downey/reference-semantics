# Literal references: a sweep for special cases

Everything in this file is an agent's inference from the draft and two compilers, made on 27 December 2026.
None of it is confirmed by the author.
The classifications are evidence for a ruling and not rulings.

It bears on [literal-reference-cases](rules.md#literal-reference-cases), which is OPEN because the list in [`Reference.lean`][lean-reference] is not known to be complete.
That list and its history are in [reference-special-cases][od-special].

## The author's rulings, 28 December 2026

The author ruled on the twenty-two unclear candidates, one at a time; each section below carries its ruling.
The classifications of (a) and (b) are still the agent's and were not put to the author.

- **New constructors of `Special`, six:** [binding-validity](#binding-validity), [reference-type-operand](#reference-type-operand), [reference-capture-of-reference](#reference-capture-of-reference), [reference-member-standard-layout](#reference-member-standard-layout), [reference-member-default-construction](#reference-member-default-construction) and [reference-member-trivially-copyable](#reference-member-trivially-copyable).
  With [expansion-statement-temporaries](#expansion-statement-temporaries), the list gains seven.
  The common mark, in the author's choice: the language holds two accounts of a reference at once.
- **Existing constructors widened, three candidates:** `convertedTemporary` takes [bit-field-binding](#bit-field-binding) and [rvalue-reference-from-converted-lvalue](#rvalue-reference-from-converted-lvalue); `forwardingReference` takes [reference-partial-ordering](#reference-partial-ordering).
- **Follow from the account, nine:** [temporary-cv-from-reference](#temporary-cv-from-reference) and [extended-temporary-in-constant-expression](#extended-temporary-in-constant-expression) from ownership by `lifetimeExtension`; [rvalue-reference-member-copy](#rvalue-reference-member-copy) from `referenceMemberIsLvalue`; [contract-predicate-constification](#contract-predicate-constification), [copy-capture-of-reference](#copy-capture-of-reference), [union-reference-member](#union-reference-member), [rvalue-reference-template-parameter](#rvalue-reference-template-parameter), [unknown-reference-in-constant-evaluation](#unknown-reference-in-constant-evaluation) and [structured-binding-decltype](#structured-binding-decltype) from the binding.
- **Not list items, four:** [implicit-object-rvalue-binding](#implicit-object-rvalue-binding) and [reference-binding-ranking](#reference-binding-ranking) belong to overload resolution; [rvalue-reference-handler](#rvalue-reference-handler) is about exceptions; [rvalue-reference-to-function](#rvalue-reference-to-function) is about functions, which are not objects.

Nothing is built yet: the constructors and the widened descriptions are work for `overload/Overload/Object/Reference.lean`.
Not swept, and still open: coroutine reference parameters and the conditional operator's reference binding.

## How the sweep was made

The test is the author's, of 4 December 2026: a member is a rule the language has for references that follows from no account of what a reference is.
The model takes the rebinding reference as primitive, a pointer object with an authored read.
A literal reference is a binding and no object, and each rule for one that does not follow from that is a named exception.

Each candidate below is a normative rule specific to references that is not a constructor of `Special`.
It is put in one of three classes.

- **(a)** A special case by that definition.
- **(b)** Follows from the account: from the pointer object, or from a binding that is no object, or from a constructor already in `Special`.
- **(c)** Unclear. The argument both ways is given.

The doubtful ones are in (c).
Only the expansion statements are in (a), because the author has already named them as missing.

Citations are to tag `n5054` of the draft, by stable name, paragraph, bullet and, where the count is plain, sentence.
Sentences are counted the way eel.is anchors them; where a note or example falls inside a paragraph, the citation stops at the paragraph or bullet.

The probes are `probes/literal-reference-<slug>.cpp`, with their cases in [`probes/run.sh`](probes/run.sh).
They were compiled with `g++-16` and `clang++-23`, `-std=c++26 -fsanitize=address,undefined`.
"Ill-formed" means the compiler refused the case; for several that is the result the rule predicts.

## Summary

Classes: one in (a), twenty-two in (c), and eighteen in (b).

| Slug | Citation | Class | Probe |
| --- | --- | --- | --- |
| [expansion-statement-temporaries](#expansion-statement-temporaries) | class.temporary#8, #9 | (a) | GCC does not extend the enumerating case; Clang crashes on it; both extend the destructuring case |
| [binding-validity](#binding-validity) | dcl.ref#6 | (c) | the sanitizer flags the binding, not the same pointer |
| [bit-field-binding](#bit-field-binding) | class.bit#3.sentence-2 | (c) | `const int&` keeps the old value |
| [rvalue-reference-from-converted-lvalue](#rvalue-reference-from-converted-lvalue) | dcl.init.ref#5.4.2 | (c) | `double&&` binds an `int` lvalue and can be written |
| [temporary-cv-from-reference](#temporary-cv-from-reference) | dcl.init.ref#5.3, #5.4.2 | (c) | write through cast-away const is refused in constant evaluation |
| [extended-temporary-in-constant-expression](#extended-temporary-in-constant-expression) | expr.const.init#1, #8.2 | (c) | usable at namespace scope; no pointer can do it |
| [reference-type-operand](#reference-type-operand) | expr.sizeof#2, expr.alignof#3, expr.typeid#5 | (c) | `sizeof(char&)` is 1, the member is 8 |
| [contract-predicate-constification](#contract-predicate-constification) | expr.prim.id.unqual#7.2, #6.1 | (c) | GCC: referent const, pointee not; Clang has no contracts |
| [copy-capture-of-reference](#copy-capture-of-reference) | expr.prim.lambda.capture#10.sentence-3 | (c) | the closure holds a copy of the referent |
| [reference-capture-of-reference](#reference-capture-of-reference) | expr.prim.lambda.capture#13.sentence-1 | (c) | valid after the reference dies; the pointer analogue is a use after return |
| [union-reference-member](#union-reference-member) | class.union.general#4.sentence-4 | (c) | ill-formed by design |
| [reference-member-standard-layout](#reference-member-standard-layout) | class.prop#2.1 | (c) | not standard-layout; same size as the pointer class |
| [reference-member-default-construction](#reference-member-default-construction) | class.default.ctor#2.1, dcl.init.aggr#6.3 | (c) | deleted like a const pointer; `{}` refused where the const pointer is null |
| [rvalue-reference-member-copy](#rvalue-reference-member-copy) | class.copy.ctor#10.3, #15.2 | (c) | not copy-constructible, move-constructible |
| [reference-member-trivially-copyable](#reference-member-trivially-copyable) | class.prop#1 | (c) | trivially copyable; `memcpy` rebinds the member |
| [implicit-object-rvalue-binding](#implicit-object-rvalue-binding) | over.match.funcs.general#5.sentence-3 | (c) | an rvalue binds the unqualified member, not the `&` one |
| [rvalue-reference-handler](#rvalue-reference-handler) | except.handle#1.sentence-2 | (c) | ill-formed by design |
| [rvalue-reference-template-parameter](#rvalue-reference-template-parameter) | temp.param#12.2 | (c) | ill-formed by design |
| [unknown-reference-in-constant-evaluation](#unknown-reference-in-constant-evaluation) | expr.const.core#9.sentence-3 | (c) | the reference works, the pointer does not |
| [rvalue-reference-to-function](#rvalue-reference-to-function) | dcl.init.ref#5.3.1, expr.call#15 | (c) | every such expression is an lvalue |
| [reference-binding-ranking](#reference-binding-ranking) | over.ics.rank#3.2.3, #3.2.4 | (c) | as the rule says |
| [reference-partial-ordering](#reference-partial-ordering) | temp.deduct.partial#9.1 | (c) | as the rule says |
| [structured-binding-decltype](#structured-binding-decltype) | dcl.type.decltype#1.1, dcl.struct.bind#7, #8 | (c) | as the rule says |
| [reference-storage](#reference-storage) | dcl.ref#4, basic.life#3, class.mem.general#7 | (b) | none |
| [no-reference-compounds](#no-reference-compounds) | dcl.ref#5.sentence-1, dcl.ref#1, dcl.mptr#4 | (b) | none |
| [reference-must-be-bound](#reference-must-be-bound) | dcl.ref#5.sentence-2, dcl.init.ref#1, #3, dcl.init.general#9, #5 | (b) | none |
| [no-rebinding](#no-rebinding) | dcl.init.ref#2 | (b) | none |
| [reference-cv-qualification](#reference-cv-qualification) | dcl.ref#1.sentence-3 | (b) | none |
| [mutable-reference-member](#mutable-reference-member) | dcl.stc#8 | (b) | none |
| [reference-compatibility](#reference-compatibility) | dcl.init.ref#4.sentence-2 | (b) | none |
| [reference-template-argument](#reference-template-argument) | temp.arg.nontype#6 | (b) | none |
| [constexpr-unknown-representation](#constexpr-unknown-representation) | expr.const.core#1 | (b) | none |
| [failed-dynamic-cast](#failed-dynamic-cast) | expr.dynamic.cast#10 | (b) | none |
| [extended-temporary-destruction-order](#extended-temporary-destruction-order) | class.temporary#11 | (b) | none |
| [list-initialized-reference](#list-initialized-reference) | dcl.init.list#3.10 | (b) | none |
| [virtual-base-binding-outside-lifetime](#virtual-base-binding-outside-lifetime) | basic.life#8.3 | (b) | none |
| [reference-expression-type](#reference-expression-type) | expr.type#1 | (b) | none |
| [decltype-of-reference-entity](#decltype-of-reference-entity) | dcl.type.decltype#1.3 | (b) | none |
| [handler-reference](#handler-reference) | except.handle#16 | (b) | none |
| [temporary-binding-traits](#temporary-binding-traits) | meta.unary.prop | (b) | none |
| [reference-constexpr-variable](#reference-constexpr-variable) | expr.const.init | (b) | none |

## Class (a)

## expansion-statement-temporaries

**Citation.** class.temporary#8 (enumerating expansion statements) and class.temporary#9 (iterating and destructuring ones).

**Class.** (a), as the author has already said in [reference-special-cases][od-special].

**Reasoning.** A temporary made in the initializer and not bound to the reference still persists for the reference's lifetime.
That is the rule of the range-based `for`, `forRangeInitializer`, carried to two more contexts.
It follows from nothing about a binding.

**Probe.** `literal-reference-expansion-temporaries`.
Case 1, enumerating, each element `pass(X{n})`, where `pass` returns its parameter: GCC destroys each temporary before the body runs (`~X1 body1:dead`), and ASan reports a stack use after scope.
So GCC 16 does not implement /8 as written.
Clang 23 crashes in the front end on the same case.
Case 2, destructuring, `pass(P{X{1}, X{2}})`: both compilers keep the aggregate alive through the body and destroy it after.
Case 3, the same structured binding outside an expansion statement: both destroy the aggregate at the end of the declaration, as class.temporary#10 says, and ASan reports the read.
The iterating form is not probed: its element count is computed in a `consteval` lambda, which a runtime range with a printing destructor cannot satisfy.

## Class (c)

## binding-validity

**Citation.** dcl.ref#6.sentence-1 and dcl.ref#6.sentence-2: binding a reference to a function or object through a glvalue that is not call-compatible or not type-accessible is undefined.
The last sentence of dcl.ref#6: evaluating a reference before its initialization is undefined.
The note there: a reference in a well-defined program cannot refer to a null pointer value.

**Class.** (c).

**Ruling.** A special case, by the author, 28 December 2026: the language makes the binding undefined where a pointer store would be defined. To be a cited constructor of `Special`.

**For (a).** Under the rebinding account the binding is a pointer store, and forming a pointer to the wrong type, to a misaligned place or from a null value is defined; only the read is undefined.
The language makes the binding itself the undefined act.
A pointer with static storage duration also reads as null before its dynamic initialization, where a reference has no such state.

**For (b).** A binding that names no object is no binding; the rule says only that a literal reference always names something.
The model already has `null_reference` and `binds_outside_lifetime` from this paragraph, outside `Special`.

**Probe.** `literal-reference-binding-validity`.
Both compilers' UBSan report "reference binding to null pointer" for `int& r = *np;` and "reference binding to misaligned address" for a reference to `buf + 1`, with neither reference read.
The two pointer analogues run clean.

## bit-field-binding

**Citation.** class.bit#3.sentence-2: a non-const reference shall not bind to a bit-field.
The note after it, and dcl.init.ref#5: a `const T&` initialized from a bit-field lvalue binds to a temporary holding its value.

**Class.** (c).

**Ruling.** Not a new case, by the author, 28 December 2026: it is `convertedTemporary`, the reference binding a materialized copy and not its initializer. That constructor's description is to be widened to cover bit-fields and rvalue references.

**For (a).** The types are the same, so this is not `convertedTemporary` as its docstring states it ("an expression of another type").
A pointer to a bit-field is ill-formed; the language instead makes the reference refer to a hidden copy.

**For (b).** It is the same outcome as `convertedTemporary`: a reference to const that does not refer to its initializer, by way of a materialized temporary.
Widening that constructor's description may be enough.

**Probe.** `literal-reference-bit-field-binding`.
Case 1: after the bit-field is written, the reference still reads the old value on both compilers (`bit-field 2 reference 1`).
Case 2: `int&` to the bit-field is refused by both.

## rvalue-reference-from-converted-lvalue

**Citation.** dcl.init.ref#5.4.2: when the referenced type is not reference-related to the initializer's, the initializer is converted to a prvalue and the reference binds the materialized result.

**Class.** (c).

**Ruling.** Not a new case, by the author, 28 December 2026: it is `convertedTemporary`, the reference binding a materialized copy and not its initializer. That constructor's description is to be widened to cover bit-fields and rvalue references.

**For (a).** It lets an lvalue initialize an rvalue reference when the types differ, which dcl.init.ref#5 refuses when they are the same.
The temporary is not const, so a write through the reference changes a copy and not the named variable.

**For (b).** The citation is the one `convertedTemporary` already carries.
Its docstring says "a reference to const"; the rule covers both kinds of reference, so this may be the same case misdescribed.

**Probe.** `literal-reference-rvalue-converted-lvalue`.
Case 1, `double&& r = i; r = 5;`: both print `i 1 r 5`.
Case 2, `int&& r = i;`: both refuse.

## temporary-cv-from-reference

**Citation.** dcl.init.ref#5.3, the sentence beginning "If the converted initializer is a prvalue": the materialized temporary is considered to have the reference's cv-qualification.
dcl.init.ref#5.4.2 says the same for the converted case.

**Class.** (c).

**Ruling.** Follows from ownership, by the author, 28 December 2026: `lifetimeExtension` makes the reference the temporary's owner, and an owner declared `const T` owns a const object, as `const int x = 42;` does. Class (b).

**For (a).** The type of the object comes from the reference that binds it, not from the expression that made it.
The same prvalue is a const object under `const int&` and a modifiable one under `int&&`.

**For (b).** It follows from lifetime extension read as ownership: the reference owns the temporary, and a `const` owner owns a const object.

**Probe.** `literal-reference-temporary-cv`.
Case 1, `const int& x = 42; const_cast<int&>(x) = 1;` in a `constexpr` function: both refuse the constant evaluation; GCC says "modifying a const object".
Case 2, `int&& x = 42; x = 1;`: both accept, `z 1`.

## extended-temporary-in-constant-expression

**Citation.** expr.const.init#1, the sentence beginning "For any constituent reference": the values of a temporary extended by a variable's reference are constituent values of the variable.
expr.const.init#8.2: such a temporary of const literal type is potentially usable in constant expressions.

**Class.** (c).

**Ruling.** Follows from ownership, by the author, 28 December 2026: a temporary the reference owns by `lifetimeExtension` is part of the variable's value, and these rules say no more than that. Class (b).

**For (a).** These rules give the extended temporary a status no pointer can reach: there is no way to make a `constexpr` pointer to a temporary.

**For (b).** If the reference owns the temporary, as `lifetimeExtension` already says, the temporary is part of the variable's value, and these rules say no more than that.

**Probe.** `literal-reference-extended-constant`.
Case 1, `constexpr const int& r = 42;` at namespace scope, then `static_assert(r == 42)`: both accept.
Case 2, the same at block scope: both refuse, since the temporary is automatic.
Case 3, `constexpr const int* p = &static_cast<const int&>(42);`: both refuse.

## reference-type-operand

**Citation.** expr.sizeof#2.sentence-1, expr.alignof#3.sentence-1 and expr.typeid#5.sentence-2: applied to a reference type, `sizeof`, `alignof` and `typeid` answer for the referenced type.

**Class.** (c).

**Ruling.** A special case, by the author, 28 December 2026: the type measures the referent while a member of that type takes a pointer's storage, and no one account gives both. To be a cited constructor of `Special`.

**For (a).** These are rules about the type-id, not about an expression, so expr.type#1 does not explain them.
A pointer type has its own size; a binding has none, and the language chose the referent's.
The same reference as a member takes a pointer's storage (class.mem.general#7), so `sizeof` of the type and of the member disagree.

**For (b).** The note in dcl.ref#1 calls a reference a name of an object, and the operators measure what is named.
That is the binding account read literally.

**Probe.** `literal-reference-type-operand`.
Both: `sizeof(char&)` 1, `alignof(char&)` 1, a struct holding one `char&` has size 8 and alignment 8, and `typeid(const int&) == typeid(int)`.

## contract-predicate-constification

**Citation.** expr.prim.id.unqual#7.2: in a contract predicate, a variable or template parameter of type reference to `T` declared outside the assertion reads as `const T`.
expr.prim.id.unqual#6.1: a result binding of a function returning reference to `T` has type `const T`.

**Class.** (c).

**Ruling.** Follows from the binding, by the author, 28 December 2026: a reference is a name for its referent, so making the name const makes the referent const; there is no reference object to be const instead. Class (b).

**For (a).** A pointer variable becomes `T* const`: the pointer is const and the pointee is not.
The reference's referent becomes const, so the rule is deep for references and shallow for pointers, and it lists references on their own.

**For (b).** If the reference is a name for the referent, const-ifying the name const-ifies the referent; there is no reference to make const.

**Probe.** `literal-reference-contract-constification`.
GCC 16: `pre(++r > 0)` on `int& r` is refused ("increment of read-only location"), `pre(++*p > 0)` on `int* p` compiles, and `post(r : ++r > 0)` on a function returning `int&` is refused.
Clang 23 does not parse contract assertions, so it refuses all three for that reason.

## copy-capture-of-reference

**Citation.** expr.prim.lambda.capture#10.sentence-3: the member declared for an entity captured by copy has the referenced type if the entity is a reference to an object, and stays a reference if it is a reference to a function.

**Class.** (c).

**Ruling.** Follows from the binding, by the author, 28 December 2026: a binding is no object, so there is nothing to copy but the referent, as with `auto x = r;`. Class (b).

**For (a).** Under the rebinding account, copying the reference copies the pointer.
The language copies the referent instead, and treats references to functions the other way.

**For (b).** A binding is no object, so there is nothing to copy but the referent, as with `auto x = r;`.

**Probe.** `literal-reference-copy-capture`.
Both: after the referent is changed, the closure still returns the old value, and a closure capturing one `char&` by copy has size 1.

## reference-capture-of-reference

**Citation.** expr.prim.lambda.capture#13.sentence-1: an odr-use of a reference captured by reference refers to the entity it is bound to, not to the captured reference.
The note: validity depends on the referent's lifetime, not the reference's.

**Class.** (c).

**Ruling.** A special case, by the author, 28 December 2026: [basic.life]/3 gives the reference a lifetime as a pointer has, and this rule lets the closure outlive it; two accounts at once mark an exception. To be a cited constructor of `Special`.

**For (a).** basic.life#3 ends a reference's lifetime as if it were a scalar object requiring storage, which is the pointer account, and the model cites it for `State.endRefs`.
This rule says a closure may outlive the reference it captured, which the pointer account forbids.
The two rules disagree about what a reference is.

**For (b).** Under the binding account there is nothing to capture but the referent, so capturing a binding by reference captures its referent.

**Probe.** `literal-reference-reference-capture`.
Case 1, a closure capturing a reference parameter by reference, called after the function returns: both run clean and print 2.
Case 2, the same with a pointer parameter: ASan reports a stack use after return on both.

## union-reference-member

**Citation.** class.union.general#4.sentence-4: a union with a non-static data member of reference type is ill-formed.

**Class.** (c).

**Ruling.** Follows from the binding, by the author, 28 December 2026: an inactive member would be a reference that is not bound, and a literal reference is always bound, as reference-must-be-bound says. Class (b).

**For (a).** A union may hold a pointer member, even a const one, and the default constructor rule alone would handle an unbound member.
The outright ban is beyond what either account needs.

**For (b).** An inactive variant member would be a binding that is not bound, and a literal reference must always be bound.

**Probe.** `literal-reference-union-member`.
Case 1, a union with an `int&` member: both refuse.
Case 2, a union with an `int* const` member: both accept.

## reference-member-standard-layout

**Citation.** class.prop#2.1: a standard-layout class has no non-static data member of reference type.
Against it, class.mem.general#7: a reference member has the size, alignment and offset of a pointer member.

**Class.** (c).

**Ruling.** A special case, by the author, 28 December 2026: the member has a pointer's layout and the class is denied the guarantees a pointer member keeps; two accounts at once mark an exception. To be a cited constructor of `Special`.

**For (a).** The Standard gives the member a pointer's layout and then denies the class the layout guarantees that a pointer member would keep.

**For (b).** A binding has no layout of its own to guarantee; class.mem.general#7 is the pointer account and class.prop#2.1 is the binding account, and each holds where it is stated.

**Probe.** `literal-reference-member-standard-layout`.
Both: `struct { int& m; int n; }` is not standard-layout, `struct { int* m; int n; }` is, and both have size 16.

## reference-member-default-construction

**Citation.** class.default.ctor#2.1: a reference member with no default member initializer deletes the defaulted default constructor.
dcl.init.aggr#6.3: an aggregate element of reference type with neither an initializer nor a default member initializer is ill-formed.

**Class.** (c).

**Ruling.** A special case, by the author, 28 December 2026: it sits beside `referenceMemberDeletesAssignment`, on the same footing, and aggregate initialization parts from a const pointer. To be a cited constructor of `Special`.

**For (a).** `referenceMemberDeletesAssignment` is already in `Special`, though class.copy.assign#7 treats a const member the same.
By the same reasoning this one belongs beside it.
And in aggregate initialization the reference parts from a const pointer: `{}` leaves an `int* const` null and refuses an `int&`.

**For (b).** A reference member behaves as a `T* const` under class.default.ctor#2; it must be bound, and nothing can bind it by default.
The model already proves `reference_member_must_be_bound` from these two paragraphs.

**Probe.** `literal-reference-member-default-construction`.
Case 1: the `int&` and `int* const` classes are both not default constructible, the `int*` class is.
Case 2: `R r{};` with an `int&` member is refused by both.
Case 3: `C c{};` with an `int* const` member is accepted and the member is null.

## rvalue-reference-member-copy

**Citation.** class.copy.ctor#10.3: a non-static data member of rvalue reference type deletes the defaulted copy constructor.
class.copy.ctor#15.2: the implicitly-defined copy or move constructor initializes such a member with `static_cast<T&&>(x.m)`.

**Class.** (c).

**Ruling.** Follows from an existing case, by the author, 28 December 2026: `x.m` is an lvalue by `referenceMemberIsLvalue`, and an rvalue reference cannot bind an lvalue; the deleted copy and the cast in the move are that fact. Class (b).

**For (a).** A pointer member is copied whatever the read it is authored with.
The rule is stated outright for rvalue references.

**For (b).** It follows from `referenceMemberIsLvalue` and dcl.init.ref#5: `x.m` is an lvalue, and an rvalue reference cannot bind it.
The cast in the move constructor is that same fact worked around.

**Probe.** `literal-reference-rvalue-member-copy`.
Case 1: both say not copy constructible and move constructible, and the moved-to member refers to the original referent.
Case 2: copying from an lvalue is refused by both as a use of a deleted function.

## reference-member-trivially-copyable

**Citation.** class.prop#1: a class is trivially copyable if it has an eligible trivial copy or move operation and a trivial destructor, which a class whose only member is a reference has.
basic.types.general#3: copying the bytes of one trivially copyable object into another gives it the same value.
Against both, dcl.init.ref#2.sentence-1: a reference cannot be changed to refer to another object after initialization.

**Class.** (c).

**Ruling.** A special case, by the author, 28 December 2026: the rules together let `memcpy` do what deleted assignment prevents; two accounts at once mark an exception. To be a cited constructor of `Special`. Whether to raise the conflict as a core question is recorded separately and not decided.

**For (a).** The rules together let `memcpy` do what assignment is deleted to prevent.

**For (b).** It is the pointer account showing through the layout of class.mem.general#7, and dcl.init.ref#2 is about the language's own operations only.

**Probe.** `literal-reference-member-trivially-copyable`.
Both: trivially copyable 1, copy assignable 0; after `memcpy` from a second object, the member reads the second referent and its address is that referent's.
No sanitizer report.
Whether that is defined is exactly what is in question.

## implicit-object-rvalue-binding

**Citation.** over.match.funcs.general#5.sentence-3: for a member function with no ref-qualifier, an rvalue can bind the implicit object parameter, an lvalue reference to possibly non-const `X`.

**Class.** (c).

**Ruling.** Not a list item, by the author, 28 December 2026: the implicit object parameter is a device of overload resolution, `this` is a pointer, and the exception restores what a pointer allows. The overload model already has it.

**For (a).** It is an exception to dcl.init.ref#5.2, which forbids binding a non-const lvalue reference to an rvalue.
over.ics.rank#3.2.3 then excludes this parameter from the rvalue-binding preference.

**For (b).** The implicit object parameter is a device of overload resolution; `this` is a pointer, and the exception only restores what the pointer already allows.
The overload model has this sentence already (`Overload.Program.userSequence`).

**Probe.** `literal-reference-implicit-object-rvalue`.
Case 1, `S{}.f()` with no ref-qualifier: both accept.
Case 2, `S{}.g()` with `&`: both refuse.

## rvalue-reference-handler

**Citation.** except.handle#1.sentence-2: the exception-declaration shall not denote an rvalue reference type.

**Class.** (c).

**Ruling.** Not a list item, by the author, 28 December 2026: the reason is about exceptions, a handler sharing the exception object, and not about what a reference is.

**For (a).** Nothing in either account rules out an rvalue reference to the exception object; a pointer with a moving read could name it.

**For (b).** The exception object is an lvalue the handler shares, and an rvalue reference to it would invite a move that leaves a rethrow with a moved-from object.
That is a reason about exceptions, not about references.

**Probe.** `literal-reference-rvalue-handler`.
Case 1, `catch (int&& e)`: both refuse.
Case 2, `catch (int& e)`: both accept.

## rvalue-reference-template-parameter

**Citation.** temp.param#12.2: an lvalue reference type is structural; an rvalue reference type is not listed.

**Class.** (c).

**Ruling.** Follows from the binding, by the author, 28 December 2026: a reference template argument is an lvalue with static storage, and an rvalue reference cannot bind one without a cast, so the parameter could never be used. Class (b).

**For (a).** A pointer is structural whatever read it is authored with, so the rebinding account gives no reason to exclude the rvalue reference.

**For (b).** A template argument for a reference parameter must be an lvalue with static storage, and an rvalue reference cannot bind one without a cast; the parameter would be useless.

**Probe.** `literal-reference-rvalue-template-parameter`.
Case 1, `template <int&& R>`: both refuse.
Case 2, `template <int& R>`: both accept.

## unknown-reference-in-constant-evaluation

**Citation.** expr.const.core#9.sentence-3: in a constant evaluation, a reference not usable in constant expressions is treated as bound to an unspecified object of the referenced type whose lifetime covers the evaluation.

**Class.** (c).

**Ruling.** Follows from the binding, by the author, 28 December 2026: naming a binding designates its referent without reading anything, and a binding always has a referent, so there is nothing to read and nothing to fail. Class (b).

**For (a).** A pointer parameter in the same place cannot be read at all, so the language assumes a referent for a reference that it does not assume for a pointer.
This rule invents an object for the reference to name.

**For (b).** Naming a binding designates its referent without reading anything, and a binding always has a referent, so there is nothing to read and nothing to fail.

**Probe.** `literal-reference-unknown-reference-constant`.
Case 1, `static_assert(a.size() == 3)` on a reference parameter `std::array<int, 3>& a`: both accept.
Case 2, `static_assert(p->size() == 3)` on a pointer parameter: both refuse.

## rvalue-reference-to-function

**Citation.** dcl.init.ref#5.3.1: an rvalue reference binds to an lvalue of function type.
expr.call#15: a call returning an rvalue reference to function is an lvalue; the casts and implicit conversions say the same.

**Class.** (c).

**Ruling.** Not a list item, by the author, 28 December 2026: a function is not an object, and the account is about objects.

**For (a).** The rvalue reference to function is an lvalue reference by another spelling, and the language says so case by case.

**For (b).** A function is not an object, so the account, which is about objects, says nothing either way.
It may be outside the question.

**Probe.** `literal-reference-rvalue-function-reference`.
Both: `void (&&rf)() = g;` compiles, `decltype((std::move(g)))` and the `static_cast` form are both `void (&)()`, and `&rf == &g`.

## reference-binding-ranking

**Citation.** over.ics.rank#3.2.3: binding an rvalue reference to an rvalue is better than binding an lvalue reference.
over.ics.rank#3.2.4: binding an lvalue reference to a function lvalue is better than binding an rvalue reference.

**Class.** (c).

**Ruling.** Not a list item, by the author, 28 December 2026: it is how value category reaches overload resolution, and belongs to resolution; the overload model has it as `BetterConv.rvalueBinding`.

**For (a).** Two pointers that differ only in their authored read convert alike, so the account does not rank them.
The ranking is a rule for references alone.

**For (b).** It is how value category reaches overload resolution, and the overload model has it (`Overload.BetterConv.rvalueBinding`).
It may belong to resolution rather than to what a reference is.

**Probe.** `literal-reference-rvalue-binding-preference`.
Both: `f(0)` chooses `f(int&&)` over `f(const int&)`, and `h(g)` chooses `h(void (&)())` over `h(void (&&)())`.

## reference-partial-ordering

**Citation.** temp.deduct.partial#9.1: when both types were references and are otherwise identical, an lvalue reference from the argument template makes the parameter template not at least as specialized.

**Class.** (c).

**Ruling.** Part of `forwardingReference`, by the author, 28 December 2026: it exists to rank `T&` above the forwarding reference. That constructor's description is to cite it; no new constructor.

**For (a).** It exists to rank `T&` above the forwarding reference `T&&`, which is itself in `Special` (`forwardingReference`).

**For (b).** It may be part of the forwarding reference case rather than a case of its own.
The overload model has it (`Overload.PartialOrdering.denies`).

**Probe.** `literal-reference-partial-ordering`.
Both: an lvalue chooses `f(T&)`, an rvalue `f(T&&)`.

## structured-binding-decltype

**Citation.** dcl.type.decltype#1.1: `decltype` of a structured binding is its referenced type.
dcl.struct.bind#7: in the tuple case each binding names the object an invented reference is bound to.
dcl.struct.bind#8: in the class case the referenced type is the member's declared type when that is a reference.

**Class.** (c).

**Ruling.** Follows from the binding, by the author, 28 December 2026: a structured binding is a binding in the account's sense, and `decltype` reports how it was declared. Class (b).

**For (a).** A structured binding is a third kind of name, an alias that is neither a variable nor a reference.
In the tuple case `decltype` hides a reference that exists; in the class case it shows a reference type for a name that is an lvalue.

**For (b).** It is a binding in exactly the account's sense, and `decltype` reports how it was declared, as it does for a reference variable.

**Probe.** `literal-reference-structured-binding-decltype`.
Both: for `auto& [a] = std::tuple<int>{...}`, `decltype(a)` is `int`; for `auto [m] = S{...}` with `int&& m`, `decltype(m)` is `int&&` and `decltype((m))` is `int&`.

## Class (b)

## reference-storage

**Citation.** dcl.ref#4: it is unspecified whether a reference requires storage.
basic.life#3.sentence-2: the lifetime of a reference ends as if it were a scalar object requiring storage.
class.mem.general#7: a reference member has the size, alignment and offset of a pointer member.

**Class.** (b).

**Reasoning.** These are the Standard stating the rebinding account itself: a reference ends and is laid out as a pointer would.
They are evidence for the primitive, not exceptions to it.
They bear on [reference-capture-of-reference](#reference-capture-of-reference), [reference-member-standard-layout](#reference-member-standard-layout) and [reference-member-trivially-copyable](#reference-member-trivially-copyable), where other rules depart from them.

## no-reference-compounds

**Citation.** dcl.ref#5.sentence-1: no references to references, no arrays of references, no pointers to references.
dcl.ref#1, the last sentence: no reference to `void`.
dcl.mptr#4: a pointer to member shall not point to a member of reference type.

**Class.** (b).

**Reasoning.** A binding is no object, so there is nothing to point to, to put in an array, or to refer to.
The pointer to member is the odd one, since the member has storage by class.mem.general#7, but it is the same rule applied to members.

## reference-must-be-bound

**Citation.** dcl.ref#5.sentence-2, dcl.init.ref#1 and dcl.init.ref#3: a reference must be initialized except as a parameter, return type, class member or `extern`.
dcl.init.general#9: default- or value-initialization of a reference is ill-formed.
dcl.init.general#5, the last bullet: zero-initialization of a reference does nothing.

**Class.** (b).

**Reasoning.** A binding that cannot be changed must be made where it is declared.
The member forms are in [reference-member-default-construction](#reference-member-default-construction), which is in (c) only by its parallel with an entry already in `Special`.

## no-rebinding

**Citation.** dcl.init.ref#2.sentence-1: a reference cannot be changed to refer to another object; the note: assignment to it assigns to the referent.

**Class.** (b).

**Reasoning.** This is the definition of the literal reference as a binding, the difference from the rebinding reference that the account starts from.
The model has it as `assignment_writes_referent`.

## reference-cv-qualification

**Citation.** dcl.ref#1.sentence-3: cv-qualified references are ill-formed, except through a typedef-name or decltype-specifier, where the qualifiers are ignored.

**Class.** (b), weakly.

**Reasoning.** A binding is no object and has nothing to qualify, so the qualifier is meaningless and dropped.
Against it: `T* const` is meaningful for the rebinding reference, and silently ignoring the qualifier rather than diagnosing it is a choice.
The overload model has the sentence (`Overload.formConst`).

## mutable-reference-member

**Citation.** dcl.stc#8: `mutable` shall not apply to a member of reference type.

**Class.** (b).

**Reasoning.** `mutable` permits changing a member through a const path, and a reference cannot be changed at all ([no-rebinding](#no-rebinding)).

## reference-compatibility

**Citation.** dcl.init.ref#4.sentence-2: reference-compatible is defined by whether a pointer to one type converts to a pointer to the other.

**Class.** (b).

**Reasoning.** The binding rules are stated through the pointer conversions, which is the rebinding account's own terms.

## reference-template-argument

**Citation.** temp.arg.nontype#6: a constant template parameter, or member, of reference or pointer type shall not refer or point to a temporary, string literal, `typeid` result or `__func__`.
The note at temp.arg.nontype#10.

**Class.** (b).

**Reasoning.** References and pointers are given one rule.

## constexpr-unknown-representation

**Citation.** expr.const.core#1: a class with a non-static data member of reference type has constexpr-unknown representation, as a pointer type does.

**Class.** (b).

**Reasoning.** Reference members are treated as pointer members.

## failed-dynamic-cast

**Citation.** expr.dynamic.cast#10: a failed cast to a pointer type gives the null pointer value; a failed cast to a reference type throws `std::bad_cast`.

**Class.** (b).

**Reasoning.** A binding cannot be to nothing, so the failure cannot be a value of the result type.
This follows from [binding-validity](#binding-validity) under either reading of it.

## extended-temporary-destruction-order

**Citation.** class.temporary#11, the third and fourth sentences: extended temporaries that end together are destroyed in reverse order of construction, interleaved with objects of the same storage duration.

**Class.** (b).

**Reasoning.** Once `lifetimeExtension` makes the temporary live as long as the reference, ordering it as a variable declared there is what follows.

## list-initialized-reference

**Citation.** dcl.init.list#3.10: a reference list-initialized from a list that does not bind directly binds a prvalue made from the list.

**Class.** (b).

**Reasoning.** It reaches the reference through temporary materialization, so `convertedTemporary` and `lifetimeExtension` cover what happens next.

## virtual-base-binding-outside-lifetime

**Citation.** basic.life#8.3: binding a glvalue to a reference to a virtual base class outside the object's lifetime is undefined; basic.life#7 says the same of converting a pointer.

**Class.** (b).

**Reasoning.** One rule for the reference and the pointer.

## reference-expression-type

**Citation.** expr.type#1: an expression of type reference to `T` is adjusted to `T` and designates the referent.

**Class.** (b).

**Reasoning.** This is the authored read of the account, and the model uses it as such (`use_is_use_of_referent`).

## decltype-of-reference-entity

**Citation.** dcl.type.decltype#1.3: `decltype` of an unparenthesized id-expression or member access is the declared type of the entity.

**Class.** (b).

**Reasoning.** It reports the declared type for every entity, reference or not; the reference-specific part is `namedRvalueIsLvalue`, already in `Special`.

## handler-reference

**Citation.** except.handle#16, a note: a handler that declares a reference refers to the exception object, and one that declares an object copies it.

**Class.** (b).

**Reasoning.** It is ordinary binding.
The rvalue-reference ban is separate, in [rvalue-reference-handler](#rvalue-reference-handler).

## temporary-binding-traits

**Citation.** `reference_constructs_from_temporary` and `reference_converts_from_temporary`, in meta.unary.prop.

**Class.** (b).

**Reasoning.** Library predicates that report what dcl.init.ref#5 and class.temporary#6 already decide.
The model has them (`Overload.Program.referenceConstructsFromTemporary`).

## reference-constexpr-variable

**Citation.** expr.const.init, the rules on constituent references and constexpr-referenceable objects: a `constexpr` reference must refer to an object that is constexpr-referenceable, as a `constexpr` pointer must point to one.

**Class.** (b).

**Reasoning.** One rule for both, apart from the extended temporary, which is in [extended-temporary-in-constant-expression](#extended-temporary-in-constant-expression).

## What else the sweep turned up

GCC 16 does not extend the temporaries of an enumerating expansion statement, class.temporary#8, and Clang 23 crashes compiling the same case.
That is a disagreement with the draft in one compiler and a compiler fault in the other, before either bears on the model.

Several (c) entries are already proved or cited in the overload model outside `Special`: [binding-validity](#binding-validity), [reference-member-default-construction](#reference-member-default-construction), [implicit-object-rvalue-binding](#implicit-object-rvalue-binding), [reference-binding-ranking](#reference-binding-ranking) and [reference-partial-ordering](#reference-partial-ordering).
Whether they move into `Special` is a question about the list, not about the language.

Three entries come from the Standard stating the pointer account and other rules departing from it: [reference-capture-of-reference](#reference-capture-of-reference) against basic.life#3, [reference-member-standard-layout](#reference-member-standard-layout) and [reference-member-trivially-copyable](#reference-member-trivially-copyable) against class.mem.general#7.
They are the clearest evidence for the author's point that the language did not decide what a reference is.

Two entries may be misdescriptions of constructors already in `Special` rather than new cases: [bit-field-binding](#bit-field-binding) and [rvalue-reference-from-converted-lvalue](#rvalue-reference-from-converted-lvalue) both fall under `convertedTemporary`'s citation, and its docstring names only a reference to const and another type.

Not swept: coroutine parameters of reference type, the conditional operator's use of reference bindings to find a common glvalue type, and the library's own reference rules beyond the two traits.

[lean-reference]: ../overload/Overload/Object/Reference.lean
[od-special]: ../overload/docs/decisions.md#reference-special-cases
