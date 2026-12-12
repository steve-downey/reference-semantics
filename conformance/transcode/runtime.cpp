// conformance/transcode/runtime.cpp                                   -*-C++-*-
// The transcode views against the catalogue's rules.
// catalogue/rules.md#lending-declaration, #mutable-loan-sharing.

#include <conformance/check.hpp>

#include <beman/transcode/transcode.hpp>
#include <beman/transcode/whatwg/decode_view.hpp>

#include <ranges>
#include <span>
#include <string>
#include <vector>

namespace tc = beman::transcoding;
namespace ww = beman::transcoding::whatwg;

namespace {

template <class R> using decoded = decltype(std::declval<R>() | ww::decode<ww::encoding::utf_8>);

// lending-declaration: a view declares that it lends exactly when its base does.
CONFORMANCE_STATIC("lending-declaration", "view-over-borrowed-base-lends",
                   std::ranges::borrowed_range<decoded<std::span<const char>>> &&
                       std::ranges::borrowed_range<decoded<std::vector<char>&>>)
CONFORMANCE_STATIC("lending-declaration", "view-over-owned-base-does-not",
                   !std::ranges::borrowed_range<decoded<std::vector<char>>>)

// mutable-loan-sharing: a consumer may not assume its mutable loan is exclusive.
// Two views from one adaptor share the caller's buffer; each must still give its own input.
CONFORMANCE_CASE("mutable-loan-sharing", "iconv-two-views-one-buffer") {
    std::vector<char> buf(8);
    auto              c = tc::iconv_transcode("UTF-8", "UTF-8", std::span<char>(buf));
    std::string       x(16, 'x'), y(16, 'y');
    auto              a = x | c;
    auto              b = y | c;
    auto              ia = a.begin();
    auto              ib = b.begin();
    std::string       ra, rb;
    for (int i = 0; i < 16; ++i) {
        ra += *ia;
        ++ia;
        rb += *ib;
        ++ib;
    }
    return ra == x && rb == y;
}

} // namespace

int main(int argc, char** argv) { return conformance::main(argc, argv, "transcode", ""); }
