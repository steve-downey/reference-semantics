// A handle that cannot be copied or moved, meant to be a parameter only.
// The language does not keep it to parameters: VAR and STASH compile.
// See catalogue/rules.md#parameter-loan.
#include <string>
#include <optional>
template <class T> class arg_ref {          // parameter-only handle
  const T* p_;
public:
  arg_ref(const T& t) : p_(&t) {}           // lvalues and temporaries alike
  arg_ref(const arg_ref&) = delete;         // cannot be copied or moved
  const T& operator*() const { return *p_; }
};
std::size_t use(arg_ref<std::string> s) { return (*s).size(); }
struct holder { arg_ref<std::string> kept; };
int main() {
  std::size_t n = use(std::string("temporary"));   // allowed: prvalue initializes the parameter
#ifdef STASH
  holder h{std::string("x")};                       // stashing in an aggregate
#endif
#ifdef COPY
  arg_ref<std::string> a(std::string("x")); arg_ref<std::string> b = a;
#endif
#ifdef VAR
  arg_ref<std::string> a = std::string("x"); return (*a).size();
#endif
#ifdef OPT
  std::optional<const std::string&> o = std::string("x");
#endif
  return n == 9 ? 0 : 1;
}
