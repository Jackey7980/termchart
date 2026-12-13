// focus.cpp —— 焦点链实现
#include "termchart/interaction/focus.hpp"

#include <cstddef>
#include <vector>

namespace termchart::interaction {

void FocusChain::set(NodeHandle id) noexcept { current_ = id; }

NodeHandle FocusChain::current() const noexcept { return current_; }

bool FocusChain::is_focused(NodeHandle id) const noexcept {
    return id.valid() && current_ == id;
}

void FocusChain::clear() noexcept { current_ = kNullNode; }

bool FocusChain::empty() const noexcept { return !current_.valid(); }

void FocusChain::next(const std::vector<NodeHandle>& order) noexcept {
    if (order.empty()) {
        return;
    }
    for (std::size_t i = 0; i < order.size(); ++i) {
        if (order[i] == current_) {
            current_ = order[(i + 1) % order.size()];
            return;
        }
    }
    current_ = order.front();
}

void FocusChain::prev(const std::vector<NodeHandle>& order) noexcept {
    if (order.empty()) {
        return;
    }
    for (std::size_t i = 0; i < order.size(); ++i) {
        if (order[i] == current_) {
            current_ = order[(i + order.size() - 1) % order.size()];
            return;
        }
    }
    current_ = order.back();
}

}  // namespace termchart::interaction
