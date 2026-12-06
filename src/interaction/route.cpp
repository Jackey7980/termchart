#include "termchart/interaction/route.hpp"

namespace termchart::interaction {

bool dispatch_two_phase(const std::vector<RouteNode*>& path, const Event& event) noexcept {
    if (path.empty()) {
        return false;
    }
    for (RouteNode* node : path) {
        if (node && node->on_capture(event)) {
            return true;
        }
    }
    RouteNode* target = path.back();
    const bool consumed = target && target->on_event(event);
    // 目标消费只终止"继续分发"，不吞掉冒泡趟（与 Textual 的 stop propagation 区分）。
    for (std::size_t i = path.size() - 1; i-- > 0;) {
        if (path[i]) {
            path[i]->on_bubble(event);
        }
    }
    return consumed;
}

}  // namespace termchart::interaction
