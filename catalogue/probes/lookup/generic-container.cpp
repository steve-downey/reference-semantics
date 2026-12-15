#include <cstdio>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <flat_map>

// lookup as P3091R6 declares it, on a map derived from std::map.
template <class K, class V>
struct lmap : std::map<K, V> {
    using std::map<K, V>::map;
    constexpr std::optional<V&> lookup(const K& k) {
        auto it = this->find(k);
        return it == this->end() ? std::nullopt : std::optional<V&>(it->second);
    }
    constexpr std::optional<const V&> lookup(const K& k) const {
        auto it = this->find(k);
        return it == this->end() ? std::nullopt : std::optional<const V&>(it->second);
    }
};

template <class K, class V>
struct lflat : std::flat_map<K, V> {
    using std::flat_map<K, V>::flat_map;
    constexpr std::optional<V&> lookup(const K& k) {
        auto it = this->find(k);
        return it == this->end() ? std::nullopt : std::optional<V&>(it->second);
    }
};

// Look one entry up, add another, use the first.
template <class Map>
void bump(Map& m) {
    auto total = m.lookup(1);
    for (int k = 2; k < 100; ++k) m[k] = k;
    if (total) ++*total;
}

int main() {
    lmap<int, long> a;   a[1] = 0;
    bump(a);                             // std::map: references stay valid
    lflat<int, long> b;  b[1] = 0;
    bump(b);                             // std::flat_map: the vector reallocated
    std::printf("%ld %ld\n", *a.lookup(1), *b.lookup(1));
}
