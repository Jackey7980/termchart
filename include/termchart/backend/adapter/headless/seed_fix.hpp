// @concept C-08
// seed_fix.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：seed_fix 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_ADAPTER_HEADLESS_SEED_FIX_HPP
#define TERMCHART_BACKEND_ADAPTER_HEADLESS_SEED_FIX_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::adapter::headless {

// seed_fix：低层语义组件，注册名 seed_fix，tier A，角色 Generic。
class SeedFixComponent final
    : public ::termchart::core::ComponentIdentity<SeedFixComponent>,
      public ::termchart::core::NodeHandleHolder<SeedFixComponent> {
public:
    static constexpr const char* kName = "seed_fix";
    static constexpr const char* kConcept = "C-08";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr SeedFixComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<SeedFixComponent>(h) {}
};

}  // namespace termchart::kit::backend::adapter::headless

#endif  // TERMCHART_BACKEND_ADAPTER_HEADLESS_SEED_FIX_HPP
