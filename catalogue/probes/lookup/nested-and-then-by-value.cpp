#include <cstdio>
#include <map>
#include <optional>
#include <string>
#include <string_view>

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

int main() {
    lmap<int, lmap<int, std::string>> reg;
    reg[1][2] = std::string(64, 'v');
    // auto, not auto&: inner is a copy of the inner map.
    auto v = reg.lookup(1).and_then([](auto inner) { return inner.lookup(2); });
    std::printf("%c\n", (*v)[0]);
}
