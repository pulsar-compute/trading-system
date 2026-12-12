#pragma once

#include "exchange/clob/order_node.hpp"

#include <cstddef>
#include <vector>

namespace Exchange::CLOB {

/// A fixed-size pool of OrderNode slots (CLOB spec, "Memory pool").
///
/// All slots are allocated once, in the constructor, so adding and removing
/// orders never touches the heap and node addresses never change. Free slots
/// form a singly linked list through OrderNode::next.
///
/// The pool owns the storage, so it can be neither copied nor moved: either
/// would invalidate every OrderNode pointer handed out.
class OrderPool {
public:
    /// Allocates `capacity` slots up front.
    explicit OrderPool(std::size_t capacity);

    OrderPool(const OrderPool&) = delete;
    OrderPool& operator=(const OrderPool&) = delete;
    OrderPool(OrderPool&&) = delete;
    OrderPool& operator=(OrderPool&&) = delete;
    ~OrderPool() = default;

    /// Takes a free slot and initialises it from `init`, or returns nullptr
    /// if every slot is in use. The engine rejects with BookFull then. O(1).
    [[nodiscard]] OrderNode* acquire(const OrderInit& init) noexcept;

    /// Returns a slot to the pool. O(1).
    /// Precondition: `node` came from this pool, is in use, and is unlinked.
    void release(OrderNode* node) noexcept;

    /// True if `node` points at one of this pool's slots.
    [[nodiscard]] bool owns(const OrderNode* node) const noexcept;

    [[nodiscard]] std::size_t capacity() const noexcept { return slots_.size(); }
    [[nodiscard]] std::size_t in_use() const noexcept { return in_use_; }
    [[nodiscard]] std::size_t available() const noexcept { return slots_.size() - in_use_; }

private:
    std::vector<OrderNode> slots_;
    OrderNode* free_head_{nullptr};
    std::size_t in_use_{0};
};

}  // namespace Exchange::CLOB
