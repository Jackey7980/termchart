// @concept C-07 —— 本文件落地：任意属性表（按名字保存任意属性标记）
// any_props.hpp —— 任意属性表
//   调用：AnyProps::set()/has()/erase()/size()（登记一个属性）；是否存在。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_UTIL_POLYMORPH_ANY_PROPS_HPP
#define TERMCHART_UTIL_POLYMORPH_ANY_PROPS_HPP

#include <algorithm>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>

namespace termchart::util::polymorph {

// 任意属性表：名字到存在标记。
class AnyProps {
public:
    // 登记一个属性。
    void set(std::string_view name) { props_[std::string(name)] = true; }
    // 是否存在。
    bool has(std::string_view name) const { return props_.count(std::string(name)) != 0; }
    // 移除一个属性。
    void erase(std::string_view name) { props_.erase(std::string(name)); }
    // 属性数。
    std::size_t size() const noexcept { return props_.size(); }
private:
    std::unordered_map<std::string, bool> props_;
};

}  // namespace termchart::util::polymorph

#endif  // TERMCHART_UTIL_POLYMORPH_ANY_PROPS_HPP
