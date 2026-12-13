// focus_order.hpp —— Tab 顺序算法（header-only，纯数据，不遍历树）
//
// 为什么单独成头：这段算法同时属于三处（`screen` 的 Tab 键、`tree/data_table`
// 的 roving tabindex、门禁脚本的"连按 Tab 走一圈"），塞进哪一处都会让另两处
// include 一个不该依赖的头。这里只认 `TabStop` 值数组，谁收集谁负责。
//
// 顺序规则（与 HTML tabindex 一致，写死在这一处）：
//   1. `tabindex > 0` 的排最前，按 tabindex 升序；相同则保持传入的树序；
//   2. `tabindex == 0` 的按树序排在后面；
//   3. `tabindex < 0` **不进** Tab 顺序（仍可被鼠标/程序聚焦）；
//   4. 不可见、禁用、`focusable == false` 的节点直接剔除。
// 第 4 条是 S0 把 `focusable` 默认改成 false 之后的关键保险：即便某个容器
// 忘了声明，它也不会把 Tab 顺序撑爆——它压根进不来。
#ifndef TERMCHART_WIDGET_FOCUS_ORDER_HPP
#define TERMCHART_WIDGET_FOCUS_ORDER_HPP

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/core/node_handle.hpp"

namespace termchart::widget {

struct TabStop {
    NodeHandle handle{};
    std::int32_t tabindex = 0;  // 0 = 按树序；>0 = 前置且升序；<0 = 不参与
    bool focusable = false;
    bool visible = true;
    bool enabled = true;
};

// 能否进 Tab 顺序。单独暴露，便于门禁脚本直接断言"这个组件不该被 Tab 到"。
[[nodiscard]] constexpr bool participates_in_tab_order(const TabStop& s) noexcept {
    return s.focusable && s.visible && s.enabled && s.tabindex >= 0 && s.handle.valid();
}

// 排序。稳定性是契约的一部分：同 tabindex 的先后必须等于树序，
// 否则每次重排 Tab 顺序都会"偶尔跳一下"。
[[nodiscard]] inline std::vector<TabStop> order_tab_stops(const std::vector<TabStop>& stops) {
    std::vector<TabStop> ordered;
    ordered.reserve(stops.size());
    for (const TabStop& s : stops) {
        if (participates_in_tab_order(s)) {
            ordered.push_back(s);
        }
    }
    std::stable_sort(ordered.begin(), ordered.end(), [](const TabStop& a, const TabStop& b) {
        // tabindex 0 视作"按树序"，因此排在所有 tabindex > 0 之后。
        const bool a_positive = a.tabindex > 0;
        const bool b_positive = b.tabindex > 0;
        if (a_positive != b_positive) {
            return a_positive;
        }
        if (a_positive && a.tabindex != b.tabindex) {
            return a.tabindex < b.tabindex;
        }
        return false;  // 保持 tree order（stable_sort）
    });
    return ordered;
}

// 下一个/上一个可聚焦节点的下标（环形）。表为空返回 npos。
inline constexpr std::size_t kNoTabStop = static_cast<std::size_t>(-1);

[[nodiscard]] inline std::size_t next_tab_index(const std::vector<TabStop>& ordered,
                                               NodeHandle current) noexcept {
    if (ordered.empty()) {
        return kNoTabStop;
    }
    for (std::size_t i = 0; i < ordered.size(); ++i) {
        if (ordered[i].handle == current) {
            return (i + 1) % ordered.size();
        }
    }
    return 0;  // 当前不在表里（被删/被禁用）：落到首项，与"Tab 从无处开始"一致
}

[[nodiscard]] inline std::size_t prev_tab_index(const std::vector<TabStop>& ordered,
                                               NodeHandle current) noexcept {
    if (ordered.empty()) {
        return kNoTabStop;
    }
    for (std::size_t i = 0; i < ordered.size(); ++i) {
        if (ordered[i].handle == current) {
            return (i + ordered.size() - 1) % ordered.size();
        }
    }
    return ordered.size() - 1;
}

[[nodiscard]] inline NodeHandle next_tab_stop(const std::vector<TabStop>& ordered,
                                             NodeHandle current) noexcept {
    const std::size_t i = next_tab_index(ordered, current);
    return i == kNoTabStop ? kNullNode : ordered[i].handle;
}

[[nodiscard]] inline NodeHandle prev_tab_stop(const std::vector<TabStop>& ordered,
                                             NodeHandle current) noexcept {
    const std::size_t i = prev_tab_index(ordered, current);
    return i == kNoTabStop ? kNullNode : ordered[i].handle;
}

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_FOCUS_ORDER_HPP
