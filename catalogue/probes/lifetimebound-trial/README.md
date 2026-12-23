# Lifetime annotations on the monadic operations: a trial

Run on 23 December 2026, for the log of [callable-warrant](../../rules.md#callable-warrant).
Nothing here is in any library.

`cases.cpp` holds thirteen uses of `and_then`, `or_else`, `transform` and `transform_error` on an rvalue `beman::expected`, one per value of `CASE`, each marked as dangling or safe.
The two patches apply to a copy of `expected/include`:

- `every-rvalue-overload.patch` puts `[[clang::lifetimebound]]` on the implicit object parameter of every rvalue overload of the four operations.
- `loan-keeping-overload.patch` splits the primary template's `transform &&` into two constrained overloads and annotates only the one chosen when the result keeps a loan.

```sh
cp -r ../../../expected/include plain
cp -r plain bound && patch -d bound -p1 < every-rvalue-overload.patch
cp -r plain split && patch -d split -p1 < loan-keeping-overload.patch
for v in plain bound split; do
  for i in $(seq 1 13); do
    clang++-23 -std=c++26 -Wall -Wextra -Wdangling -I$v/include -DCASE=$i -fsyntax-only cases.cpp
    g++-16 -std=c++26 -Wall -Wextra -Wdangling-reference -I$v/include -DCASE=$i -fsyntax-only cases.cpp
  done
done
```

The patches were made against the header as it stood when the refusals were removed, and will need redoing if it has moved.
