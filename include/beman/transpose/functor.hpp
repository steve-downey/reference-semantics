// include/beman/transpose/functor.hpp                                -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef BEMAN_TRANSPOSE_FUNCTOR_HPP
#define BEMAN_TRANSPOSE_FUNCTOR_HPP

#include <beman/transpose/detail/typeclass_base.hpp>

#include <concepts>
#include <functional>
#include <optional>
#include <ranges>
#include <type_traits>
#include <utility>

namespace beman::transpose {

namespace detail {
//! \omit
/// The function that ignores its argument and returns `value`: what
/// `replace` maps with. A named type rather than a lambda, because it
/// appears in `replace`'s constraint, and a lambda there is local to each
/// translation unit -- a module that instantiates `replace` would expose it.
template <class VALUE>
struct constant_function {
    VALUE value;

    template <class ARGUMENT>
    constexpr auto operator()(const ARGUMENT &) const
        noexcept(std::is_nothrow_copy_constructible_v<VALUE>) -> VALUE {
        return value;
    }
};
} // namespace detail

// Functor pattern invariants:
// - Instances are single lookup objects that provide fmap(F, T).
// - replace is a derived object operation implemented from fmap.
// - Dispatch happens through a provided object or functor<Concrete>.
// - Keep lookup explicit through typeclass objects, not ADL overloads.

/** CRTP base for Functor instances.
 * `Impl` must provide `fmap(f, container)`; `replace` is derived from it.
 *
 * Every operation carries a computed exception specification: `fmap`'s is
 * `Impl`'s own, and `replace`'s is that of the route it takes, spelled from
 * the same requires-expression the body selects the route by
 * (docs/transpose/decisions.md#operation-noexcept).
 */
template <class Impl>
struct derive_functor : protected Impl {
    /** Applies `function` to every element of `value`. */
    template <class FUNCTION, class T>
    [[nodiscard]] constexpr auto
    fmap(this auto &&self, FUNCTION &&function, T &&value) noexcept(
        noexcept(impl_of(self).fmap(std::forward<FUNCTION>(function),
                                    std::forward<T>(value))))
        requires requires(const Impl &impl) {
            impl.fmap(std::forward<FUNCTION>(function), std::forward<T>(value));
        }
    {
        return impl_of(self).fmap(std::forward<FUNCTION>(function),
                                  std::forward<T>(value));
    }

    /** Replaces every element of `value` with `replacement`, ignoring the
     * original element values. Prefers a native `Impl::replace` when the
     * instance supplies one.
     */
    template <class T, class U>
    [[nodiscard]] constexpr auto
    replace(this auto &&self, T &&value,
            U &&replacement) noexcept(replace_nothrow<decltype(self), T, U>())
        requires requires(const Impl &impl) {
            impl.replace(std::forward<T>(value), std::forward<U>(replacement));
        } || requires(const Impl &impl) {
            impl.fmap(
                detail::constant_function<std::remove_cvref_t<U>>{
                    std::forward<U>(replacement)},
                std::forward<T>(value));
        }
    {
        if constexpr (requires {
                          impl_of(self).replace(std::forward<T>(value),
                                                std::forward<U>(replacement));
                      }) {
            return impl_of(self).replace(std::forward<T>(value),
                                         std::forward<U>(replacement));
        } else {
            // One-way derivation (not a mutually-derivable pair): route
            // through self, not Impl, so a shadow on a wrapping Map is
            // still reached.
            return self.fmap(
                detail::constant_function<std::remove_cvref_t<U>>{
                    std::forward<U>(replacement)},
                std::forward<T>(value));
        }
    }

  private:
    //! \omit
    template <class SELF>
    static constexpr decltype(auto) impl_of(SELF &&self) noexcept {
        return static_cast<impl_ref_t<Impl, SELF>>(self);
    }

    //! \omit
    template <class SELF, class T, class U>
    static consteval auto replace_nothrow() -> bool {
        if constexpr (requires {
                          impl_of(std::declval<SELF &>())
                              .replace(std::declval<T>(), std::declval<U>());
                      }) {
            return noexcept(impl_of(std::declval<SELF &>())
                                .replace(std::declval<T>(), std::declval<U>()));
        } else {
            return noexcept(std::declval<SELF &>().fmap(
                detail::constant_function<std::remove_cvref_t<U>>{
                    std::declval<U>()},
                std::declval<T>()));
        }
    }
};

/** Typeclass lookup variable for Functor; specialize for each container type.
 */
// 5cdef435-de62-4973-91f4-a56dbef659f3
template <class T>
inline constexpr auto functor = std::false_type{};
// 5cdef435-de62-4973-91f4-a56dbef659f3 end

// -- Operation objects --
//
// This comment is the reference for the operation objects; the other
// typeclass headers point back to it. The rulings are
// docs/transpose/decisions.md#operation-objects, #lookup-variable-naming and
// #empty-predicate-name.
//
// A fourth lookup mode, on top of implicit lookup, explicit object argument,
// and NTTP pinning (examples/transpose/lookup_modes_example.cpp): the operation
// as an object that does the lookup itself. `fmap(f, v)` names the operation
// the caller means, rather than the object the operation is reached through.
//
// Two cases motivate them. First, everything-is-local code -- a container on
// the stack that one algorithm maps or traverses -- where naming a lookup
// object costs a line to save nothing. Second, and the reason the pattern is
// not merely cosmetic: a *non-template* caller can not carry the typeclass as
// an NTTP, because there is no template parameter list to hang it on. The
// operation object resolves the instance at the call site instead.
//
// They are NOT customization points, and D3200R0's case for a bundled
// mechanism depends on the difference. Customization happens once, at
// functor<T> and its siblings. There is no per-operation hook, no
// ADL path in, and nothing specializable that would make `fmap` mean
// something other than what the instance's own fmap means. The familiar name
// for this shape is "customization point object"; it is the wrong name here,
// and these are operation objects over a customizable bundle.
//
// Shape, uniform across every typeclass: deduce the type that keys the lookup
// from one designated argument, default a trailing `const auto &TC` NTTP to
// the lookup for that type, and call through it.
//
// ONE NAMESPACE FOR THE WHOLE FAMILY. Every typeclass operation lives in one
// namespace, not one namespace per typeclass. Here that namespace is
// beman::transpose, which is already nested and already scoped to exactly
// this facility; the standard spelling this maps to is `std::typeclass`.
//
// The reason is coherence, and it is part of the design rather than a
// consequence of it. A name in here means one thing across the entire family:
// `fmap` is Functor's map whichever instance supplies it, and Applicative is
// free to provide the Functor names because they can not mean anything else.
// That commitment is already load-bearing elsewhere -- it is what lets an
// algorithm inherit from two typeclass instances at once and call both
// unqualified (see examples/transpose/algorithm_object_example.cpp). Collecting
// the operations in one namespace makes the commitment checkable in one place.
// A namespace per typeclass would let `fmap` mean two things and hide it.
//
// It also keeps the operations away from std, where `empty`, `length`,
// `invoke`, `to_vector`, `any_of` and `all_of` all exist with related
// meanings. `beman::transpose::empty` is not something a caller drags into
// scope by accident, and `std::typeclass::empty` would not be either.
//
// NAMING. The lookup variables get the plain names -- `functor<T>`,
// `applicative<T>`, `foldable<T>`, `traversable<T>`, `monad<T>` -- because
// they are the user-facing surface. What that collides with gets the longer,
// more descriptive name: the CRTP bases became `derive_functor<Impl>` and
// friends, which says what they do (derive the rest of a typeclass from an
// instance's primitives) instead of relying on a capital letter to tell
// `Functor` from `functor`.
//
// One consequence worth knowing: a local named `applicative` now shadows
// `applicative<T>`. Locals holding a looked-up instance are spelled
// `applicative_map` here, matching the existing `traversable_map` and
// `monad_map` parameter names.
//
// The one name where coherence is under real strain is `empty`, which means
// Foldable's "holds nothing" here and Alternative's "identity of alt" in the
// sibling compile-time-scheme tree. Adding Alternative would claim it twice,
// in the one namespace whose job is to make that impossible. That is the
// ordinary C++ trouble with a short name in a widely-used namespace, and the
// name is provisional like every other name here, more so than most. The three
// languages with both typeclasses all give `empty` to Alternative and name
// the Foldable predicate something else -- `null` in Haskell (Data.Foldable)
// and PureScript (which re-exports Control.Plus's `empty` from the same
// module, so the split is load-bearing there), `isEmpty` in Cats, whose
// Alternative gets `empty` from MonoidK.
//
// C++ points the other way: std::empty, std::ranges::empty and every
// container's .empty() are the *predicate*, and the language has no
// nullary-constructor-named-empty convention to protect. So the plan here is
// the opposite of the FP convention and consistent with the host language:
// Foldable keeps `empty`, and Alternative's identity takes another name when
// it arrives. `zero<C>()` sits naturally beside `pure<C>(v)` -- both build a
// context and both must name it, for the same reason.
//
// PINNING is mode 2, unchanged: `tc.fmap(f, v)` on an instance object, which
// is shorter than any spelling routed through these objects. An operation
// object takes no explicit template arguments, so mode 3 is not available on
// it -- the trailing TC above is reachable only as
// `fmap.operator()<F, T, TC>(...)`, which is a curiosity, not an
// API. The earlier lookup modes are all untouched; `typeclass` is an addition.

namespace detail {

template <class X>
struct lends_impl : std::bool_constant<std::is_pointer_v<X> ||
                                       std::ranges::enable_borrowed_range<X>> {
};

// `optional<T&>` is declared here, not left to `enable_borrowed_range`: a
// standard library may have the type without its range support, as libc++ 23
// does, and the type lends either way.
template <class V>
struct lends_impl<std::optional<V &>> : std::true_type {};

/** Whether `X` declares that it lends: a pointer, a type for which
 * `ranges::enable_borrowed_range` is `true`, as `string_view` and `span`, or
 * a specialization `optional<V&>`.
 */
template <class X>
inline constexpr bool lends_v = lends_impl<std::remove_cvref_t<X>>::value;

/** Whether a context, or the element it holds, declares that it lends. */
template <class C>
inline constexpr bool context_lends_v = [] {
    if constexpr (lends_v<C>) {
        return true;
    } else if constexpr (requires { typename applicative_value_t<C>; }) {
        return lends_v<applicative_value_t<C>>;
    } else {
        return false;
    }
}();

/** Whether a result keeps a loan: a context that lends, or that holds an
 * element that lends. A pointer lends, but a pointer result is left to
 * convention: pointers are too common to refuse.
 */
template <class C>
inline constexpr bool keeps_loan_v = [] {
    using R = std::remove_cvref_t<C>;
    if constexpr (!std::is_pointer_v<R> && lends_v<R>) {
        return true;
    } else if constexpr (requires { typename applicative_value_t<R>; }) {
        using V = std::remove_cvref_t<applicative_value_t<R>>;
        return !std::is_pointer_v<V> && lends_v<V>;
    } else {
        return false;
    }
}();

/** Whether an operand lends what an operation reads from it: it is an
 * lvalue, or it or its element declares that it lends.
 */
template <class T>
inline constexpr bool operand_lends_v =
    std::is_lvalue_reference_v<T> || context_lends_v<T>;

} // namespace detail

// Results that refer into an rvalue operand
//
// `fmap` and `bind` hand the function an element of their operand, and when
// the operand is an rvalue that element expires with it. The function may
// return a result that lends, a `string_view` or an `optional<T&>`, and
// neither verb refuses it: what the function returns need not refer into its
// argument, and the result type does not say which it does. So the
// obligation is the caller's. A result that refers into the function's
// argument is used before the operand is destroyed, within the
// full-expression, and is not kept in a variable. To keep it, name the
// operand and call the verb on the lvalue, or have the function return an
// owner.
//
// `kleisli` is different, and does refuse. The operand it binds is the result
// of its first function, a temporary made and destroyed inside the
// composition, so a result that refers into it is dead before the caller has
// it. The traits above are what it tests.

/** Operation object for Functor's `fmap`.
 *
 * The container type keys the lookup and is deduced from the second
 * argument.
 */
struct fmap_fn {
    /** Applies `function` to every element of `value`, preserving shape.
     *
     * @tparam TC  The Functor instance, from the lookup for the keying
     * argument. Not for callers to supply; pin with mode 2.
     */
    template <class F, class T,
              const auto &TC = functor<std::remove_cvref_t<T>>>
        requires requires { TC.fmap(std::declval<F>(), std::declval<T>()); }
    [[nodiscard]] constexpr auto operator()(F &&function, T &&value) const
        noexcept(noexcept(TC.fmap(std::forward<F>(function),
                                  std::forward<T>(value)))) {
        // A result that lends is not refused from an rvalue operand: see
        // "Results that refer into an rvalue operand" above.
        return TC.fmap(std::forward<F>(function), std::forward<T>(value));
    }
};

/** Maps a function over a functor: `fmap(f, container)`. */
inline constexpr fmap_fn fmap{};

/** Operation object for Functor's derived `replace`. */
struct replace_fn {
    /** Replaces every element of `value` with `replacement`. */
    template <class T, class U,
              const auto &TC = functor<std::remove_cvref_t<T>>>
        requires requires { TC.replace(std::declval<T>(), std::declval<U>()); }
    [[nodiscard]] constexpr auto operator()(T &&value, U &&replacement) const
        noexcept(noexcept(TC.replace(std::forward<T>(value),
                                     std::forward<U>(replacement)))) {
        return TC.replace(std::forward<T>(value), std::forward<U>(replacement));
    }
};

/** Replaces every element of a functor with one value. */
inline constexpr replace_fn replace{};

/** Restricted `Impl` concept for Functor: satisfied when `IMPL` supplies the
 * minimal complete basis the `Functor` CRTP base needs -- `fmap` alone,
 * probed with a representative witness callable. This is the `MINIMAL`
 * pragma to `functor_object`'s class declaration: an `IMPL` may satisfy
 * this concept and still fail `functor_object`, which is exactly the
 * bargain the CRTP base exists to keep. Never demand a derived operation
 * (`replace`) here; that surface belongs to `functor_object` alone.
 */
template <class IMPL, class CONTEXT>
concept functor_impl = requires(const IMPL &impl, const CONTEXT &context) {
    impl.fmap(detail::probe_witness<applicative_value_t<CONTEXT>>{}, context);
};

/** Deep object concept for a Functor object over `CONTEXT`: satisfied when
 * `OBJ` provides the full object surface -- `fmap` (probed with a
 * representative witness callable, not a proof for every callable) and the
 * derived `replace`. Conformance here is structural, so a hand-implemented
 * object that never uses the `Functor` CRTP base can satisfy this concept
 * too; nothing here requires deriving from `derive_functor<Impl>`.
 *
 * There is no superclass edge to `Applicative` or `Monad`. In particular, a
 * bare `Monad` object correctly fails this concept: `derive_monad<Impl>` grows
 * only the Functor basis (`fmap`), never the derived surface, so it has no
 * `replace`. Wrapping the monad object in `derive_functor<>`
 * (`derive_functor<SomeMonadMap>`) is today's remedy; a later presentation
 * member on `Monad` is expected to name the same wrapping.
 */
template <class OBJ, class CONTEXT>
concept functor_object = requires(const OBJ &obj, const CONTEXT &context,
                                  const applicative_value_t<CONTEXT> &element) {
    obj.fmap(detail::probe_witness<applicative_value_t<CONTEXT>>{}, context);
    obj.replace(context, element);
};

} // namespace beman::transpose

#endif // BEMAN_TRANSPOSE_FUNCTOR_HPP
