// @concept C-08
// file_dialog.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：file_dialog 端口/基建组件，持句柄与语义契约，零 widget 依赖。
#ifndef TERMCHART_BACKEND_HOST_FILE_DIALOG_HPP
#define TERMCHART_BACKEND_HOST_FILE_DIALOG_HPP

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle_holder.hpp"

namespace termchart::kit::backend::host {

// file_dialog：低层语义组件，注册名 file_dialog，tier A，角色 Generic。
class FileDialogComponent final
    : public ::termchart::core::ComponentIdentity<FileDialogComponent>,
      public ::termchart::core::NodeHandleHolder<FileDialogComponent> {
public:
    static constexpr const char* kName = "file_dialog";
    static constexpr const char* kConcept = "C-08";
    static constexpr char kTier = 'A';
    static constexpr const char* kRole = "Generic";
    // 构造：绑定 64 位代际句柄（身份由类常量给出，句柄由 NodeHandleHolder 持有）。
    explicit constexpr FileDialogComponent(::termchart::NodeHandle h) noexcept
        : ::termchart::core::NodeHandleHolder<FileDialogComponent>(h) {}
};

}  // namespace termchart::kit::backend::host

#endif  // TERMCHART_BACKEND_HOST_FILE_DIALOG_HPP
