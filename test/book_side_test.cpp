#include "exchange/clob/book_side.hpp"

#include "exchange/clob/order_node.hpp"
#include "exchange/clob/order_pool.hpp"
#include "exchange/types.hpp"

#include "test_helpers.hpp"
#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <map>
#include <random>
#include <vector>

namespace {

using namespace Exchange;
using Exchange::CLOB::AskSide;
using Exchange::CLOB::BidSide;
using Exchange::CLOB::OrderNode;
using Exchange::CLOB::OrderPool;
using Exchange::Test::make_order;

TEST(BookSide, EmptySideHasNoBest) {
    const BidSide bids;
    EXPECT_TRUE(bids.empty());
    EXPECT_EQ(bids.best(), nullptr);
    EXPECT_TRUE(bids.validate());
}

TEST(BookSide, BidsBestIsHighest) {
    OrderPool pool{8};
    BidSide bids;
    bids.add(pool.acquire(make_order(1, Side::Bid, 98, 10)));
    bids.add(pool.acquire(make_order(2, Side::Bid, 100, 10)));
    bids.add(pool.acquire(make_order(3, Side::Bid, 99, 10)));

    ASSERT_NE(bids.best(), nullptr);
    EXPECT_EQ(bids.best()->price_ticks, 100);

    std::vector<Price> order;
    for (const auto& [price, level] : bids) {
        order.push_back(price);
    }
    EXPECT_EQ(order, (std::vector<Price>{100, 99, 98}));
    EXPECT_TRUE(bids.validate());
}

TEST(BookSide, AsksBestIsLowest) {
    OrderPool pool{8};
    AskSide asks;
    asks.add(pool.acquire(make_order(1, Side::Ask, 103, 10)));
    asks.add(pool.acquire(make_order(2, Side::Ask, 101, 10)));
    asks.add(pool.acquire(make_order(3, Side::Ask, 102, 10)));

    ASSERT_NE(asks.best(), nullptr);
    EXPECT_EQ(asks.best()->price_ticks, 101);

    std::vector<Price> order;
    for (const auto& [price, level] : asks) {
        order.push_back(price);
    }
    EXPECT_EQ(order, (std::vector<Price>{101, 102, 103}));
}

TEST(BookSide, SamePriceSharesOneLevelInArrivalOrder) {
    OrderPool pool{8};
    AskSide asks;
    OrderNode* first = pool.acquire(make_order(1, Side::Ask, 101, 10));
    OrderNode* second = pool.acquire(make_order(2, Side::Ask, 101, 20));
    asks.add(first);
    asks.add(second);

    EXPECT_EQ(asks.level_count(), 1U);
    const auto* level = asks.find(101);
    ASSERT_NE(level, nullptr);
    EXPECT_EQ(level->head, first);
    EXPECT_EQ(level->tail, second);
    EXPECT_EQ(level->aggregate_remaining_lots, 30);
    EXPECT_EQ(first->level, level);
}

TEST(BookSide, RemovingLastOrderErasesLevel) {
    OrderPool pool{8};
    BidSide bids;
    OrderNode* best = pool.acquire(make_order(1, Side::Bid, 100, 10));
    bids.add(best);
    bids.add(pool.acquire(make_order(2, Side::Bid, 99, 10)));

    bids.remove(best);
    EXPECT_EQ(bids.find(100), nullptr);
    ASSERT_NE(bids.best(), nullptr);
    EXPECT_EQ(bids.best()->price_ticks, 99);
    EXPECT_FALSE(best->is_linked());
    EXPECT_TRUE(bids.validate());
}

TEST(BookSide, LevelPointersSurviveOtherInsertsAndErases) {
    // std::map never moves its nodes, so OrderNode::level stays valid.
    OrderPool pool{64};
    BidSide bids;
    OrderNode* anchor = pool.acquire(make_order(1, Side::Bid, 50, 1));
    bids.add(anchor);
    const auto* anchor_level = anchor->level;

    std::vector<OrderNode*> others;
    for (std::uint64_t i = 0; i < 40; ++i) {
        OrderNode* node =
            pool.acquire(make_order(i + 2, Side::Bid, static_cast<Price>(i) * 3 - 20, 1));
        others.push_back(node);
        bids.add(node);
    }
    for (OrderNode* node : others) {
        if (node->price_ticks != 50) {
            bids.remove(node);
        }
    }
    EXPECT_EQ(anchor->level, anchor_level);
    EXPECT_EQ(bids.find(50), anchor_level);
    EXPECT_TRUE(bids.validate());
}

TEST(BookSide, NegativePricesSortCorrectly) {
    OrderPool pool{4};
    BidSide bids;
    bids.add(pool.acquire(make_order(1, Side::Bid, -10, 1)));
    bids.add(pool.acquire(make_order(2, Side::Bid, -3, 1)));
    ASSERT_NE(bids.best(), nullptr);
    EXPECT_EQ(bids.best()->price_ticks, -3);
}

// Reference model for the differential test: price -> queue of order IDs,
// best (lowest ask) first.
using Model = std::map<Price, std::deque<std::uint64_t>>;

// Compares the book's ask side with the model, level by level and order by
// order. Returns an assertion result so the failure says where they differ.
::testing::AssertionResult same_as_model(const AskSide& asks, const Model& model) {
    if (!asks.validate()) {
        return ::testing::AssertionFailure() << "book invariants broken";
    }
    if (asks.level_count() != model.size()) {
        return ::testing::AssertionFailure()
               << "level count " << asks.level_count() << " != model " << model.size();
    }
    auto expected = model.begin();
    for (const auto& [price, level] : asks) {
        if (price != expected->first) {
            return ::testing::AssertionFailure() << "price " << price << " != " << expected->first;
        }
        std::vector<std::uint64_t> ids;
        for (const OrderNode* node = level.head; node != nullptr; node = node->next) {
            ids.push_back(node->exchange_order_id.value());
        }
        if (!std::ranges::equal(ids, expected->second)) {
            return ::testing::AssertionFailure() << "FIFO order differs at price " << price;
        }
        ++expected;
    }
    return ::testing::AssertionSuccess();
}

// Removes `node` from the book, the model and the pool.
void remove_everywhere(AskSide& asks, Model& model, OrderPool& pool, OrderNode* node) {
    auto& queue = model[node->price_ticks];
    std::erase(queue, node->exchange_order_id.value());
    if (queue.empty()) {
        model.erase(node->price_ticks);
    }
    asks.remove(node);
    pool.release(node);
}

// Differential test: random adds and removes against the reference model.
// Seeded, so failures reproduce.
TEST(BookSide, MatchesReferenceModelUnderRandomOperations) {
    constexpr std::size_t kOps = 20000;
    OrderPool pool{kOps};
    AskSide asks;
    Model model;
    std::vector<OrderNode*> live;

    std::mt19937_64 rng{12345};
    std::uniform_int_distribution<Price> price_dist{95, 110};
    std::uniform_int_distribution<Qty> qty_dist{1, 100};
    std::uniform_int_distribution<int> action{0, 2};  // 2/3 adds, 1/3 removes

    for (std::uint64_t id = 1; id <= kOps; ++id) {
        if (live.empty() || action(rng) != 0) {
            const Price price = price_dist(rng);
            OrderNode* node = pool.acquire(make_order(id, Side::Ask, price, qty_dist(rng)));
            ASSERT_NE(node, nullptr);
            asks.add(node);
            model[price].push_back(id);
            live.push_back(node);
        } else {
            std::uniform_int_distribution<std::size_t> pick{0, live.size() - 1};
            const std::size_t index = pick(rng);
            remove_everywhere(asks, model, pool, live[index]);
            live[index] = live.back();
            live.pop_back();
        }
        if (id % 500 == 0) {
            ASSERT_TRUE(same_as_model(asks, model)) << "after operation " << id;
        }
    }
}

}  // namespace
