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

lmap<int, std::string> load() { return {{1, std::string(64, 'v')}}; }

int main() {
    std::string_view found;
    for (const auto& s : load().lookup(1)) {
        found = s;   // good inside the loop; the map dies at the end of it
    }
    std::printf("%c\n", found[0]);
}
