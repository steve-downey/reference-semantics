# `lookup()` and the `optional` monadic operations: uses that look safe

Examples for the LEWG discussion of P3091R6 and `optional<T&>`.
Each one is ordinary-looking code.
Half are correct and half read freed memory, and the difference is rarely visible at the line that matters.

## How these were run

Every link opens Compiler Explorer with two executors, GCC trunk and Clang trunk, both with `-std=c++26 -O0 -g -Wall -Wextra -fsanitize=address`.
They were run on 2026-12-15.
`lookup` is declared as P3091R6 declares it, on a class derived from `std::map`:

```cpp
template <class K, class V>
struct lmap : std::map<K, V> {
    using std::map<K, V>::map;
    constexpr std::optional<V&> lookup(const K& k);
    constexpr std::optional<const V&> lookup(const K& k) const;
};
```

The snippets below show only the lines that matter; the link has the whole program.
The same programs are in [`probes/lookup/`](probes/lookup), one file each.
"Fails" means AddressSanitizer reports a use-after-free or use-after-scope on both compilers.
"Clean" means it runs with no report on both.

## The result in one table

| What the code does | Result | GCC `-Wall -Wextra` | Clang `-Wall -Wextra` |
|---|---|---|---|
| 14 programs that read a dead object at C++26 | fail | 0 warnings | 1 warning |
| 9 programs that are correct | clean | 0 warnings | 0 warnings |
| 1 program that is correct, binding through a temporary `optional<T&>` | clean | 0 warnings | 3 warnings, all wrong |

So the warning that exists today is silent on thirteen of fourteen failures and fires on three correct lines.

## Pairs: one correct, one not

Each pair differs by something a reviewer would not stop at.

### `auto` after `at` copies; `auto` after `lookup` refers

```cpp
Config config();  // returns a snapshot by value, as a thread-safe accessor would

auto a = config().at("host");      // auto drops the reference: a copy
auto b = config().lookup("host");  // optional<std::string&> into the dead snapshot
```

Fails on the second line's use: https://godbolt.org/z/fhxfr1def

`auto x = f();` is how people are taught to take a copy, and with `at` and `operator[]` it does.
With `lookup` it keeps a reference, because the reference is inside the `optional` where `auto` does not strip it.
Whether the receiver is a temporary depends on whether `config()` returns `Config` or `const Config&`, which is not visible here.
Changing an accessor from returning a reference to returning a snapshot breaks every such caller, with no diagnostic.

The correct forms name the owning type, or use the value at once:

```cpp
std::optional<std::string> v = load().lookup(1);   // converts: a copy
auto w = load().lookup(1).value_or("none");        // std::string by value
```

Clean: https://godbolt.org/z/q1b9n54Yx and https://godbolt.org/z/h8WE4Yvae

### The paper's headline idiom, stored as a view

```cpp
lmap<int, std::string> names{{1, std::string(64, 'v')}};  // named, outlives everything

std::string_view a = names.at(1);                          // a view into the map: good
std::string_view b = names.lookup(1).value_or("unknown");  // a view of a temporary
```

Fails: https://godbolt.org/z/nT4hPs9aj

The map is named and the key is present.
`value_or` returns `std::string` by value whether or not the key is found, so `b` views a temporary on every path.
Migrating `at` or `find` to `lookup(...).value_or(...)`, as the paper's before-and-after table suggests, turns a correct line into this one.
This is the single failure Clang warns about.
GCC is silent.

The same expression is correct in three nearby forms:

```cpp
use(names.lookup(1).value_or("unknown"));                    // as an argument
const std::string& c = names.lookup(1).value_or("unknown");  // lifetime extension
auto&& d = names.lookup(1).value_or("unknown");              // lifetime extension
```

Clean: https://godbolt.org/z/fofYfKW7Y and https://godbolt.org/z/1EEK86fW1

So `const std::string&` and `auto&&` are good, and `std::string_view`, the type guidelines recommend for read-only strings, is not.

### A lambda projection copies; a member pointer refers

```cpp
struct Employee { const std::string& name() const; };
std::optional<Employee> find_employee(int);

auto a = find_employee(7).transform([](const Employee& e) { return e.name(); });  // optional<string>
auto b = find_employee(7).transform(&Employee::name);              // optional<const string&>
```

The lambda is clean: https://godbolt.org/z/E881q1MM9
The member pointer fails: https://godbolt.org/z/5KG5cWoY7

A lambda with a deduced return type decays to a value.
`invoke(&Employee::name, e)` returns `const std::string&`, and since C++26 `transform` wraps a reference result as `optional<const std::string&>`.
In C++23 the member-pointer form was ill-formed; it now compiles and dangles.
There is no map and no `lookup` in this one.

With `lookup`, the same projection is correct on a named map and fails on a temporary one:

```cpp
auto name = db.lookup(7).transform(&Employee::name);         // good while db lives
auto name = load_db().lookup(7).transform(&Employee::name);  // dangles
```

Clean: https://godbolt.org/z/aEhq6vGf4
Fails: https://godbolt.org/z/Tq157r1oz

### `auto&` and `auto` in an `and_then` callable

```cpp
lmap<int, lmap<int, std::string>> reg;

auto a = reg.lookup(1).and_then([](auto& inner) { return inner.lookup(2); });  // good
auto b = reg.lookup(1).and_then([](auto inner)  { return inner.lookup(2); });  // into a dead copy
```

Clean: https://godbolt.org/z/vj1bW6qT7
Fails: https://godbolt.org/z/f79WTjjdT

One character.
`reg` is named and alive throughout.
Neither compiler warns about returning a reference to a parameter, because the reference is inside an `optional`.

### A fallback chain that fails only on a miss

```cpp
lmap<int, std::string> defaults();  // by value

auto v = user.lookup(key).or_else([&] { return defaults().lookup(key); });
```

Fails only when `key` is absent from `user`: https://godbolt.org/z/3ca7sP53d
With a named `defaults` it is clean: https://godbolt.org/z/esdbaqWjP

A test suite whose keys are all present passes under AddressSanitizer.
The same is true of every `value_or` failure with a temporary fallback: the dead object is reached only on the miss path.
A sanitizer finds these only if the tests exercise the path that the default exists to handle.

### Capturing "by copy"

```cpp
auto make_greeter(const lmap<int, std::string>& names, int id) {
    auto name = names.lookup(id);                      // reads as a copy
    return [=] { std::printf("%s\n", name->c_str()); };  // [=] copies the reference
}
```

Fails once `names` is gone: https://godbolt.org/z/hnWo5xhdG

`[=]` is the capture people choose in order to be safe when a callable outlives its scope.

### Converting to an `optional` of a view

```cpp
std::optional<std::string>      a = load().lookup(1);  // a copy: good
std::optional<std::string_view> b = load().lookup(1);  // a view into the dead map
```

Fails: https://godbolt.org/z/Th3qvj8EY

## The range-`for` counterexample

```cpp
for (int j : load().lookup(1)) { ... }
for (auto& s : load().lookup(1)) { ... }
```

At C++23 and later both are correct, with `int`, `auto`, `const auto&` and `auto&&` alike: https://godbolt.org/z/WqhM476oM
That is P2718, which extends every temporary in the range initializer to the end of the loop.
The form of the loop variable does not matter while the loop runs.

It matters in two ways.

First, it holds only where P2718 does.
With a library `optional<T&>` at C++20, the same loop with an `int` loop variable reads the dead map before the first iteration: https://godbolt.org/z/793PfnW95
At C++23 the same source is clean: https://godbolt.org/z/oe3jMn7vE
This uses `beman::optional`; `std::optional<T&>` needs C++26, so the standard type is affected only on a compiler that has `optional<T&>` and not P2718.

Second, with a reference loop variable the body can keep what it was given:

```cpp
std::string_view found;
for (const auto& s : load().lookup(1)) {
    found = s;   // good inside the loop; the map dies at the end of it
}
```

Fails after the loop: https://godbolt.org/z/vj988Pcc4

With `int j` there is nothing to keep, which is why that form is the safest.
The same loop over a named map is correct with any loop variable.

The same holds with a monadic operation in the range initializer.
A `transform` on a temporary `optional<std::string>`, with a callable that returns a reference to its argument, reads a dead object when its result is kept in a variable or tested in an `if`, and is correct as the initializer of a range-`for`.
The probe [`optional-transform-kept-safe`](probes/optional-transform-kept-safe.cpp) has the four forms.

The range algorithms do not help.
`optional<T&>` is a borrowed range, so an algorithm given a temporary one returns a real iterator, not `ranges::dangling`:

```cpp
auto pos = std::ranges::find_if(load().lookup(1), pred);  // an iterator into the dead map
```

Fails: https://godbolt.org/z/nWPEvfTPa

That is correct as far as the `optional` is concerned.
It borrows from the map, and nothing records that.

## Generic code

In each of these the template is reasonable, and whether a call is correct depends on a template argument.

### A reusable `get_or`

```cpp
template <class Map, class Key, class Default>
auto get_or(const Map& m, const Key& k, Default&& d) {
    return m.lookup(k).value_or(std::forward<Default>(d));
}

auto a = get_or(owning,  1, default_name());  // map<int, string>: good
auto b = get_or(viewing, 1, default_name());  // map<int, string_view>: view of the dead fallback
```

Fails on `b`: https://godbolt.org/z/1x4c587Tb

The author of `get_or` cannot tell, and the caller would have to know the mapped type and that `value_or` converts the fallback to it.
`span`, `function_ref` and any user view type behave as `string_view` does.
Neither the library nor the language can ask whether a type is a view.

### A reusable projection

```cpp
template <class Map, class Key, class Proj>
auto project(Map&& m, const Key& k, Proj proj) {
    return m.lookup(k).transform(proj);
}

auto a = project(load_db(), 7, [](const Employee& e) { return e.name(); });  // optional<string>
auto b = project(load_db(), 7, &Employee::name);                      // optional<const string&>
```

Fails on `b`: https://godbolt.org/z/o1TjWTE6a

The return type of `project` is a value or a reference depending on `Proj`.

### A map taken by value

```cpp
template <class Map, class Key>
auto find_in(Map m, const Key& k) { return m.lookup(k); }
```

Fails: https://godbolt.org/z/zorqWa9PT

With `return m.at(k);` the `auto` return type would copy.
With `lookup` it returns a reference to a parameter, and no compiler says so.

### The container

```cpp
template <class Map>
void bump(Map& m) {
    auto total = m.lookup(1);
    for (int k = 2; k < 100; ++k) m[k] = k;
    if (total) ++*total;
}
```

Clean for `std::map` and `std::unordered_map`, fails for `std::flat_map`: https://godbolt.org/z/8z3ba81zr

This one is not new: `at` and `find` have the same hazard with `flat_map`.
It is here because `lookup` returns something that reads as a value and is held as one.

## Warnings, and what a profile would have to do

Of the fourteen failing programs at C++26, GCC trunk warns on none and Clang trunk on one.
GCC's `-Wdangling-reference` fires once, on the C++20 range-`for` case.

Clang's `-Wdangling-gsl` treats `std::optional` as an owner.
For `optional<T&>` that is wrong, and it produces warnings on correct code:

```cpp
lmap<int, std::string> names{{1, std::string(64, 'v')}};
std::string_view a = *names.lookup(1);         // good; Clang warns
std::string_view b = names.lookup(1).value();  // good; Clang warns
const std::string& c = *names.lookup(1);       // good; Clang warns
```

Clean, with three warnings from Clang: https://godbolt.org/z/EE4EfeEx8

So today the diagnostic fires where the code is right and is silent where it is wrong.
A lifetime profile would need to know that `optional<T&>` lends and `optional<T>` owns, that `lookup` returns something bounded by `*this`, that `value_or` may return a view of its argument, and that `transform` returns whatever its callable does.
None of that is expressible in the declarations as specified, and the last two depend on template arguments.

## What a refusal would prohibit

Two changes have been suggested, and each rejects programs that are correct.

Deleting `lookup` on an rvalue map rejects five of the nine correct programs here, the ones that build a map and look one element up in the same expression:

| Program | What it does with the result |
|---|---|
| `safe-argument-position` | `value_or` as a function argument |
| `safe-value-or-owner` | `value_or` into an owning `auto` |
| `safe-optional-of-value` | converts to `optional<std::string>` |
| `safe-transform-lambda` | `transform` with a callable that returns a value |
| `safe-range-for` | iterates it in a range-`for` |

Each is rewritten by naming the map first.
The same deletion stops six of the fourteen programs that fail at C++26, the ones that call `lookup` directly on a temporary map, and the C++20 range-`for`.
The other eight reach a dead object some other way, and still compile.

Refusing a reference result from a monadic operation on an rvalue `optional` that owns rejects two more kinds of correct program: a callable that returns a reference to something other than its argument, which outlives the call, and any such call used as a range-`for` initializer.
`lookup` on an rvalue has no counterpart of the first: its result always refers into the map.

## What the correct uses have in common

Every clean program does one of four things:

1. The receiver of `lookup` is a named object that outlives the result.
2. The result is consumed within the full-expression, as an argument or in a range-`for` at C++23.
3. The result is stored as a type that owns: `std::string`, `optional<std::string>`, or what `auto` deduces from `value_or`.
4. The callable given to `transform` or `and_then` returns a value, or a reference to something that outlives the call.

Every failing program breaks exactly one of these, and in each the break is somewhere other than the line that reads the dead object: in a function's return type, a deduced type, a callable's return type, or a template argument.
Rules 1 and 3 can be taught.
Rule 4 cannot be checked by reading generic code, and rule 3 runs against the advice to prefer `auto` and `string_view`.

## Index

| Program | Result | Link |
|---|---|---|
| `auto` after `lookup` on a by-value accessor | fails | https://godbolt.org/z/fhxfr1def |
| `string_view` of `lookup().value_or()` on a named map | fails; Clang warns | https://godbolt.org/z/nT4hPs9aj |
| `transform(&Employee::name)` on an rvalue `optional<Employee>` | fails | https://godbolt.org/z/5KG5cWoY7 |
| `lookup().transform(&Employee::name)` on a temporary map | fails | https://godbolt.org/z/Tq157r1oz |
| `and_then` with an `auto` parameter | fails | https://godbolt.org/z/f79WTjjdT |
| `or_else` with a temporary fallback map | fails on a miss | https://godbolt.org/z/3ca7sP53d |
| `[=]` capture of a `lookup` result | fails | https://godbolt.org/z/hnWo5xhdG |
| `optional<string_view>` from `lookup` on a temporary map | fails | https://godbolt.org/z/Th3qvj8EY |
| range-`for` body keeps a view | fails | https://godbolt.org/z/vj988Pcc4 |
| range-`for` at C++20, `int` loop variable | fails; GCC warns | https://godbolt.org/z/793PfnW95 |
| range algorithm on a temporary `lookup` result | fails | https://godbolt.org/z/nWPEvfTPa |
| generic `get_or` with a view mapped type | fails | https://godbolt.org/z/1x4c587Tb |
| generic `project` with a member pointer | fails | https://godbolt.org/z/o1TjWTE6a |
| generic `find_in` taking the map by value | fails | https://godbolt.org/z/zorqWa9PT |
| generic `bump` with `flat_map` | fails | https://godbolt.org/z/8z3ba81zr |
| `auto` of `lookup().value_or()` on a temporary map | clean | https://godbolt.org/z/h8WE4Yvae |
| `lookup().value_or()` as an argument | clean | https://godbolt.org/z/fofYfKW7Y |
| `optional<string>` from `lookup` on a temporary map | clean | https://godbolt.org/z/q1b9n54Yx |
| `const string&` and `auto&&` of `value_or` | clean | https://godbolt.org/z/1EEK86fW1 |
| `transform` with a value-returning lambda | clean | https://godbolt.org/z/E881q1MM9 |
| `lookup().transform(&Employee::name)` on a named map | clean | https://godbolt.org/z/aEhq6vGf4 |
| `and_then` with an `auto&` parameter | clean | https://godbolt.org/z/vj1bW6qT7 |
| `or_else` with a named fallback map | clean | https://godbolt.org/z/esdbaqWjP |
| range-`for` over `lookup` on a temporary map, C++26 | clean | https://godbolt.org/z/WqhM476oM |
| range-`for` at C++23, same source as the C++20 failure | clean | https://godbolt.org/z/oe3jMn7vE |
| binding through a temporary `optional<T&>` | clean; Clang warns three times | https://godbolt.org/z/EE4EfeEx8 |
