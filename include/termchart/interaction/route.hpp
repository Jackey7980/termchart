// route.hpp —— 两阶段事件路由（捕获向下 → 目标 → 冒泡向上）
//
// Textual 的 message pump 有 capture/bubble 两趟；termchart 的 Dispatcher 是
// 单阶段"订阅顺序 + 消费即停"。本文件补一个不依赖 widget(L18) 的纯路由接口：
// interaction(L15) 只认识路径上的节点，Widget 在 L18 实现该接口。
// 路径由调用方给出（根 → 叶），本文件不负责控件树遍历。
#ifndef TERMCHART_INTERACTION_ROUTE_HPP
#define TERMCHART_INTERACTION_ROUTE_HPP

#include <cstddef>
#include <vector>

#include "termchart/export.hpp"
#include "termchart/interaction/event.hpp"

namespace termchart::interaction {

class RouteNode {
public:
    virtual ~RouteNode() = default;
    // 捕获趟（根→叶）：返回值 true 表示已消费，路由立即结束。
    virtual bool on_capture(const Event&) noexcept { return false; }
    // 目标处理：叶节点收到事件，返回 true 表示消费、停止冒泡。
    virtual bool on_event(const Event&) noexcept { return false; }
    // 冒泡趟（叶的父→根）：无法被捕获趟消费的事件才走这里。
    virtual void on_bubble(const Event&) noexcept {}
};

// path 顺序：根在前、目标在后。空路径返回 false。
[[nodiscard]] TERMCHART_API bool dispatch_two_phase(const std::vector<RouteNode*>& path,
                                                     const Event& event) noexcept;

}  // namespace termchart::interaction

#endif  // TERMCHART_INTERACTION_ROUTE_HPP
