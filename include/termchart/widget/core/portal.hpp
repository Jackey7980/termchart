// @concept C-01 —— 本文件落地：传送门标记（记录目标容器名）
// portal.hpp —— 传送门标记
//   调用：Portal::Portal()/target()（用目标名构造）；目标容器名。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_CORE_PORTAL_HPP
#define TERMCHART_WIDGET_CORE_PORTAL_HPP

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

// 传送门标记：目标容器名。
class Portal {
public:
    // 用目标名构造。
    explicit Portal(std::string target) : target_(std::move(target)) {}
    // 目标容器名。
    const std::string& target() const noexcept { return target_; }
private:
    std::string target_;
};

}  // namespace termchart::widget::core

#endif  // TERMCHART_WIDGET_CORE_PORTAL_HPP
