// Builds the CLOB spec's example book (bids 98-100, offers 101-103) and
// prints it as MBP: price, total lots and order count per level.
#include "exchange/clob/book_side.hpp"
#include "exchange/clob/order_node.hpp"
#include "exchange/clob/order_pool.hpp"
#include "exchange/types.hpp"
#include "exchange/validation.hpp"
#include "exchange/version.hpp"

#include <array>
#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include <string_view>

namespace {

using namespace Exchange;
using namespace Exchange::CLOB;

constexpr InstrumentId kInstrument = 1;

// Validates a request the way the matching engine will, then rests it.
template <Side S>
bool rest(OrderPool& pool, BookSide<S>& side, std::uint64_t id, Price price) {
    const NewOrderRequest request{
        .client_order_id = ClientOrderId{id},
        .participant_id = ParticipantId{1},
        .session_id = SessionId{1},
        .instrument_id = kInstrument,
        .side = S,
        .order_type = OrderType::Limit,
        .time_in_force = TimeInForce::Gtc,
        .price_ticks = price,
        .quantity_lots = 10,
    };
    if (!validate_new_order(request, kInstrument)) {
        return false;
    }
    OrderNode* node = pool.acquire(OrderInit{
        .exchange_order_id = ExchangeOrderId{id},
        .client_order_id = request.client_order_id,
        .participant_id = request.participant_id,
        .session_id = request.session_id,
        .side = S,
        .time_in_force = request.time_in_force,
        .price_ticks = price,
        .filled_lots = 0,
        .remaining_lots = request.quantity_lots,
        .priority_seq = id,
    });
    if (node == nullptr) {
        return false;
    }
    side.add(node);
    return true;
}

template <Side S>
void print_side(const char* name, const BookSide<S>& side) {
    // PRId64 / PRIu64 are the printf conversions for int64_t / uint64_t on
    // every platform (long on Linux, long long on macOS and Windows).
    for (const auto& [price, level] : side) {
        std::printf("  %s %5" PRId64 "  %4" PRId64 " lots  %" PRIu64 " orders\n", name, price,
                    level.aggregate_remaining_lots, level.order_count);
    }
}

}  // namespace

int main() {
    // A string_view is not guaranteed to be null-terminated, so print it with
    // an explicit length (%.*s) rather than as a C string.
    const std::string_view v = version();
    std::printf("exchange %.*s\n", static_cast<int>(v.size()), v.data());

    OrderPool pool{32};
    BidSide bids;
    AskSide asks;
    std::uint64_t id = 1;

    // Offers: 4 orders at 103, 3 at 102, 2 at 101. Bids: 1 at 100, 1 at 99, 2 at 98.
    constexpr std::array<Price, 9> kAskPrices{103, 103, 103, 103, 102, 102, 102, 101, 101};
    constexpr std::array<Price, 4> kBidPrices{100, 99, 98, 98};
    for (const Price price : kAskPrices) {
        if (!rest(pool, asks, id++, price)) {
            return 1;
        }
    }
    for (const Price price : kBidPrices) {
        if (!rest(pool, bids, id++, price)) {
            return 1;
        }
    }

    print_side("ASK", asks);
    print_side("BID", bids);
    if (bids.best() != nullptr && asks.best() != nullptr) {
        const Price bid = bids.best()->price_ticks;
        const Price ask = asks.best()->price_ticks;
        std::printf("best bid %" PRId64 " | best offer %" PRId64 " | spread %" PRId64 " tick(s)\n",
                    bid, ask, ask - bid);
    }
    return bids.validate() && asks.validate() ? 0 : 1;
}
