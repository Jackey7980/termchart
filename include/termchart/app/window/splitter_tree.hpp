// @concept C-03
// splitter_tree.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：splitter_tree 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_APP_WINDOW_SPLITTER_TREE_HPP
#define TERMCHART_APP_WINDOW_SPLITTER_TREE_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::app::window {

// splitter_tree：低层语义组件，注册名 splitter_tree，tier A，角色 Group。
class SplitterTreeComponent final
    : public ::termchart::core::ComponentIdentity<SplitterTreeComponent>,
      public ::termchart::core::NodeHandleHolder<SplitterTreeComponent> {
public:
    static constexpr const char* kName = "splitter_tree";
    static constexpr const char* kConcept = "C-03";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Group";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr SplitterTreeComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<SplitterTreeComponent>(h) {}
};

}  // namespace termchart::kit::app::window

#endif  // TERMCHART_APP_WINDOW_SPLITTER_TREE_HPP
