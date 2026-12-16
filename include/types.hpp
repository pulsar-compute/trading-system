#pragma once

#include <compare>
#include <cstddef>
#include <cstdint>
#include <functional>

namespace Exchange {

// Each value is its own type, so mixing them up (for example, passing a
// Quantity where a Price is expected) is a compile error.

// In ticks. Can be negative.
struct Price {
    std::int64_t value = 0;
    auto operator<=>(const Price&) const = default;
};

// In lots. Signed, so a bad negative value can be detected.
struct Quantity {
    std::int64_t value = 0;
    auto operator<=>(const Quantity&) const = default;

    Quantity operator+(Quantity other) const { return {value + other.value}; }
    Quantity& operator+=(Quantity other) { value += other.value; return *this; }
    Quantity& operator-=(Quantity other) { value -= other.value; return *this; }
};

// Arrival order. A lower number came first.
struct Seq {
    std::uint64_t value = 0;
    auto operator<=>(const Seq&) const = default;
};

// IDs can only be checked for equality.
struct OrderId {  // assigned by the exchange
    std::uint64_t value = 0;
    bool operator==(const OrderId&) const = default;
};

struct ClientOrderId {  // chosen by the client
    std::uint64_t value = 0;
    bool operator==(const ClientOrderId&) const = default;
};

struct ParticipantId {
    std::uint64_t value = 0;
    bool operator==(const ParticipantId&) const = default;
};

struct SessionId {
    std::uint64_t value = 0;
    bool operator==(const SessionId&) const = default;
};

// Enums start at 1, so a zeroed value is never valid.
enum class Side : std::uint8_t { BID = 1, ASK = 2 };

enum class TimeInForce : std::uint8_t {
    GTC = 1,  // rests until filled or canceled
    DAY = 2,  // rests until the end of the trading day
    IOC = 3,  // fills what it can now, cancels the rest
    FOK = 4   // fills completely now, or is canceled
};

constexpr bool valid_side(Side side) {
    return side == Side::BID || side == Side::ASK;
}

// Only GTC and DAY orders can stay on the book.
constexpr bool can_rest(TimeInForce tif) {
    return tif == TimeInForce::GTC || tif == TimeInForce::DAY;
}

}  // namespace Exchange

// Lets OrderId be a key in std::unordered_map.
template <>
struct std::hash<Exchange::OrderId> {
    std::size_t operator()(Exchange::OrderId id) const noexcept {
        return std::hash<std::uint64_t>{}(id.value);
    }
};
