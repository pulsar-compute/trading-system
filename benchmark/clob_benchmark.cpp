#include "exchange/clob/book_side.hpp"
#include "exchange/clob/order_node.hpp"
#include "exchange/clob/order_pool.hpp"
#include "exchange/clob/price_level.hpp"
#include "exchange/types.hpp"

#include <benchmark/benchmark.h>

#include <cstddef>
#include <cstdint>
#include <random>
#include <vector>

namespace {

using namespace Exchange;
using namespace Exchange::CLOB;

OrderInit make_order(std::uint64_t id, Side side, Price price) {
    return OrderInit{
        .exchange_order_id = ExchangeOrderId{id},
        .client_order_id = ClientOrderId{id},
        .participant_id = ParticipantId{1},
        .session_id = SessionId{1},
        .side = side,
        .time_in_force = TimeInForce::Gtc,
        .price_ticks = price,
        .filled_lots = 0,
        .remaining_lots = 10,
        .priority_seq = id,
    };
}

// Append and erase at one price level: the O(1) FIFO operations.
void BM_PriceLevel_PushErase(benchmark::State& state) {
    PriceLevel level{Side::Ask, 101};
    OrderNode node;
    node.init(make_order(1, Side::Ask, 101));
    for (auto _ : state) {
        level.push_back(&node);
        level.erase(&node);
        benchmark::DoNotOptimize(level.head);
    }
}
BENCHMARK(BM_PriceLevel_PushErase);

// Add then remove one order on a side that already holds `levels` price
// levels with 4 orders each. Measures the std::map lookup at depth P.
void BM_BookSide_AddRemove(benchmark::State& state) {
    const auto levels = static_cast<std::size_t>(state.range(0));
    OrderPool pool{levels * 4 + 1};
    AskSide asks;
    std::uint64_t id = 1;
    for (std::size_t p = 0; p < levels; ++p) {
        for (int k = 0; k < 4; ++k) {
            asks.add(pool.acquire(make_order(id++, Side::Ask, 1000 + static_cast<Price>(p))));
        }
    }
    const Price mid = 1000 + static_cast<Price>(levels / 2);
    for (auto _ : state) {
        OrderNode* node = pool.acquire(make_order(id, Side::Ask, mid));
        asks.add(node);
        asks.remove(node);
        pool.release(node);
    }
}
BENCHMARK(BM_BookSide_AddRemove)->Arg(10)->Arg(100)->Arg(1000);

// Add and remove at a new price, so a map node is created and erased each
// time: the cost the CLOB spec's level pool was meant to avoid.
void BM_BookSide_NewLevel(benchmark::State& state) {
    OrderPool pool{1};
    AskSide asks;
    for (auto _ : state) {
        OrderNode* node = pool.acquire(make_order(1, Side::Ask, 500));
        asks.add(node);
        asks.remove(node);
        pool.release(node);
    }
}
BENCHMARK(BM_BookSide_NewLevel);

// Reading the best level, as the matching engine does on every incoming order.
void BM_BookSide_Best(benchmark::State& state) {
    OrderPool pool{1000};
    BidSide bids;
    std::mt19937_64 rng{1};
    std::uniform_int_distribution<Price> price{900, 1000};
    for (std::uint64_t id = 1; id <= 1000; ++id) {
        bids.add(pool.acquire(make_order(id, Side::Bid, price(rng))));
    }
    for (auto _ : state) {
        benchmark::DoNotOptimize(bids.best());
    }
}
BENCHMARK(BM_BookSide_Best);

}  // namespace

BENCHMARK_MAIN();
