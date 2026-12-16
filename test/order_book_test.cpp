#undef NDEBUG  // keep assert() on in release builds
#include "order_book.hpp"

#include <cassert>
#include <type_traits>

using namespace Exchange;
using namespace Exchange::CLOB;

// Different kinds of values can't be mixed up.
static_assert(!std::is_convertible_v<Quantity, Price>);
static_assert(!std::is_convertible_v<ClientOrderId, OrderId>);
static_assert(!std::is_convertible_v<int, Price>);
static_assert(sizeof(Price) == sizeof(std::int64_t));

void test_best_price() {
    OrderBook book;

    // An empty side has no best price.
    assert(book.best(Side::BID) == book.bids.end());
    assert(book.best(Side::ASK) == book.asks.end());

    // Best bid is the highest price; best ask is the lowest.
    for (int price : {99, 100, 98}) book.book_side(Side::BID)[Price{price}];
    for (int price : {102, 101, 103}) book.book_side(Side::ASK)[Price{price}];
    assert(book.best(Side::BID)->first == Price{100});
    assert(book.best(Side::ASK)->first == Price{101});

    // The two sides are separate.
    assert(book.bids.size() == 3);
    assert(book.asks.size() == 3);
}

void test_order_is_stored_by_id() {
    OrderBook book;
    const OrderId id{5001};
    book.orders.try_emplace(id, id, ClientOrderId{7}, ParticipantId{1}, SessionId{2},
                            Side::ASK, TimeInForce::GTC, Price{101}, Quantity{5},
                            Quantity{10}, Seq{1});

    const Order& order = book.orders.at(id);
    assert(order.id == id);
    assert(order.price == Price{101});
    assert(order.total_qty() == Quantity{15});
    assert(order.level == nullptr && order.prev == nullptr && order.next == nullptr);
}

void test_quantity_arithmetic() {
    Quantity qty{5};
    qty -= Quantity{10};
    assert(qty < Quantity{0});  // goes negative instead of wrapping
    qty += Quantity{6};
    assert(qty == Quantity{1});
}

int main() {
    test_best_price();
    test_order_is_stored_by_id();
    test_quantity_arithmetic();
}
