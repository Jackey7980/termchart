// @concept C-12 —— 本文件落地：地标标记（保存地标角色名）
// landmark.hpp —— 地标标记
//   调用：Landmark::Landmark()/role()（用角色名构造）；角色名。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_A11Y_LANDMARK_HPP
#define TERMCHART_WIDGET_A11Y_LANDMARK_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::widget::a11y {

// 地标标记：角色名。
class Landmark {
public:
    // 用角色名构造。
    explicit Landmark(std::string role) : role_(std::move(role)) {}
    // 角色名。
    const std::string& role() const noexcept { return role_; }
private:
    std::string role_;
};

}  // namespace termchart::widget::a11y

#endif  // TERMCHART_WIDGET_A11Y_LANDMARK_HPP
