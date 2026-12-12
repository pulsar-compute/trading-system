#include "exchange/version.hpp"

#include <string_view>

namespace Exchange {

std::string_view version() noexcept {
    return EXCHANGE_VERSION;
}

}  // namespace Exchange
