#include "exchange/validation.hpp"

#include <expected>

namespace Exchange {

std::expected<void, RejectReason> validate_new_order(const NewOrderRequest& request,
                                                     InstrumentId engine_instrument) noexcept {
    if (request.instrument_id != engine_instrument) {
        return std::unexpected(RejectReason::WrongInstrument);
    }
    if (!request.client_order_id.valid() || !request.participant_id.valid() ||
        !request.session_id.valid()) {
        return std::unexpected(RejectReason::InvalidId);
    }
    if (!valid_side(request.side)) {
        return std::unexpected(RejectReason::InvalidSide);
    }
    if (!valid_order_type(request.order_type)) {
        return std::unexpected(RejectReason::InvalidOrderType);
    }
    if (!valid_tif(request.time_in_force)) {
        return std::unexpected(RejectReason::InvalidTimeInForce);
    }
    if (!tif_allowed(request.order_type, request.time_in_force)) {
        return std::unexpected(RejectReason::TimeInForceNotAllowed);
    }
    if (!valid_quantity(request.quantity_lots)) {
        return std::unexpected(RejectReason::NonPositiveQuantity);
    }
    return {};
}

}  // namespace Exchange
