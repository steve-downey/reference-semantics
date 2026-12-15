#include <cstdio>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <algorithm>
#include <ranges>
#include <type_traits>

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
    // optional<T&> is a borrowed range, so the algorithm returns a real iterator,
    // not ranges::dangling. It borrows from the map, which is gone.
    auto it = std::ranges::begin(load().lookup(1));
    auto pos = std::ranges::find_if(load().lookup(1), [](const std::string& s) { return !s.empty(); });
    static_assert(!std::is_same_v<decltype(pos), std::ranges::dangling>);
    (void)it;
    std::printf("%c\n", (*pos)[0]);
}
