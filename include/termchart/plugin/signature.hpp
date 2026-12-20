// @concept C-07
// signature.hpp.hpp —— 签名校验
// 手工填实：记录插件签名是否有效。
#ifndef TERMCHART_PLUGIN_SIGNATURE_HPP
#define TERMCHART_PLUGIN_SIGNATURE_HPP

#include <algorithm>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>

namespace termchart::kit::plugin {

// 签名校验：按插件名记录签名状态。
class Signature {
public:
    // 记录签名有效。
    void verify(std::string_view name, bool valid) { signatures_[std::string(name)] = valid; }
    // 查询签名是否有效；未校验默认无效。
    bool valid(std::string_view name) const {
        auto it = signatures_.find(std::string(name));
        return it != signatures_.end() && it->second;
    }
private:
    std::unordered_map<std::string, bool> signatures_;
};

}  // namespace termchart::kit::plugin

#endif  // TERMCHART_PLUGIN_SIGNATURE_HPP
