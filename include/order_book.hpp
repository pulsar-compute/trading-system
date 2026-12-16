#pragma once

#include "types.hpp"

#include <cassert>
#include <iterator>
#include <map>
#include <unordered_map>

namespace Exchange::CLOB {

struct PriceLevel;

// One resting order, and a node in the queue of orders at its price.
struct Order {
    const OrderId id;  // assigned by the exchange
    const ClientOrderId client_order_id;
    const ParticipantId participant;
    const SessionId session;
    const Side side;
    TimeInForce time_in_force;
    const Price price;  // a new price means cancel and re-add

    Quantity filled;
    Quantity remaining;

    Seq priority_seq;

    PriceLevel* level = nullptr;
    Order* prev = nullptr;  // older order at this price
    Order* next = nullptr;  // newer order at this price

    Order* owner_prev = nullptr;  // same participant's orders
    Order* owner_next = nullptr;

    // The asserts catch our own bugs. Bad client input must be rejected
    // before an order is created.
    Order(OrderId id, ClientOrderId client_order_id,
          ParticipantId participant, SessionId session, Side side,
          TimeInForce time_in_force, Price price, Quantity filled,
          Quantity remaining, Seq priority_seq)
        : id(id),
          client_order_id(client_order_id),
          participant(participant),
          session(session),
          side(side),
          time_in_force(time_in_force),
          price(price),
          filled(filled),
          remaining(remaining),
          priority_seq(priority_seq) {
        assert(valid_side(side));
        assert(can_rest(time_in_force));
        assert(filled >= Quantity{0});
        assert(remaining > Quantity{0});
    }

    // Other nodes point at this one, so it can't be copied or moved.
    Order(const Order&) = delete;
    Order& operator=(const Order&) = delete;

    Quantity total_qty() const { return filled + remaining; }
};

// The queue of orders at one price. The price is the key in BookSide.
struct PriceLevel {
    Order* head = nullptr;  // oldest, trades first
    Order* tail = nullptr;  // newest
    Quantity total_remaining;  // sum of remaining over the queue
};

// One side of the book: each price and its queue of orders.
// Sorted low to high, so the best price is last for bids and first for asks.
using BookSide = std::map<Price, PriceLevel>;

struct OrderBook {
    BookSide bids;  // best (highest) is last
    BookSide asks;  // best (lowest) is first
    std::unordered_map<OrderId, Order> orders;  // owns every order

    OrderBook() = default;
    // A copy's pointers would still refer to the original's orders.
    OrderBook(const OrderBook&) = delete;
    OrderBook& operator=(const OrderBook&) = delete;

    BookSide& book_side(Side side) { return side == Side::BID ? bids : asks; }

    // Highest bid or lowest ask. Returns book_side(side).end() if empty.
    BookSide::iterator best(Side side) {
        if (side == Side::ASK) return asks.begin();
        return bids.empty() ? bids.end() : std::prev(bids.end());
    }
};

}  // namespace Exchange::CLOB
