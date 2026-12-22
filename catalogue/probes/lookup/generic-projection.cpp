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

struct Employee {
    std::string name_ = std::string(64, 'n');
    const std::string& name() const { return name_; }
};

// Whether the result owns or refers is decided by Proj, not by this code.
template <class Map, class Key, class Proj>
auto project(Map&& m, const Key& k, Proj proj) {
    return m.lookup(k).transform(proj);
}

lmap<int, Employee> load_db() { return {{7, Employee{}}}; }

int main() {
    auto a = project(load_db(), 7, [](const Employee& e) { return e.name(); });  // optional<string>
    std::printf("%c\n", (*a)[0]);
    auto b = project(load_db(), 7, &Employee::name);  // optional<const string&>
    std::printf("%c\n", (*b)[0]);
}
