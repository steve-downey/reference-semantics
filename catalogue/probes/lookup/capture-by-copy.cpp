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

auto make_greeter(const lmap<int, std::string>& names, int id) {
    auto name = names.lookup(id);                         // reads as a copy
    return [=] { std::printf("%c\n", (*name)[0]); };      // [=] copies the reference
}

int main() {
    auto greet = [] {
        lmap<int, std::string> names{{1, std::string(64, 'v')}};
        return make_greeter(names, 1);
    }();
    greet();
}
