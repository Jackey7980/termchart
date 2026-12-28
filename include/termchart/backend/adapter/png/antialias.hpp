// @concept C-08 C-11
// antialias.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：antialias 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_ADAPTER_PNG_ANTIALIAS_HPP
#define TERMCHART_BACKEND_ADAPTER_PNG_ANTIALIAS_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::adapter::png {

// antialias：低层语义组件，注册名 antialias，tier A，角色 Generic。
class AntialiasComponent final
    : public ::termchart::core::ComponentIdentity<AntialiasComponent>,
      public ::termchart::core::NodeHandleHolder<AntialiasComponent> {
public:
    static constexpr const char* kName = "antialias";
    static constexpr const char* kConcept = "C-08 C-11";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr AntialiasComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<AntialiasComponent>(h) {}
};

}  // namespace termchart::kit::backend::adapter::png

#endif  // TERMCHART_BACKEND_ADAPTER_PNG_ANTIALIAS_HPP
