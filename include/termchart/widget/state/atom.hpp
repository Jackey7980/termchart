// @concept C-02 —— 本文件落地：原子状态（保存单一值）
// atom.hpp.hpp —— 原子状态
// 本文件：保存单一值。
#ifndef TERMCHART_WIDGET_STATE_ATOM_HPP
#define TERMCHART_WIDGET_STATE_ATOM_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::widget::state {

// 原子状态：单一值容器。
class Atom {
public:
    // 用初值构造。
    explicit Atom(std::string value) : value_(std::move(value)) {}
    // 设置值。
    void set(std::string value) { value_ = std::move(value); }
    // 读取值。
    std::string_view value() const noexcept { return value_; }
private:
    std::string value_;
};

}  // namespace termchart::widget::state

#endif  // TERMCHART_WIDGET_STATE_ATOM_HPP
