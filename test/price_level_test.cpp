#include "exchange/clob/price_level.hpp"

#include "exchange/clob/order_node.hpp"
#include "exchange/types.hpp"

#include "test_helpers.hpp"
#include <gtest/gtest.h>

namespace {

using namespace Exchange;
using Exchange::CLOB::OrderNode;
using Exchange::CLOB::PriceLevel;
using Exchange::Test::make_order;

// CLOB spec example: offer 101 holds 5001 (10 lots), 5002 (20) and 5003 (30).
// All members public: a plain struct each test builds, rather than a fixture
// with protected members.
struct SpecExample {
    SpecExample() {
        a.init(make_order(5001, Side::Ask, 101, 10));
        b.init(make_order(5002, Side::Ask, 101, 20));
        c.init(make_order(5003, Side::Ask, 101, 30));
        level.push_back(&a);
        level.push_back(&b);
        level.push_back(&c);
    }

    SpecExample(const SpecExample&) = delete;
    SpecExample& operator=(const SpecExample&) = delete;
    SpecExample(SpecExample&&) = delete;
    SpecExample& operator=(SpecExample&&) = delete;
    ~SpecExample() = default;

    PriceLevel level{Side::Ask, 101};
    OrderNode a;
    OrderNode b;
    OrderNode c;
};

TEST(PriceLevel, StartsEmpty) {
    const PriceLevel level{Side::Bid, 100};
    EXPECT_TRUE(level.empty());
    EXPECT_EQ(level.order_count, 0U);
    EXPECT_EQ(level.aggregate_remaining_lots, 0);
    EXPECT_TRUE(level.validate());
}

TEST(PriceLevel, PushBackKeepsArrivalOrder) {
    SpecExample s;
    EXPECT_EQ(s.level.head, &s.a);
    EXPECT_EQ(s.level.tail, &s.c);
    EXPECT_EQ(s.a.next, &s.b);
    EXPECT_EQ(s.c.prev, &s.b);
    EXPECT_EQ(s.level.aggregate_remaining_lots, 60);
    EXPECT_EQ(s.level.order_count, 3U);
    EXPECT_EQ(s.a.level, &s.level);
    EXPECT_TRUE(s.level.validate());
}

TEST(PriceLevel, PartialFillKeepsQueuePosition) {
    SpecExample s;
    s.level.reduce(&s.a, 4);
    s.a.filled_lots += 4;
    EXPECT_EQ(s.level.head, &s.a);
    EXPECT_EQ(s.a.remaining_lots, 6);
    EXPECT_EQ(s.a.total_qty(), 10);
    EXPECT_EQ(s.level.aggregate_remaining_lots, 56);
    EXPECT_TRUE(s.level.validate());
}

TEST(PriceLevel, FullFillOfHeadPromotesNext) {
    SpecExample s;
    // Spec: if 5001 fills completely, aggregate becomes 50, count 2, head 5002.
    s.level.reduce(&s.a, 10);
    s.level.erase(&s.a);
    EXPECT_EQ(s.level.head, &s.b);
    EXPECT_EQ(s.b.prev, nullptr);
    EXPECT_EQ(s.level.aggregate_remaining_lots, 50);
    EXPECT_EQ(s.level.order_count, 2U);
    EXPECT_FALSE(s.a.is_linked());
    EXPECT_TRUE(s.level.validate());
}

TEST(PriceLevel, EraseFromMiddle) {
    SpecExample s;
    s.level.erase(&s.b);
    EXPECT_EQ(s.a.next, &s.c);
    EXPECT_EQ(s.c.prev, &s.a);
    EXPECT_EQ(s.level.aggregate_remaining_lots, 40);
    EXPECT_TRUE(s.level.validate());
}

TEST(PriceLevel, EraseTail) {
    SpecExample s;
    s.level.erase(&s.c);
    EXPECT_EQ(s.level.tail, &s.b);
    EXPECT_EQ(s.b.next, nullptr);
    EXPECT_TRUE(s.level.validate());
}

TEST(PriceLevel, EraseAllLeavesEmptyLevel) {
    SpecExample s;
    s.level.erase(&s.b);
    s.level.erase(&s.a);
    s.level.erase(&s.c);
    EXPECT_TRUE(s.level.empty());
    EXPECT_EQ(s.level.tail, nullptr);
    EXPECT_EQ(s.level.order_count, 0U);
    EXPECT_EQ(s.level.aggregate_remaining_lots, 0);
    EXPECT_TRUE(s.level.validate());
}

TEST(PriceLevel, ValidateCatchesWrongAggregate) {
    SpecExample s;
    s.level.aggregate_remaining_lots += 1;
    EXPECT_FALSE(s.level.validate());
}

TEST(PriceLevel, ValidateCatchesOutOfOrderPriority) {
    SpecExample s;
    s.c.priority_seq = 1;  // newer than s.b in the queue, but an older sequence
    EXPECT_FALSE(s.level.validate());
}

TEST(PriceLevel, ValidateCatchesWrongPrice) {
    SpecExample s;
    s.b.price_ticks = 102;
    EXPECT_FALSE(s.level.validate());
}

}  // namespace
