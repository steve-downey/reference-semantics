#include <beman/optional/optional.hpp>
#include <cstdio>
#include <map>
#include <string>

// lookup as P3091R6 declares it, on a map derived from std::map,
// with beman::optional so that it compiles before C++26.
template <class K, class V>
struct lmap : std::map<K, V> {
    using std::map<K, V>::map;
    constexpr beman::optional::optional<V&> lookup(const K& k) {
        auto it = this->find(k);
        if (it == this->end()) return beman::optional::nullopt;
        return it->second;
    }
};

lmap<int, int> load() { return {{1, 42}}; }

int main() {
    // The loop variable is a copy. Before C++23 the map is destroyed
    // before the first iteration reads through the optional.
    for (int j : load().lookup(1)) {
        std::printf("%d\n", j);
    }
}
