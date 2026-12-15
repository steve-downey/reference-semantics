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

lmap<int, std::string> defaults() { return {{1, std::string(64, 'd')}, {2, std::string(64, 'd')}}; }

std::size_t setting_length(lmap<int, std::string>& user, int key) {
    auto v = user.lookup(key).or_else([&] { return defaults().lookup(key); });
    return v ? v->size() : 0;
}

int main() {
    lmap<int, std::string> user{{1, std::string(64, 'u')}};
    std::printf("%zu\n", setting_length(user, 1));  // hit: good
    std::printf("%zu\n", setting_length(user, 2));  // miss: reads the dead defaults()
}
