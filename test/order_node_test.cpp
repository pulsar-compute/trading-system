#include "exchange/clob/order_node.hpp"

#include "exchange/types.hpp"

#include "test_helpers.hpp"
#include <gtest/gtest.h>

namespace {

using namespace Exchange;
using Exchange::CLOB::OrderNode;
using Exchange::Test::make_order;

TEST(OrderNode, InitCopiesFieldsAndLeavesNodeUnlinked) {
    OrderNode node;
    node.init(make_order(5001, Side::Ask, 101, 15));

    EXPECT_EQ(node.exchange_order_id, ExchangeOrderId{5001});
    EXPECT_EQ(node.client_order_id, ClientOrderId{6001});
    EXPECT_EQ(node.side, Side::Ask);
    EXPECT_EQ(node.price_ticks, 101);
    EXPECT_EQ(node.remaining_lots, 15);
    EXPECT_EQ(node.priority_seq, 5001U);
    EXPECT_FALSE(node.is_linked());
    EXPECT_EQ(node.next, nullptr);
    EXPECT_EQ(node.prev, nullptr);
    EXPECT_TRUE(node.validate());
}

TEST(OrderNode, InitClearsOldLinks) {
    OrderNode other;
    OrderNode node;
    node.next = &other;
    node.owner_prev = &other;
    node.init(make_order(1, Side::Bid, 100, 1));
    EXPECT_EQ(node.next, nullptr);
    EXPECT_EQ(node.owner_prev, nullptr);
}

TEST(OrderNode, TotalIsFilledPlusRemaining) {
    // CLOB spec example: order 5001, 15 lots total, 5 filled, 10 remaining.
    auto init = make_order(5001, Side::Ask, 101, 10);
    init.filled_lots = 5;
    OrderNode node;
    node.init(init);
    EXPECT_EQ(node.total_qty(), 15);
    EXPECT_TRUE(node.validate());
}

TEST(OrderNode, ZeroedNodeIsInvalid) {
    const OrderNode node;
    EXPECT_FALSE(node.validate());
}

TEST(OrderNode, RejectsNonRestingTimeInForce) {
    auto init = make_order(1, Side::Bid, 100, 1);
    init.time_in_force = TimeInForce::Ioc;
    OrderNode node;
    node.init(init);
    EXPECT_FALSE(node.validate());
}

TEST(OrderNode, RejectsNonPositiveRemaining) {
    OrderNode node;
    node.init(make_order(1, Side::Bid, 100, 0));
    EXPECT_FALSE(node.validate());
}

TEST(OrderNode, RejectsNegativeFilled) {
    auto init = make_order(1, Side::Bid, 100, 1);
    init.filled_lots = -1;
    OrderNode node;
    node.init(init);
    EXPECT_FALSE(node.validate());
}

}  // namespace
