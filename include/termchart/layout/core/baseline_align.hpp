// @concept C-09
// baseline_align.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：baseline_align 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_LAYOUT_CORE_BASELINE_ALIGN_HPP
#define TERMCHART_LAYOUT_CORE_BASELINE_ALIGN_HPP

#include <algorithm>
#include <cstddef>
#include <functional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include <cstdint>
#include <string_view>

#include "termchart/core/node_handle.hpp"

namespace termchart::kit::layout::core {

// baseline_align：低层语义组件，注册名 baseline_align，tier A，角色 Generic。
class BaselineAlignComponent final {
public:
    // 用节点句柄构造。
    explicit constexpr BaselineAlignComponent(::termchart::NodeHandle handle) noexcept : handle_(handle) {}
    // 节点句柄。
    [[nodiscard]] constexpr ::termchart::NodeHandle handle() const noexcept { return handle_; }
    // 稳定注册名。
    [[nodiscard]] static constexpr const char* registered_name() noexcept { return "baseline_align"; }
    // 概念标记。
    [[nodiscard]] static constexpr const char* concept_tag() noexcept { return "C-09"; }
    // 契约档位。
    [[nodiscard]] static constexpr char tier() noexcept { return 'A'; }
    // 语义角色名。
    [[nodiscard]] static constexpr const char* role() noexcept { return "Generic"; }
    // 复位瞬态（低层组件无跨帧可变状态）。
    void reset_transient() noexcept {}

private:
    ::termchart::NodeHandle handle_;
};

}  // namespace termchart::kit::layout::core

#endif  // TERMCHART_LAYOUT_CORE_BASELINE_ALIGN_HPP
