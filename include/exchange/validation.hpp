#pragma once

#include "exchange/types.hpp"

#include <expected>

namespace Exchange {

/// A decoded NEW request, after the gateway has resolved participant and
/// session (diagram step 2) and before the matching engine accepts it.
struct NewOrderRequest {
    ClientOrderId client_order_id;
    ParticipantId participant_id;
    SessionId session_id;
    InstrumentId instrument_id{0};
    Side side{};
    OrderType order_type{};
    TimeInForce time_in_force{};
    Price price_ticks{0};  ///< Required for LIMIT; ignored for MARKET.
    Qty quantity_lots{0};
};

/// Stateless checks on a NEW request (diagram step 3, "Validate").
///
/// Enum fields are checked too, because they come from raw wire bytes and
/// may hold values outside the enum. Checks that need book or session state
/// (duplicate client_order_id, pool capacity) belong to the matching engine.
///
/// Returns the first failing rule, in the order listed in RejectReason.
[[nodiscard]] std::expected<void, RejectReason> validate_new_order(
    const NewOrderRequest& request, InstrumentId engine_instrument) noexcept;

}  // namespace Exchange
