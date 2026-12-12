#include "exchange/types.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <type_traits>
#include <unordered_set>

namespace {

using namespace Exchange;

// Strong IDs: the compiler stops IDs of different kinds from mixing.
static_assert(!std::is_convertible_v<ClientOrderId, ExchangeOrderId>);
static_assert(!std::is_convertible_v<ParticipantId, SessionId>);
static_assert(!std::is_convertible_v<std::uint64_t, ExchangeOrderId>);
static_assert(std::is_trivially_copyable_v<ExchangeOrderId>);

TEST(StrongId, DefaultIsNotValid) {
    EXPECT_FALSE(ExchangeOrderId{}.valid());
    EXPECT_FALSE(ExchangeOrderId{0}.valid());
    EXPECT_TRUE(ExchangeOrderId{1}.valid());
}

TEST(StrongId, ComparesByValue) {
    EXPECT_EQ(ClientOrderId{5}, ClientOrderId{5});
    EXPECT_NE(ClientOrderId{5}, ClientOrderId{6});
}

TEST(StrongId, WorksAsHashKey) {
    std::unordered_set<ExchangeOrderId> ids;
    EXPECT_TRUE(ids.insert(ExchangeOrderId{42}).second);
    EXPECT_FALSE(ids.insert(ExchangeOrderId{42}).second);
    EXPECT_TRUE(ids.contains(ExchangeOrderId{42}));
}

TEST(Side, ValidOnlyForDefinedValues) {
    EXPECT_TRUE(valid_side(Side::Bid));
    EXPECT_TRUE(valid_side(Side::Ask));
    // A zeroed or garbage wire byte is invalid.
    EXPECT_FALSE(valid_side(static_cast<Side>(0)));
    EXPECT_FALSE(valid_side(static_cast<Side>(3)));
}

TEST(Side, Opposite) {
    EXPECT_EQ(opposite(Side::Bid), Side::Ask);
    EXPECT_EQ(opposite(Side::Ask), Side::Bid);
}

TEST(TimeInForce, LimitAllowsAll) {
    for (auto tif : {TimeInForce::Gtc, TimeInForce::Day, TimeInForce::Ioc, TimeInForce::Fok}) {
        EXPECT_TRUE(tif_allowed(OrderType::Limit, tif));
    }
}

TEST(TimeInForce, MarketAllowsOnlyIocAndFok) {
    EXPECT_TRUE(tif_allowed(OrderType::Market, TimeInForce::Ioc));
    EXPECT_TRUE(tif_allowed(OrderType::Market, TimeInForce::Fok));
    EXPECT_FALSE(tif_allowed(OrderType::Market, TimeInForce::Gtc));
    EXPECT_FALSE(tif_allowed(OrderType::Market, TimeInForce::Day));
}

TEST(TimeInForce, OnlyGtcAndDayRest) {
    EXPECT_TRUE(can_rest(TimeInForce::Gtc));
    EXPECT_TRUE(can_rest(TimeInForce::Day));
    EXPECT_FALSE(can_rest(TimeInForce::Ioc));
    EXPECT_FALSE(can_rest(TimeInForce::Fok));
}

TEST(TimeInForce, OnlyFokForbidsPartialFill) {
    EXPECT_TRUE(allows_partial_fill(TimeInForce::Ioc));
    EXPECT_FALSE(allows_partial_fill(TimeInForce::Fok));
    EXPECT_FALSE(allows_partial_fill(static_cast<TimeInForce>(0)));
}

TEST(Quantity, MustBePositive) {
    EXPECT_TRUE(valid_quantity(1));
    EXPECT_FALSE(valid_quantity(0));
    EXPECT_FALSE(valid_quantity(-1));
}

TEST(Quantity, AddChecksOverflowAndSign) {
    constexpr Qty kMax = std::numeric_limits<Qty>::max();
    EXPECT_TRUE(can_add_quantity(0, kMax));
    EXPECT_TRUE(can_add_quantity(kMax - 1, 1));
    EXPECT_FALSE(can_add_quantity(kMax, 1));
    EXPECT_FALSE(can_add_quantity(-1, 5));
    EXPECT_FALSE(can_add_quantity(5, -1));
}

TEST(Price, BetterPriceDependsOnSide) {
    EXPECT_TRUE(better_price(Side::Bid, 100, 99));
    EXPECT_FALSE(better_price(Side::Bid, 99, 100));
    EXPECT_TRUE(better_price(Side::Ask, 99, 100));
    EXPECT_FALSE(better_price(Side::Ask, 100, 100));
}

TEST(Price, CrossesAtOrThroughTheRestingPrice) {
    EXPECT_TRUE(crosses(Side::Bid, 101, 101));
    EXPECT_TRUE(crosses(Side::Bid, 102, 101));
    EXPECT_FALSE(crosses(Side::Bid, 100, 101));
    EXPECT_TRUE(crosses(Side::Ask, 100, 100));
    EXPECT_TRUE(crosses(Side::Ask, 99, 100));
    EXPECT_FALSE(crosses(Side::Ask, 101, 100));
}

TEST(Price, NegativePricesCompareNormally) {
    // Calendar spreads can trade below zero.
    EXPECT_TRUE(better_price(Side::Bid, -5, -10));
    EXPECT_TRUE(crosses(Side::Bid, -5, -6));
}

}  // namespace
