// @concept C-08 C-09
// draw_line.hpp —— S13.2 端口组件壳（由 tools/gen_components.py 生成，禁手改）
#ifndef TERMCHART_KIT_S13_2_DRAW_LINE_HPP
#define TERMCHART_KIT_S13_2_DRAW_LINE_HPP

#include "termchart/core/node_handle.hpp"

namespace termchart::kit::backend::adapter::ansi {

// 端口壳：不依赖 widget 层，只持 NodeHandle 并暴露注册名与概念标记。
class DrawLineComponent final {
public:
    explicit constexpr DrawLineComponent(::termchart::NodeHandle handle) noexcept : handle_(handle) {}  // 以节点句柄构造
    [[nodiscard]] constexpr ::termchart::NodeHandle handle() const noexcept { return handle_; }  // 节点句柄
    [[nodiscard]] static constexpr const char* registered_name() noexcept { return "draw_line"; }  // 稳定注册名
    [[nodiscard]] static constexpr const char* concept_tag() noexcept { return "C-08 C-09"; }  // 概念标记
    void reset_transient() noexcept {}  // 无瞬时状态

private:
    ::termchart::NodeHandle handle_;  // 只持句柄（纪律 6.41）
};

}  // namespace termchart::kit::backend::adapter::ansi

#endif  // TERMCHART_KIT_S13_2_DRAW_LINE_HPP
