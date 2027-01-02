// @concept C-07 —— 本文件落地：签名校验（记录插件签名是否有效）
// signature.hpp —— 签名校验
//   调用：Signature::verify()/valid()（记录签名有效）；查询签名是否有效；未校验默认无效。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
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

namespace termchart::plugin {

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

}  // namespace termchart::plugin

#endif  // TERMCHART_PLUGIN_SIGNATURE_HPP
