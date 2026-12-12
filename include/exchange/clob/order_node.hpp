#pragma once

#include "exchange/types.hpp"

#include <cstddef>

namespace Exchange::CLOB {

struct PriceLevel;

/// The fields needed to create a resting order. Named fields replace the
/// ten-positional-argument constructor, where adjacent IDs and quantities
/// were easy to swap.
struct OrderInit {
    ExchangeOrderId exchange_order_id;
    ClientOrderId client_order_id;
    ParticipantId participant_id;
    SessionId session_id;
    Side side{Side::Bid};
    TimeInForce time_in_force{TimeInForce::Gtc};
    Price price_ticks{0};
    Qty filled_lots{0};  ///< > 0 when a partly filled incoming order rests.
    Qty remaining_lots{0};
    Seq priority_seq{0};
};

/// One resting order (CLOB spec, "Order Node").
///
/// The node is intrusive: it is stored once, in the OrderPool, and linked
/// into its price level's FIFO queue (prev/next) and its owner's list
/// (owner_prev/owner_next). No container holds a copy of it.
///
/// Fields are plain (not const) so a pool slot can be reset and reused. Only
/// the CLOB mutates nodes; validate() checks the field invariants, and it
/// works in release builds, unlike assert().
///
/// Layout: the first 64 bytes hold everything the matching loop touches
/// (queue links, remaining quantity, owner for self-trade checks, price).
/// Identity and owner-list links are colder and sit in the second line.
///
/// total_qty_lots from the spec is derived (filled + remaining), not stored.
struct alignas(64) OrderNode {
    // --- hot: cache line 0 ---------------------------------------------------
    OrderNode* next{nullptr};  ///< Toward the tail (newer).
    OrderNode* prev{nullptr};  ///< Toward the head (older).
    PriceLevel* level{nullptr};
    Qty remaining_lots{0};
    ParticipantId participant_id;
    Price price_ticks{0};
    Seq priority_seq{0};
    Side side{Side::Bid};
    TimeInForce time_in_force{TimeInForce::Gtc};

    // --- cold: cache line 1 --------------------------------------------------
    Qty filled_lots{0};
    ExchangeOrderId exchange_order_id;
    ClientOrderId client_order_id;
    SessionId session_id;
    OrderNode* owner_prev{nullptr};
    OrderNode* owner_next{nullptr};

    /// Resets this slot to a fresh, unlinked order.
    void init(const OrderInit& in) noexcept {
        *this = OrderNode{};
        exchange_order_id = in.exchange_order_id;
        client_order_id = in.client_order_id;
        participant_id = in.participant_id;
        session_id = in.session_id;
        side = in.side;
        time_in_force = in.time_in_force;
        price_ticks = in.price_ticks;
        filled_lots = in.filled_lots;
        remaining_lots = in.remaining_lots;
        priority_seq = in.priority_seq;
    }

    [[nodiscard]] Qty total_qty() const noexcept { return filled_lots + remaining_lots; }

    /// True while the order sits in a price level's queue.
    [[nodiscard]] bool is_linked() const noexcept { return level != nullptr; }

    /// Field invariants for a resting order.
    [[nodiscard]] bool validate() const noexcept {
        return exchange_order_id.valid() && participant_id.valid() && valid_side(side) &&
               can_rest(time_in_force) && valid_quantity(remaining_lots) &&
               can_add_quantity(filled_lots, remaining_lots);
    }
};

static_assert(sizeof(OrderNode) == 128, "OrderNode should span exactly two cache lines");
static_assert(offsetof(OrderNode, filled_lots) == 64, "hot fields should fit in line 0");

}  // namespace Exchange::CLOB
