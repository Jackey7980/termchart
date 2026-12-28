// @concept C-09
// layout_cache.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：layout_cache 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_LAYOUT_CORE_LAYOUT_CACHE_HPP
#define TERMCHART_LAYOUT_CORE_LAYOUT_CACHE_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::layout::core {

// layout_cache：低层语义组件，注册名 layout_cache，tier A，角色 Generic。
class LayoutCacheComponent final
    : public ::termchart::core::ComponentIdentity<LayoutCacheComponent>,
      public ::termchart::core::NodeHandleHolder<LayoutCacheComponent> {
public:
    static constexpr const char* kName = "layout_cache";
    static constexpr const char* kConcept = "C-09";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr LayoutCacheComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<LayoutCacheComponent>(h) {}
};

}  // namespace termchart::kit::layout::core

#endif  // TERMCHART_LAYOUT_CORE_LAYOUT_CACHE_HPP
