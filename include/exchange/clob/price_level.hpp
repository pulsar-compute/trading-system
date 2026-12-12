#pragma once

#include "exchange/clob/order_node.hpp"
#include "exchange/types.hpp"

namespace Exchange::CLOB {

/// One occupied price on one side of the book (CLOB spec, "Price Level
/// Node"), and the owner of the FIFO queue of orders at that price.
///
/// Levels live inside BookSide's std::map, which never moves its nodes, so
/// the OrderNode::level pointers into a level stay valid until the level is
/// erased. Copying or moving a level would leave those pointers dangling, so
/// both are disabled.
///
/// The AVL fields from the spec (left, right, parent, height) are gone:
/// std::map does the balancing.
struct PriceLevel {
    OrderNode* head{nullptr};  ///< Oldest order, first to execute.
    OrderNode* tail{nullptr};  ///< Newest order.
    Qty aggregate_remaining_lots{0};
    Count order_count{0};
    Price price_ticks{0};
    Side side{Side::Bid};

    PriceLevel(Side level_side, Price level_price) noexcept
        : price_ticks{level_price}, side{level_side} {}

    PriceLevel(const PriceLevel&) = delete;
    PriceLevel& operator=(const PriceLevel&) = delete;
    PriceLevel(PriceLevel&&) = delete;
    PriceLevel& operator=(PriceLevel&&) = delete;
    ~PriceLevel() = default;

    [[nodiscard]] bool empty() const noexcept { return head == nullptr; }

    /// Appends an unlinked order at the tail (newest, lowest priority).
    /// Precondition: the order's side and price match this level, and adding
    /// its quantity does not overflow the aggregate.
    void push_back(OrderNode* order) noexcept {
        order->level = this;
        order->prev = tail;
        order->next = nullptr;
        if (tail != nullptr) {
            tail->next = order;
        } else {
            head = order;
        }
        tail = order;
        aggregate_remaining_lots += order->remaining_lots;
        ++order_count;
    }

    /// Unlinks an order from anywhere in the queue in O(1). The order keeps
    /// its fields; the caller decides whether to free it.
    void erase(OrderNode* order) noexcept {
        if (order->prev != nullptr) {
            order->prev->next = order->next;
        } else {
            head = order->next;
        }
        if (order->next != nullptr) {
            order->next->prev = order->prev;
        } else {
            tail = order->prev;
        }
        aggregate_remaining_lots -= order->remaining_lots;
        --order_count;
        order->prev = nullptr;
        order->next = nullptr;
        order->level = nullptr;
    }

    /// Reduces an order's remaining quantity in place, keeping its queue
    /// position (a fill, or a quantity-down modify). It does not unlink the
    /// order at zero; the caller erases and frees it.
    /// Precondition: 0 < lots <= order->remaining_lots.
    void reduce(OrderNode* order, Qty lots) noexcept {
        order->remaining_lots -= lots;
        aggregate_remaining_lots -= lots;
    }

    /// Walks the queue and checks that links, aggregate, count, side, price
    /// and FIFO priority all agree. For tests and the book invariant checker.
    [[nodiscard]] bool validate() const noexcept {
        Qty sum = 0;
        Count count = 0;
        const OrderNode* previous = nullptr;
        for (const OrderNode* order = head; order != nullptr; order = order->next) {
            if (order->prev != previous || order->level != this) {
                return false;
            }
            if (order->side != side || order->price_ticks != price_ticks) {
                return false;
            }
            if (previous != nullptr && previous->priority_seq >= order->priority_seq) {
                return false;
            }
            if (!order->validate() || !can_add_quantity(sum, order->remaining_lots)) {
                return false;
            }
            sum += order->remaining_lots;
            ++count;
            previous = order;
        }
        return previous == tail && sum == aggregate_remaining_lots && count == order_count;
    }
};

}  // namespace Exchange::CLOB
