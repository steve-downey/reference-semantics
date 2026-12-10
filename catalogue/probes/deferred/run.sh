#!/usr/bin/env bash
# Measure what it costs the derived monad operations to be safe for a lazy bind.
# Builds three variants of typeclass's monad.hpp in a temporary directory:
#   base    as it is;
#   ranges  the caller's operands kept as views::all keeps them, rvalues moved in
#           and lvalues referred to, the continuation's own argument referred to;
#   rconst  ranges, with the closures not mutable;
#   owned   ranges, and the continuation's argument and the function copied in.
here=$(cd "$(dirname "$0")" && pwd); top=$(cd "$here/../../.." && pwd)
w=$(mktemp -d); trap 'rm -rf "$w"' EXIT; cd "$w"
for v in base ranges rconst owned; do
    mkdir -p $v; cp -r "$top/typeclass/include" $v/include
    : > $v/include/beman/transpose/config_generated.hpp
done
for v in ranges rconst owned; do python3 "$here/patch.py" $v/include/beman/transpose/monad.hpp ${v/rconst/ranges}; done
sed -i 's/) mutable {/) {/' rconst/include/beman/transpose/monad.hpp
export ASAN_OPTIONS=detect_stack_use_after_return=1:detect_leaks=0
for v in base ranges rconst owned; do
    echo "== $v"
    for e in "" -DEXP; do echo "-- copies and moves ${e:+(expected)}"; g++-16 -std=c++26 -O1 $e -I$v/include "$here/count.cpp" -o c && ./c; done
    for c in g++-16 clang++-23; do
        for op in 1 2 3; do printf 'lazy OP=%d %-10s ' $op $c; $c -std=c++26 -g -fsanitize=address,undefined -DOP=$op -I$v/include "$here/lazy.cpp" -o l 2>/dev/null && ./l 2>&1 | grep -m1 -oE 'AddressSanitizer: [a-z-]+|^[0-9]+$'; done
        for k in 1 2 3 4 5; do printf 'edge %d %-10s ' $k $c; $c -std=c++26 -DCASE=$k -I$v/include "$here/edge.cpp" -o e 2>log && ./e || grep -m1 -oE 'error: .{0,90}' log; done
        printf 'constbind %-10s ' $c; $c -std=c++26 -I$v/include "$here/constbind.cpp" -o b 2>log && ./b || grep -m1 -oE 'error: .{0,90}' log
        printf 'code size %-10s ' $c; $c -std=c++26 -O2 -c -I$v/include "$here/cg.cpp" -o cg.o && nm -S -C cg.o | awk '/ f_/{n=$4; sub(/\(.*/,"",n); s[n]+=strtonum("0x"$2)} END{for(k in s) printf "%s=%d ", k, s[k]; print ""}'
    done
done
