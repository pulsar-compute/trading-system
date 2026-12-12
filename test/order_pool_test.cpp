#include "exchange/clob/order_pool.hpp"

#include "exchange/clob/order_node.hpp"
#include "exchange/types.hpp"

#include "test_helpers.hpp"
#include <gtest/gtest.h>

#include <cstdint>
#include <set>

namespace {

using namespace Exchange;
using Exchange::CLOB::OrderNode;
using Exchange::CLOB::OrderPool;
using Exchange::Test::make_order;

TEST(OrderPool, StartsWithAllSlotsFree) {
    const OrderPool pool{4};
    EXPECT_EQ(pool.capacity(), 4U);
    EXPECT_EQ(pool.in_use(), 0U);
    EXPECT_EQ(pool.available(), 4U);
}

TEST(OrderPool, AcquireInitialisesTheSlot) {
    OrderPool pool{2};
    OrderNode* node = pool.acquire(make_order(9, Side::Bid, 100, 5));
    ASSERT_NE(node, nullptr);
    EXPECT_EQ(node->exchange_order_id, ExchangeOrderId{9});
    EXPECT_EQ(node->next, nullptr);  // free-list link cleared
    EXPECT_TRUE(node->validate());
    EXPECT_TRUE(pool.owns(node));
    EXPECT_EQ(pool.in_use(), 1U);
}

TEST(OrderPool, ReturnsNullWhenFull) {
    OrderPool pool{2};
    EXPECT_NE(pool.acquire(make_order(1, Side::Bid, 100, 1)), nullptr);
    EXPECT_NE(pool.acquire(make_order(2, Side::Bid, 100, 1)), nullptr);
    EXPECT_EQ(pool.acquire(make_order(3, Side::Bid, 100, 1)), nullptr);
    EXPECT_EQ(pool.available(), 0U);
}

TEST(OrderPool, ZeroCapacityIsAlwaysFull) {
    OrderPool pool{0};
    EXPECT_EQ(pool.acquire(make_order(1, Side::Bid, 100, 1)), nullptr);
}

TEST(OrderPool, ReleasedSlotIsReused) {
    OrderPool pool{1};
    OrderNode* first = pool.acquire(make_order(1, Side::Bid, 100, 1));
    pool.release(first);
    EXPECT_EQ(pool.in_use(), 0U);
    OrderNode* second = pool.acquire(make_order(2, Side::Ask, 101, 3));
    EXPECT_EQ(second, first);
    EXPECT_EQ(second->exchange_order_id, ExchangeOrderId{2});
}

TEST(OrderPool, HandsOutDistinctAlignedSlots) {
    constexpr std::uint64_t kCapacity = 100;
    OrderPool pool{kCapacity};
    std::set<const OrderNode*> seen;
    for (std::uint64_t i = 1; i <= kCapacity; ++i) {
        const OrderNode* node = pool.acquire(make_order(i, Side::Bid, 100, 1));
        ASSERT_NE(node, nullptr);
        EXPECT_TRUE(seen.insert(node).second);
        // Slots must start on a cache line for the OrderNode layout to hold.
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
        EXPECT_EQ(reinterpret_cast<std::uintptr_t>(node) % 64, 0U);
    }
}

TEST(OrderPool, DoesNotOwnOutsideNodes) {
    const OrderPool pool{2};
    const OrderNode outside;
    EXPECT_FALSE(pool.owns(&outside));
    EXPECT_FALSE(pool.owns(nullptr));
}

}  // namespace
