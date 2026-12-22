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

// Reads well and is the paper's idiom, wrapped once for reuse.
template <class Map, class Key, class Default>
auto get_or(const Map& m, const Key& k, Default&& d) {
    return m.lookup(k).value_or(std::forward<Default>(d));
}

std::string default_name() { return std::string(64, 'd'); }

int main() {
    lmap<int, std::string> owning;
    lmap<int, std::string_view> viewing;

    auto a = get_or(owning, 1, default_name());   // std::string: good
    std::printf("%c\n", a[0]);
    auto b = get_or(viewing, 1, default_name());  // string_view of the dead fallback
    std::printf("%c\n", b[0]);
}
