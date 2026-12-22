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

void use(std::string_view s) { std::printf("%c\n", s[0]); }

int main() {
    // The view lives only for the call; so do the map and the std::string.
    use(load().lookup(1).value_or("none"));
}
