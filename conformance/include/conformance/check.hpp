// conformance/include/conformance/check.hpp                          -*-C++-*-
#ifndef INCLUDED_CONFORMANCE_CHECK
#define INCLUDED_CONFORMANCE_CHECK

// A case is a rule's slug, a name and a function returning whether it held.
// Each case runs in its own process, so a sanitizer abort fails one case.
//   exe --ctest <exe-path> <file>   write the CTest registrations to <file>
//   exe <slug>/<case>               run one case: exit 0 if it held

#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace conformance {

struct test_case {
    const char* slug;
    const char* name;
    bool (*run)();
};

inline std::vector<test_case>& registry() {
    static std::vector<test_case> cases;
    return cases;
}

struct registrar {
    registrar(const char* slug, const char* name, bool (*run)()) { registry().push_back({slug, name, run}); }
};

int main(int argc, char** argv, const char* row, const char* labels);

} // namespace conformance

#define CONFORMANCE_JOIN2(a, b) a##b
#define CONFORMANCE_JOIN(a, b) CONFORMANCE_JOIN2(a, b)

// CONFORMANCE_CASE("slug", "name") { ... return held; }
#define CONFORMANCE_CASE(slug, name)                                                                         \
    static bool CONFORMANCE_JOIN(conformance_case_, __LINE__)();                                             \
    static ::conformance::registrar CONFORMANCE_JOIN(conformance_reg_, __LINE__){                            \
        slug, name, &CONFORMANCE_JOIN(conformance_case_, __LINE__)};                                         \
    static bool CONFORMANCE_JOIN(conformance_case_, __LINE__)()

// A case that is decided at compile time and reported at run time.
#define CONFORMANCE_STATIC(slug, name, ...)                                                                  \
    CONFORMANCE_CASE(slug, name) { return static_cast<bool>(__VA_ARGS__); }

inline int conformance::main(int argc, char** argv, const char* row, const char* labels) {
    if (argc == 4 && std::strcmp(argv[1], "--ctest") == 0) {
        std::ofstream out(argv[3]);
        for (const auto& c : registry()) {
            std::string name = std::string(c.slug) + "/" + row + "/" + c.name;
            out << "add_test([=[" << name << "]=] [=[" << argv[2] << "]=] [=[" << c.slug << "/" << c.name
                << "]=])\n";
            out << "set_tests_properties([=[" << name << "]=] PROPERTIES LABELS [=[" << c.slug << ";" << row
                << ";" << labels << "]=] ENVIRONMENT "
                << "[=[ASAN_OPTIONS=detect_stack_use_after_return=1:detect_leaks=0]=])\n";
        }
        return 0;
    }
    if (argc == 2) {
        for (const auto& c : registry()) {
            if (std::string(c.slug) + "/" + c.name == argv[1]) {
                bool held = c.run();
                std::printf("%s/%s/%s: %s\n", c.slug, row, c.name, held ? "holds" : "FAILS");
                return held ? 0 : 1;
            }
        }
        std::fprintf(stderr, "no case %s\n", argv[1]);
        return 2;
    }
    for (const auto& c : registry())
        std::printf("%s/%s\n", c.slug, c.name);
    return 0;
}

#endif
