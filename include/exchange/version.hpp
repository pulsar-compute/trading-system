#pragma once

#include <string_view>

namespace Exchange {

/// The library's version as "MAJOR.MINOR.PATCH", taken from the CMake
/// project version at build time.
///
/// The returned view points at a string literal, so it never dangles.
[[nodiscard]] std::string_view version() noexcept;

}  // namespace Exchange
