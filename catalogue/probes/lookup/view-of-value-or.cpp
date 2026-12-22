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
    lmap<int, std::string> names{{1, std::string(64, 'v')}};  // named, outlives everything

    std::string_view a = names.at(1);                         // a view into the map
    std::printf("%c\n", a[0]);

    // The key is present. value_or still returns a std::string by value,
    // and b is a view of that temporary.
    std::string_view b = names.lookup(1).value_or("unknown");
    std::printf("%c\n", b[0]);
}
