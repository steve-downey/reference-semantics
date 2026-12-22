```{=latex}
\begingroup\RecustomVerbatimEnvironment{Highlighting}{Verbatim}{commandchars=\\\{\},fontsize=\small}
```

::: add

```cpp
namespace std {
  template<class... ERRORS>
  inline constexpr bool $error-set-is-canonical-v$ =
      is_same_v<$canonical-t$<ERRORS...>, $type-list$<ERRORS...>>; // exposition only
}
```

```cpp
namespace std {
  template<class... ERRORS>
  inline constexpr bool $error-set-names-distinct-v$ =
      $names-are-distinct-v$<ERRORS...>; // exposition only
}
```

```cpp
namespace std {
  template<class T, class... ERRORS>
  inline constexpr bool $error-set-has-v$ = (is_same_v<T, ERRORS> || ...); // exposition only
}
```

```cpp
namespace std {
  template<class... TYPES>
  inline constexpr bool $error-set-nothrow-copy-v$ =
      (is_nothrow_copy_constructible_v<TYPES> && ...); // exposition only
}
```

```cpp
namespace std {
  template<class... TYPES>
  inline constexpr bool $error-set-nothrow-move-v$ =
      (is_nothrow_move_constructible_v<TYPES> && ...); // exposition only
}
```

```cpp
namespace std {
  template<class HANDLER, class... TYPES>
  inline constexpr bool $error-set-nothrow-invocable-v$ =
      (is_nothrow_invocable_v<HANDLER, TYPES> && ...); // exposition only
}
```

```cpp
namespace std {
  template<class HANDLER, class... TYPES>
  inline constexpr bool $error-set-nothrow-decay-v$ =
      ((!is_reference_v<invoke_result_t<HANDLER, TYPES>> ||
        is_nothrow_constructible_v<decay_t<invoke_result_t<HANDLER, TYPES>>,
                                   invoke_result_t<HANDLER, TYPES>>) &&
       ...); // exposition only
}
```

```cpp
namespace std {
  template<class... ERRORS>
  class error_set_of {
  public:
    // @[transpose.errset.obs]@, observers
    template<class ERROR> static constexpr auto contains() noexcept -> bool;

    // @[transpose.errset.cons]@, constructors
    template<class ERROR>
    constexpr error_set_of(ERROR&& error) noexcept(
        is_nothrow_constructible_v<remove_cvref_t<ERROR>, ERROR> &&
        $error-set-nothrow-move-v$<ERRORS...>);
    template<class... NARROWER>
    constexpr error_set_of(const error_set_of<NARROWER...>& narrower) noexcept(
        $error-set-nothrow-copy-v$<NARROWER...> && $error-set-nothrow-move-v$<ERRORS...>);
    // @[transpose.errset.obs]@, observers
    template<class ERROR> constexpr auto holds() const noexcept -> bool;

    template<class ERROR> constexpr auto witness() const noexcept -> const optional<ERROR>&;

    constexpr auto witness_count() const noexcept -> size_t;

    template<class HANDLER>
    constexpr auto visit(HANDLER&& handler) const
        noexcept($error-set-nothrow-copy-v$<ERRORS...> &&
                 $error-set-nothrow-invocable-v$<HANDLER, ERRORS...> &&
                 $error-set-nothrow-decay-v$<HANDLER, ERRORS...>) -> auto;

    // @[transpose.errset.ops]@, operations
    friend auto operator==(const error_set_of&, const error_set_of&) -> bool = default;

    [[nodiscard]] constexpr auto combined_with(const error_set_of& other) const
        noexcept($error-set-nothrow-copy-v$<ERRORS...>) -> error_set_of;

  private:
    tuple<optional<ERRORS>...> $d-witnesses$; // exposition only
  };
}
```

::: wording

[x]{.pnum} *Mandates*: The pack is canonical: sorted and deduplicated. Spell `error_set<ERRORS...>`, which canonicalizes, rather than naming this template directly. No two alternatives render to the same name.

[x+1]{.pnum} *Remarks*: A value of this type witnesses a non-empty subset of the alternatives, with at most one witness per raised type. The set says what a computation may raise; a value records what it did raise.

:::

:::

```{=latex}
\endgroup
```
