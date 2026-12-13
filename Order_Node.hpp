#pragma once

#include "Types.hpp"
#include <cassert>

namespace Exchange::CLOB {

class Price_Level;

class Order_Node {
    public:
        const Id exchange_order_id;
        const Id client_order_id;
        const Id participant_id;
        const Id session_id;
        const Side side;
        TimeInForce time_in_force;
        Price price_ticks;

        Qty filled_lots;
        Qty remaining_lots;

        Seq priority_seq;

        Price_Level* level;
        Order_Node* prev;
        Order_Node* next;

        Order_Node* owner_prev;
        Order_Node* owner_next;

        Order_Node(
            Id exchange_order_id,
            Id client_order_id,
            Id participant_id,
            Id session_id,
            Side side,
            TimeInForce time_in_force,
            Price price_ticks,
            Qty filled_lots,
            Qty remaining_lots,
            Seq priority_seq
        )
        : exchange_order_id(exchange_order_id),
          client_order_id(client_order_id),
          participant_id(participant_id),
          session_id(session_id),

          side(side),
          time_in_force(time_in_force),
          price_ticks(price_ticks),

          filled_lots(filled_lots),
          remaining_lots(remaining_lots),
          priority_seq(priority_seq),

          level(nullptr),
          prev(nullptr),
          next(nullptr),
          owner_prev(nullptr),
          owner_next(nullptr)
        {
            assert(valid_side(side));
            assert(can_rest(time_in_force));
            assert(valid_quantity(remaining_lots));
            assert(valid_quantity_state(filled_lots, remaining_lots));
        }

        // Total is derived to avoid storing redundant quantity state.
        Qty total_qty() const noexcept {
            return filled_lots + remaining_lots;
        }

        Order_Node(const Order_Node&) = delete;
        Order_Node& operator=(const Order_Node&) = delete;
        Order_Node(Order_Node&&) = delete;
        Order_Node& operator=(Order_Node&&) = delete;
};

} // namespace Exchange::CLOB
