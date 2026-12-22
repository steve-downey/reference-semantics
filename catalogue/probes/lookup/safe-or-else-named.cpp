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
    lmap<int, std::string> user;                                  // no entry
    lmap<int, std::string> defaults{{1, std::string(64, 'd')}};
    auto v = user.lookup(1).or_else([&] { return defaults.lookup(1); });
    std::printf("%c\n", (*v)[0]);
}
