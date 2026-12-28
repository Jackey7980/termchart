// @concept C-08
// secure_storage.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：secure_storage 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_WEB_SECURE_STORAGE_HPP
#define TERMCHART_BACKEND_WEB_SECURE_STORAGE_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::web {

// secure_storage：低层语义组件，注册名 secure_storage，tier A，角色 Generic。
class SecureStorageComponent final
    : public ::termchart::core::ComponentIdentity<SecureStorageComponent>,
      public ::termchart::core::NodeHandleHolder<SecureStorageComponent> {
public:
    static constexpr const char* kName = "secure_storage";
    static constexpr const char* kConcept = "C-08";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr SecureStorageComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<SecureStorageComponent>(h) {}
};

}  // namespace termchart::kit::backend::web

#endif  // TERMCHART_BACKEND_WEB_SECURE_STORAGE_HPP
