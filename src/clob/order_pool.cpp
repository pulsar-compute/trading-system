#include "exchange/clob/order_pool.hpp"

#include "exchange/clob/order_node.hpp"

#include <cstddef>
#include <functional>

namespace Exchange::CLOB {

OrderPool::OrderPool(std::size_t capacity) : slots_(capacity) {
    // Chain every slot into the free list, first slot at the head.
    for (std::size_t i = 0; i + 1 < slots_.size(); ++i) {
        slots_[i].next = &slots_[i + 1];
    }
    free_head_ = slots_.empty() ? nullptr : slots_.data();
}

OrderNode* OrderPool::acquire(const OrderInit& init) noexcept {
    if (free_head_ == nullptr) {
        return nullptr;
    }
    OrderNode* node = free_head_;
    free_head_ = node->next;
    node->init(init);  // also clears the free-list link
    ++in_use_;
    return node;
}

void OrderPool::release(OrderNode* node) noexcept {
    *node = OrderNode{};
    node->next = free_head_;
    free_head_ = node;
    --in_use_;
}

bool OrderPool::owns(const OrderNode* node) const noexcept {
    if (slots_.empty()) {
        return false;
    }
    // std::less gives a total order over unrelated pointers, unlike raw <.
    const std::less<> before;
    const OrderNode* first = &slots_.front();
    const OrderNode* last = &slots_.back();
    return !before(node, first) && !before(last, node);
}

}  // namespace Exchange::CLOB
