// @concept C-02 —— 本文件落地：数据绑定（把路径映射到取值回调）
// data_binding.hpp —— 数据绑定
//   调用：DataBinding::bind()/get()（绑定一个路径）；读取路径值；未绑定返回空串。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_BINDING_DATA_BINDING_HPP
#define TERMCHART_WIDGET_BINDING_DATA_BINDING_HPP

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

// 数据绑定：路径到取值回调。
class DataBinding {
public:
    // 绑定一个路径。
    void bind(std::string_view path, std::function<std::string()> get) { bindings_[std::string(path)] = std::move(get); }
    // 读取路径值；未绑定返回空串。
    std::string get(std::string_view path) const {
        auto it = bindings_.find(std::string(path));
        return it == bindings_.end() || !it->second ? std::string{} : it->second();
    }
private:
    std::unordered_map<std::string, std::function<std::string()>> bindings_;
};

}  // namespace termchart::widget::binding

#endif  // TERMCHART_WIDGET_BINDING_DATA_BINDING_HPP
