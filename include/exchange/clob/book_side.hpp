#pragma once

#include "exchange/clob/order_node.hpp"
#include "exchange/clob/price_level.hpp"
#include "exchange/types.hpp"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <map>
#include <type_traits>

namespace Exchange::CLOB {

/// One side of the book (CLOB spec, "Book Side"): the occupied price levels
/// in priority order, each holding its FIFO queue.
///
/// The side is a template parameter so the map's ordering is fixed at
/// compile time: bids sort high to low, asks low to high. Either way,
/// begin() is the best price.
///
/// One std::map replaces three structures from the spec: the AVL tree (map
/// is a balanced tree), the price -> level hash map (map::find is
/// O(log P)), and the cached best pointer (map::begin is O(1)).
template <Side S>
class BookSide {
    static_assert(S == Side::Bid || S == Side::Ask);

public:
    /// Best price first.
    using Compare = std::conditional_t<S == Side::Bid, std::greater<Price>, std::less<Price>>;
    using LevelMap = std::map<Price, PriceLevel, Compare>;
    using ConstIterator = typename LevelMap::const_iterator;

    static constexpr Side kSide = S;

    /// The best level (highest bid / lowest ask), or nullptr if empty. O(1).
    [[nodiscard]] PriceLevel* best() noexcept {
        return levels_.empty() ? nullptr : &levels_.begin()->second;
    }
    [[nodiscard]] const PriceLevel* best() const noexcept {
        return levels_.empty() ? nullptr : &levels_.begin()->second;
    }

    /// The level at `price`, or nullptr if no orders rest there. O(log P).
    [[nodiscard]] PriceLevel* find(Price price) noexcept {
        auto it = levels_.find(price);
        return it == levels_.end() ? nullptr : &it->second;
    }

    /// Appends an unlinked order at the tail of its price level, creating the
    /// level if needed. O(log P) to find or create the level, O(1) to append.
    /// Precondition: order->side == S and order->validate().
    void add(OrderNode* order) {
        auto [it, inserted] = levels_.try_emplace(order->price_ticks, S, order->price_ticks);
        it->second.push_back(order);
    }

    /// Unlinks a resting order and erases its level if that empties it.
    /// O(1), plus O(log P) when the level is erased.
    /// Precondition: the order is linked into a level of this side.
    void remove(OrderNode* order) noexcept {
        PriceLevel* level = order->level;
        level->erase(order);
        erase_if_empty(*level);
    }

    /// Erases `level` from the map if it holds no orders. The matching engine
    /// calls this after a fill reduces the head order to zero and erases it.
    void erase_if_empty(const PriceLevel& level) noexcept {
        if (level.empty()) {
            levels_.erase(level.price_ticks);
        }
    }

    [[nodiscard]] bool empty() const noexcept { return levels_.empty(); }
    /// The number of occupied price levels (P).
    [[nodiscard]] std::size_t level_count() const noexcept { return levels_.size(); }

    /// Levels in priority order, best first. Used for depth snapshots (MBP)
    /// and the FOK pre-check.
    [[nodiscard]] ConstIterator begin() const noexcept { return levels_.begin(); }
    [[nodiscard]] ConstIterator end() const noexcept { return levels_.end(); }

    /// Every level is non-empty, on this side, keyed by its own price, and
    /// internally consistent.
    [[nodiscard]] bool validate() const noexcept {
        return std::ranges::all_of(levels_, [](const auto& entry) {
            const auto& [price, level] = entry;
            return !level.empty() && level.side == S && level.price_ticks == price &&
                   level.validate();
        });
    }

private:
    LevelMap levels_;
};

using BidSide = BookSide<Side::Bid>;
using AskSide = BookSide<Side::Ask>;

}  // namespace Exchange::CLOB
