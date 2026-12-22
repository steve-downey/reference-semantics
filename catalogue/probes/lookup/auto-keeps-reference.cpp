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

using Config = lmap<std::string, std::string>;
// Returns a snapshot by value, as a thread-safe accessor would.
Config config() { return {{"host", std::string(64, 'h')}}; }

int main() {
    auto a = config().at("host");      // auto drops the reference: a copy
    auto b = config().lookup("host");  // optional<std::string&>: into the dead snapshot
    std::printf("%c\n", a[0]);
    std::printf("%c\n", (*b)[0]);
}
