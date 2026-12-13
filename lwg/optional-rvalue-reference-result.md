# `transform` and `and_then` on an rvalue `optional<T>` can return a reference into the expiring object

**Section:** 22.5.3.8 [optional.monadic]

**Submitter:** Steve Downey

**Status:** draft, not yet submitted

## Discussion

The constructors of `optional<T&>` refuse to bind to the contained value of an rvalue `optional<U>`.
The constructor from `optional<U>&&` is defined as deleted when `reference_constructs_from_temporary_v<T&, U>` is `true`, and is not viable when `T&` cannot bind to `U` at all ([optional.ref.ctor]).
The contained value of an rvalue `optional` is treated as a temporary.

The rvalue overloads of `transform` and `and_then` in the primary template do not follow that rule.
For `transform`, `U` is `remove_cv_t<invoke_result_t<F, decltype(std::move(val))>>`, which may be an lvalue reference type, and an lvalue reference type is a valid contained type for `optional` ([optional.optional.general]).
For `and_then`, the result is whatever specialization of `optional` the callable returns, `optional<V&>` included.
A callable that returns a reference into its argument therefore yields an `optional<T&>` that refers into an object destroyed at the end of the full-expression:

```cpp
#include <cstdio>
#include <optional>
#include <string>

std::optional<std::string> make() { return std::string(64, 'v'); }

int main() {
    auto r = make().transform([](const std::string& s) -> const std::string& { return s; });
    std::printf("%c\n", (*r)[0]);   // r refers into the destroyed optional
}
```

```cpp
#include <cstdio>
#include <optional>
#include <string>

std::optional<std::string> make() { return std::string(64, 'v'); }

int main() {
    auto r = make().and_then([](std::string&& s) { return std::optional<std::string&>(s); });
    std::printf("%c\n", (*r)[0]);   // r refers into the destroyed optional
}
```

With `-std=c++26 -fsanitize=address`, AddressSanitizer reports a stack-use-after-scope for both programs, with libstdc++ on GCC 16 and with libc++ on Clang 23.
On Compiler Explorer, with GCC trunk: https://godbolt.org/z/K3cdbG3oh and https://godbolt.org/z/bT5b3f6qE.

Before `optional<T&>` was added, a reference `U` made `transform` ill-formed, and `and_then` could not return an `optional` of a reference.
The hazard is new in C++26, and refusing it breaks no code that was valid before.

**What the resolution refuses.**
It defines the rvalue overloads as deleted when the result is a reference.
That also refuses a correct use: projecting an rvalue `optional<T>` to a reference to an object it does not own, such as `find_index(k).transform([&](std::size_t i) -> X& { return items[i]; })`.
The library cannot tell a reference into the argument from a reference to something else.
A caller who means it can name the `optional`, which selects the lvalue overloads.
The lvalue overloads are unchanged, and so are the monadic operations of `optional<T&>`, whose rvalue does not own its referent.

**Why deleted, and not a constraint or a *Mandates*.**
A constraint is not enough: with the rvalue overload removed from the candidate set, overload resolution selects the `const&` overload, which binds the rvalue and gives the same dangling reference.
A *Mandates* element would work, but a requires-expression could not see it.
A deleted overload, as the constructors of `optional<T&>` already use, makes the requires-expression false.
An implementation can add a deleted overload constrained on the result type.
A model of that, with deduced return types, compiles and refuses as intended on GCC 16, GCC trunk, Clang 23 and Clang trunk.

**Related issues.**
LWG 4642 changes how the same paragraphs name the type of the contained value.
The resolution below refers to `U` as those paragraphs define it, so it does not depend on the outcome of LWG 4642.
LWG 4509 concerns the *Returns* element of `transform`, which the resolution does not touch.

## Proposed resolution

This wording is relative to N5054.

Modify 22.5.3.8 [optional.monadic] as indicated:

> ```
> template<class F> constexpr auto and_then(F&& f) &&;
> template<class F> constexpr auto and_then(F&& f) const &&;
> ```
>
> -4- Let `U` be `invoke_result_t<F, decltype(std::move(val))>`.
>
> -5- *Mandates:* `remove_cvref_t<U>` is a specialization of `optional`.
>
> -6- *Effects:* Equivalent to:
>
> ```
> if (*this) {
>   return invoke(std::forward<F>(f), std::move(val));
> } else {
>   return remove_cvref_t<U>();
> }
> ```
>
> <ins>-?- *Remarks:* These overloads are defined as deleted if `remove_cvref_t<U>` is `optional<V&>` for some type `V`.
> [*Note ?:* As for the constructors of `optional<T&>` from an rvalue `optional` ([optional.ref.ctor]), the contained value of an rvalue `optional` is treated as a temporary.
> — *end note*]</ins>
>
> [...]
>
> ```
> template<class F> constexpr auto transform(F&& f) &&;
> template<class F> constexpr auto transform(F&& f) const &&;
> ```
>
> -10- Let `U` be `remove_cv_t<invoke_result_t<F, decltype(std::move(val))>>`.
>
> -11- *Mandates:* `U` is a valid contained type for `optional`. [...]
>
> -12- *Returns:* If `*this` contains a value, an `optional<U>` object whose contained value is direct-non-list-initialized with `invoke(std::forward<F>(f), std::move(val))`; otherwise, `optional<U>()`.
>
> <ins>-?- *Remarks:* These overloads are defined as deleted if `U` is a reference type.
> [*Note ?:* As for the constructors of `optional<T&>` from an rvalue `optional` ([optional.ref.ctor]), the contained value of an rvalue `optional` is treated as a temporary.
> — *end note*]</ins>
