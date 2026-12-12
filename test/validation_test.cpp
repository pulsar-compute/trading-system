#include "exchange/validation.hpp"

#include "exchange/types.hpp"

#include <gtest/gtest.h>

namespace {

using namespace Exchange;

constexpr InstrumentId kInstrument = 1;

NewOrderRequest valid_limit() {
    return NewOrderRequest{
        .client_order_id = ClientOrderId{10},
        .participant_id = ParticipantId{7},
        .session_id = SessionId{1},
        .instrument_id = kInstrument,
        .side = Side::Bid,
        .order_type = OrderType::Limit,
        .time_in_force = TimeInForce::Gtc,
        .price_ticks = 100,
        .quantity_lots = 5,
    };
}

void expect_reject(const NewOrderRequest& request, RejectReason reason) {
    const auto result = validate_new_order(request, kInstrument);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), reason);
}

TEST(ValidateNewOrder, AcceptsValidLimit) {
    EXPECT_TRUE(validate_new_order(valid_limit(), kInstrument).has_value());
}

TEST(ValidateNewOrder, AcceptsMarketIoc) {
    auto request = valid_limit();
    request.order_type = OrderType::Market;
    request.time_in_force = TimeInForce::Ioc;
    EXPECT_TRUE(validate_new_order(request, kInstrument).has_value());
}

TEST(ValidateNewOrder, AcceptsNegativeLimitPrice) {
    auto request = valid_limit();
    request.price_ticks = -25;
    EXPECT_TRUE(validate_new_order(request, kInstrument).has_value());
}

TEST(ValidateNewOrder, RejectsWrongInstrument) {
    auto request = valid_limit();
    request.instrument_id = kInstrument + 1;
    expect_reject(request, RejectReason::WrongInstrument);
}

TEST(ValidateNewOrder, RejectsMissingIds) {
    auto request = valid_limit();
    request.client_order_id = ClientOrderId{};
    expect_reject(request, RejectReason::InvalidId);

    request = valid_limit();
    request.participant_id = ParticipantId{};
    expect_reject(request, RejectReason::InvalidId);

    request = valid_limit();
    request.session_id = SessionId{};
    expect_reject(request, RejectReason::InvalidId);
}

TEST(ValidateNewOrder, RejectsGarbageEnums) {
    auto request = valid_limit();
    request.side = static_cast<Side>(0);
    expect_reject(request, RejectReason::InvalidSide);

    request = valid_limit();
    request.order_type = static_cast<OrderType>(9);
    expect_reject(request, RejectReason::InvalidOrderType);

    request = valid_limit();
    request.time_in_force = static_cast<TimeInForce>(0);
    expect_reject(request, RejectReason::InvalidTimeInForce);
}

TEST(ValidateNewOrder, RejectsMarketGtc) {
    auto request = valid_limit();
    request.order_type = OrderType::Market;
    request.time_in_force = TimeInForce::Gtc;
    expect_reject(request, RejectReason::TimeInForceNotAllowed);
}

TEST(ValidateNewOrder, RejectsZeroAndNegativeQuantity) {
    auto request = valid_limit();
    request.quantity_lots = 0;
    expect_reject(request, RejectReason::NonPositiveQuantity);

    request.quantity_lots = -1;
    expect_reject(request, RejectReason::NonPositiveQuantity);
}

TEST(ValidateNewOrder, ReportsFirstFailingRule) {
    auto request = valid_limit();
    request.instrument_id = kInstrument + 1;
    request.quantity_lots = 0;
    expect_reject(request, RejectReason::WrongInstrument);
}

}  // namespace
