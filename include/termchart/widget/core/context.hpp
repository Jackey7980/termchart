// @concept C-01 —— 本文件落地：上下文（按名字保存跨组件共享值）
// context.hpp —— 上下文
//   调用：Context::provide()/get()（设置一个共享值）；读取共享值；不存在返回空串。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_CORE_CONTEXT_HPP
#define TERMCHART_WIDGET_CORE_CONTEXT_HPP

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

// 上下文：名字到共享值的映射。
class Context {
public:
    // 设置一个共享值。
    void provide(std::string_view key, std::string value) { values_[std::string(key)] = std::move(value); }
    // 读取共享值；不存在返回空串。
    std::string_view get(std::string_view key) const {
        auto it = values_.find(std::string(key));
        return it == values_.end() ? std::string_view{} : std::string_view(it->second);
    }
private:
    std::unordered_map<std::string, std::string> values_;
};

}  // namespace termchart::widget::core

#endif  // TERMCHART_WIDGET_CORE_CONTEXT_HPP
