#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>

namespace Exchange {

// ---------------------------------------------------------------------------
// Scalar types
// ---------------------------------------------------------------------------

/// Price in integer ticks. Signed, with no sign rule: futures spreads (and,
/// rarely, outright futures) trade at zero or negative prices.
using Price = std::int64_t;

/// Quantity in lots. Signed so that bad input (a caller's -1) is detectable
/// instead of wrapping to a huge positive value. Validation keeps it > 0 on
/// the way in; the book keeps it >= 0.
using Qty = std::int64_t;

using Seq = std::uint64_t;
using Count = std::uint64_t;
using InstrumentId = std::uint32_t;

// ---------------------------------------------------------------------------
// Strong identifiers
//
// Every ID is a u64 on the wire, but they must not be interchangeable in
// code. With plain aliases, swapping exchange_order_id and client_order_id
// in a call compiles silently. StrongId makes that a compile error at no
// runtime cost. IDs only need ==, hashing and a "none" check.
// ---------------------------------------------------------------------------
template <typename Tag>
class StrongId {
public:
    /// The "none / not assigned" value (0).
    constexpr StrongId() noexcept = default;
    constexpr explicit StrongId(std::uint64_t value) noexcept : value_{value} {}

    /// The raw ID, for hashing and serialization.
    [[nodiscard]] constexpr std::uint64_t value() const noexcept { return value_; }
    /// False for the reserved value 0.
    [[nodiscard]] constexpr bool valid() const noexcept { return value_ != 0; }

    constexpr bool operator==(const StrongId&) const noexcept = default;

private:
    std::uint64_t value_{0};
};

using ExchangeOrderId = StrongId<struct ExchangeOrderIdTag>;
using ClientOrderId = StrongId<struct ClientOrderIdTag>;
using ParticipantId = StrongId<struct ParticipantIdTag>;
using SessionId = StrongId<struct SessionIdTag>;
using TradeId = StrongId<struct TradeIdTag>;

static_assert(sizeof(ExchangeOrderId) == sizeof(std::uint64_t));

// ---------------------------------------------------------------------------
// Enums. Values start at 1 so a zeroed or garbage wire field is always
// invalid, rather than silently meaning Side::Bid or TimeInForce::Gtc.
// ---------------------------------------------------------------------------
enum class Side : std::uint8_t { Bid = 1, Ask = 2 };

enum class OrderType : std::uint8_t { Limit = 1, Market = 2 };

enum class TimeInForce : std::uint8_t {
    Gtc = 1,  ///< Rests until filled or cancelled.
    Day = 2,  ///< Rests until the end of the session.
    Ioc = 3,  ///< Fills what it can now, cancels the remainder.
    Fok = 4,  ///< Fills entirely now, or is cancelled entirely.
};

enum class MessageType : std::uint8_t { New = 1, Modify = 2, Cancel = 3 };

enum class CancelScope : std::uint8_t {
    Order = 1,       ///< One order, by exchange_order_id.
    PriceLevel = 2,  ///< The participant's orders at one price on one side.
    Side = 3,        ///< The participant's orders on one side.
    Mass = 4,        ///< All of the participant's orders.
};

enum class ResponseType : std::uint8_t {
    Ack = 1,
    Reject = 2,
    Fill = 3,
    CancelAck = 4,
    ModifyAck = 5,
};

/// Why a request was rejected. Sent in REJECT responses, and returned
/// through std::expected by validation. There is no "none" value: an
/// expected that holds a value already means success.
enum class RejectReason : std::uint8_t {
    WrongInstrument = 1,
    InvalidId = 2,
    InvalidSide = 3,
    InvalidOrderType = 4,
    InvalidTimeInForce = 5,
    TimeInForceNotAllowed = 6,  ///< e.g. MARKET with GTC.
    NonPositiveQuantity = 7,
    DuplicateClientOrderId = 8,
    UnknownOrder = 9,
    BookFull = 10,  ///< The order pool has no free slot.
};

/// Why resting or incoming quantity was cancelled. Sent in CANCEL_ACK.
enum class CancelReason : std::uint8_t {
    User = 1,
    IocRemainder = 2,
    FokUnfilled = 3,
    SelfTrade = 4,
    MarketNoLiquidity = 5,
    EndOfDay = 6,
    Disconnect = 7,
};

// ---------------------------------------------------------------------------
// Side rules
// ---------------------------------------------------------------------------
constexpr bool valid_side(Side side) noexcept {
    return side == Side::Bid || side == Side::Ask;
}

constexpr Side opposite(Side side) noexcept {
    return side == Side::Bid ? Side::Ask : Side::Bid;
}

// ---------------------------------------------------------------------------
// Order type and time-in-force rules (matching spec, "Design Decisions")
// ---------------------------------------------------------------------------
constexpr bool valid_order_type(OrderType type) noexcept {
    return type == OrderType::Limit || type == OrderType::Market;
}

constexpr bool valid_tif(TimeInForce tif) noexcept {
    return tif == TimeInForce::Gtc || tif == TimeInForce::Day || tif == TimeInForce::Ioc ||
           tif == TimeInForce::Fok;
}

/// LIMIT supports GTC, DAY, IOC and FOK. MARKET supports IOC and FOK only.
constexpr bool tif_allowed(OrderType type, TimeInForce tif) noexcept {
    if (type == OrderType::Limit) {
        return valid_tif(tif);
    }
    if (type == OrderType::Market) {
        return tif == TimeInForce::Ioc || tif == TimeInForce::Fok;
    }
    return false;
}

/// Only GTC and DAY orders rest in the book.
constexpr bool can_rest(TimeInForce tif) noexcept {
    return tif == TimeInForce::Gtc || tif == TimeInForce::Day;
}

constexpr bool allows_partial_fill(TimeInForce tif) noexcept {
    return valid_tif(tif) && tif != TimeInForce::Fok;
}

// ---------------------------------------------------------------------------
// Quantity rules
// ---------------------------------------------------------------------------
constexpr bool valid_quantity(Qty qty) noexcept {
    return qty > 0;
}

/// True if a + b is non-negative and does not overflow.
constexpr bool can_add_quantity(Qty a, Qty b) noexcept {
    return a >= 0 && b >= 0 && b <= std::numeric_limits<Qty>::max() - a;
}

// ---------------------------------------------------------------------------
// Price rules
// ---------------------------------------------------------------------------

/// True if `a` has strictly better priority than `b` on `side`.
constexpr bool better_price(Side side, Price a, Price b) noexcept {
    return side == Side::Bid ? a > b : a < b;
}

/// True if an incoming limit on `incoming_side` can trade against a resting
/// price on the opposite side. Buy crosses if limit >= ask; sell crosses if
/// limit <= bid.
constexpr bool crosses(Side incoming_side, Price limit, Price resting) noexcept {
    return incoming_side == Side::Bid ? limit >= resting : limit <= resting;
}

}  // namespace Exchange

/// Lets strong IDs be keys in std::unordered_map / std::unordered_set.
template <typename Tag>
struct std::hash<Exchange::StrongId<Tag>> {
    std::size_t operator()(const Exchange::StrongId<Tag>& id) const noexcept {
        return std::hash<std::uint64_t>{}(id.value());
    }
};
