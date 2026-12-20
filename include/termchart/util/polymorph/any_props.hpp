// @concept C-07
// any_props.hpp.hpp —— 任意属性表
// 手工填实：按名字保存任意属性标记。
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

namespace termchart::kit::util::polymorph {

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

}  // namespace termchart::kit::util::polymorph

#endif  // TERMCHART_UTIL_POLYMORPH_ANY_PROPS_HPP
