// @concept C-01 —— 本文件落地：属性表（按名字保存组件属性）
// props.hpp —— 属性表
//   调用：Props::set()/get()/size()（设置一个属性）；读取属性；不存在返回空串。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_CORE_PROPS_HPP
#define TERMCHART_WIDGET_CORE_PROPS_HPP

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

// 属性表：名字到文本的映射。
class Props {
public:
    // 设置一个属性。
    void set(std::string_view key, std::string value) { props_[std::string(key)] = std::move(value); }
    // 读取属性；不存在返回空串。
    std::string_view get(std::string_view key) const {
        auto it = props_.find(std::string(key));
        return it == props_.end() ? std::string_view{} : std::string_view(it->second);
    }
    // 属性数。
    std::size_t size() const noexcept { return props_.size(); }
private:
    std::unordered_map<std::string, std::string> props_;
};

}  // namespace termchart::widget::core

#endif  // TERMCHART_WIDGET_CORE_PROPS_HPP
