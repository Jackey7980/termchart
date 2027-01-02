// @concept C-01 —— 本文件落地：挂载状态（记录组件是否已挂载）
// mount.hpp.hpp —— 挂载状态
// 本文件：记录组件是否已挂载。
#ifndef TERMCHART_WIDGET_CORE_MOUNT_HPP
#define TERMCHART_WIDGET_CORE_MOUNT_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::widget::core {

// 挂载状态：组件是否已挂载到树。
class Mount {
public:
    // 标记已挂载。
    void attach() noexcept { mounted_ = true; }
    // 标记已卸载。
    void detach() noexcept { mounted_ = false; }
    // 是否已挂载。
    bool mounted() const noexcept { return mounted_; }
private:
    bool mounted_ = false;
};

}  // namespace termchart::widget::core

#endif  // TERMCHART_WIDGET_CORE_MOUNT_HPP
