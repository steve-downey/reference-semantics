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

std::optional<Employee> find_employee(int) { return Employee{}; }

int main() {
    // invoke(&Employee::name, e) returns const std::string&, so the result is
    // optional<const std::string&> into the expiring Employee.
    auto name = find_employee(7).transform(&Employee::name);
    std::printf("%c\n", (*name)[0]);
}
