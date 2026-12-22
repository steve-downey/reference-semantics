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
    lmap<int, std::string> names{{1, std::string(64, 'v')}};
    // Good: the optional<std::string&> is a temporary, but what it refers to is not.
    std::string_view a = *names.lookup(1);
    std::string_view b = names.lookup(1).value();
    const std::string& c = *names.lookup(1);
    std::printf("%c%c%c\n", a[0], b[0], c[0]);
}
