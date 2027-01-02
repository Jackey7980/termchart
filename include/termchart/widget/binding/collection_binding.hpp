// @concept C-02 —— 本文件落地：集合绑定（保存有序值集合）
// collection_binding.hpp —— 集合绑定
//   调用：CollectionBinding::set()/at()/size()（设置一个集合）；第 i 个值；越界返回空串。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_BINDING_COLLECTION_BINDING_HPP
#define TERMCHART_WIDGET_BINDING_COLLECTION_BINDING_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::widget::binding {

// 集合绑定：有序值列表。
class CollectionBinding {
public:
    // 设置一个集合。
    void set(std::vector<std::string> values) { values_ = std::move(values); }
    // 第 i 个值；越界返回空串。
    std::string_view at(std::size_t i) const { return i < values_.size() ? std::string_view(values_[i]) : std::string_view{}; }
    // 集合大小。
    std::size_t size() const noexcept { return values_.size(); }
private:
    std::vector<std::string> values_;
};

}  // namespace termchart::widget::binding

#endif  // TERMCHART_WIDGET_BINDING_COLLECTION_BINDING_HPP
