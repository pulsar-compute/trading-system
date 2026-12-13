#pragma once

#include <cstdint>
#include <limits>

namespace Exchange {

/*
used fixed width integer types for consistent
data representation*/

using Price = std::int64_t;
using Qty = std::uint64_t;
using Id = std::uint64_t;
using Seq = std::uint64_t;
using Count = std::uint64_t;
using InstrumentId = std::uint32_t;
using Height = std::int32_t;

enum class Side : std::uint8_t {
    BID = 1,
    ASK = 2
};

enum class TimeInForce : std::uint8_t {
    GTC = 1, //Stays on the book till filled or canceled
    DAY = 2, //Stays on the book till end of trading day
    IOC = 3, //Partial or full fill then cancels remainder
    FOK = 4  //Full fill otherwise cancel
};

// Data type assertions
static_assert(sizeof(Price) == 8);
static_assert(sizeof(Qty) == 8);
static_assert(sizeof(Id) == 8);
static_assert(sizeof(Seq) == 8);
static_assert(sizeof(Count) == 8);
static_assert(sizeof(InstrumentId) == 4);
static_assert(sizeof(Height) == 4);
static_assert(sizeof(Side) == 1);
static_assert(sizeof(TimeInForce) == 1);

// Side rules
constexpr bool valid_side(Side side) noexcept {
    return side == Side::BID || side == Side::ASK;
}

// Time in Force rules
constexpr bool valid_tif(TimeInForce tif) noexcept {
    return tif == TimeInForce::GTC || tif == TimeInForce::DAY ||
           tif == TimeInForce::IOC || tif == TimeInForce::FOK;
}

constexpr bool can_rest(TimeInForce tif) noexcept {
    return tif == TimeInForce::GTC || tif == TimeInForce::DAY;
}

constexpr bool allows_partial_fill(TimeInForce tif) noexcept {
    return valid_tif(tif) && tif != TimeInForce::FOK;
}

constexpr bool requires_immediate_execution(TimeInForce tif) noexcept {
    return tif == TimeInForce::IOC || tif == TimeInForce::FOK;
}

// Quantity rules
constexpr bool valid_quantity(Qty qty) noexcept {
    return qty > 0;
}

// Checks that adding two quantities will not overflow.
constexpr bool can_add_quantity(Qty first, Qty second) noexcept {
    return second <= std::numeric_limits<Qty>::max() - first;
}

// Total quantity is derived, rather than stored in Order_Node.
constexpr bool valid_quantity_state(Qty filled, Qty remaining) noexcept {
    return can_add_quantity(filled, remaining);
}

constexpr bool valid_quantity_state(Qty total, Qty filled, Qty remaining) noexcept {
    return filled <= total && remaining == total - filled;
}

// Price rules
constexpr bool better_price(Side side, Price first, Price second) noexcept {
    if (side == Side::BID) return first > second;
    if (side == Side::ASK) return first < second;
    return false;
}

constexpr bool prices_cross(Price bid, Price ask) noexcept {
    return bid >= ask;
}

} // namespace Exchange
