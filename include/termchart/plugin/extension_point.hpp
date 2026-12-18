// @concept C-07
// extension_point.hpp —— S14.1 端口组件壳（由 tools/gen_components.py 生成，禁手改）
#ifndef TERMCHART_KIT_S14_1_EXTENSION_POINT_HPP
#define TERMCHART_KIT_S14_1_EXTENSION_POINT_HPP

#include "termchart/core/node_handle.hpp"

namespace termchart::kit::plugin {

// 端口壳：不依赖 widget 层，只持 NodeHandle 并暴露注册名与概念标记。
class ExtensionPointComponent final {
public:
    explicit constexpr ExtensionPointComponent(::termchart::NodeHandle handle) noexcept : handle_(handle) {}  // 以节点句柄构造
    [[nodiscard]] constexpr ::termchart::NodeHandle handle() const noexcept { return handle_; }  // 节点句柄
    [[nodiscard]] static constexpr const char* registered_name() noexcept { return "extension_point"; }  // 稳定注册名
    [[nodiscard]] static constexpr const char* concept_tag() noexcept { return "C-07"; }  // 概念标记
    void reset_transient() noexcept {}  // 无瞬时状态

private:
    ::termchart::NodeHandle handle_;  // 只持句柄（纪律 6.41）
};

}  // namespace termchart::kit::plugin

#endif  // TERMCHART_KIT_S14_1_EXTENSION_POINT_HPP
