#pragma once
#ifdef BEMAN
#include <beman/optional/optional.hpp>
namespace opt = beman::optional;
#else
#include <optional>
namespace opt = std;
#endif
#include <string>
#include <string_view>
#include <cstdio>
#include <type_traits>
#include <utility>
#include <ranges>
