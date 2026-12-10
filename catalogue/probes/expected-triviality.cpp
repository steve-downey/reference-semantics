#include <beman/expected/expected.hpp>
#include <string>
#include <cstdio>
#include <optional>
#include <vector>
namespace be = beman::expected; using S = std::string;
template <class W> void row(const char* n) {
  std::printf("%-26s copyable=%d cc=%d mc=%d ca=%d ma=%d d=%d size=%zu\n", n, std::is_trivially_copyable_v<W>, std::is_trivially_copy_constructible_v<W>,
    std::is_trivially_move_constructible_v<W>, std::is_trivially_copy_assignable_v<W>, std::is_trivially_move_assignable_v<W>, std::is_trivially_destructible_v<W>, sizeof(W)); }
int main() {
  row<be::expected<S&, int>>("expected<S&,int>");
  row<be::expected<int, S&>>("expected<int,S&>");
  row<be::expected<int, const int&>>("expected<int,const int&>");
  row<be::expected<S&, S&>>("expected<S&,S&>");
  row<be::expected<void, S&>>("expected<void,S&>");
  row<be::unexpected<S&>>("unexpected<S&>");
  row<std::optional<S&>>("std::optional<S&>");
  row<be::expected<int, int&>>("expected<int,int&>");
  row<be::expected<int, std::vector<int>&>>("expected<int,vector&>");
}
