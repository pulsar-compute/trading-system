#pragma once

#include "exchange/clob/order_node.hpp"
#include "exchange/types.hpp"

#include <cstdint>

namespace Exchange::Test {

/// A valid GTC order for participant 7. `id` sets both order IDs and the
/// priority sequence, so a higher ID means a later arrival.
inline CLOB::OrderInit make_order(std::uint64_t id, Side side, Price price, Qty qty,
                                  std::uint64_t participant = 7) {
    return CLOB::OrderInit{
        .exchange_order_id = ExchangeOrderId{id},
        .client_order_id = ClientOrderId{id + 1000},
        .participant_id = ParticipantId{participant},
        .session_id = SessionId{1},
        .side = side,
        .time_in_force = TimeInForce::Gtc,
        .price_ticks = price,
        .filled_lots = 0,
        .remaining_lots = qty,
        .priority_seq = id,
    };
}

}  // namespace Exchange::Test
