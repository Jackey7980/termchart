// @concept C-12 —— 本文件落地：语言回退链（按优先级生成语言回退序列）
// fallback_chain.hpp —— 语言回退链
//   调用：FallbackChain::build()（生成回退序列：zh-CN -> zh-CN, zh, en）。
//   拒绝：未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_I18N_FALLBACK_CHAIN_HPP
#define TERMCHART_APP_I18N_FALLBACK_CHAIN_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::i18n {

// 语言回退链：从具体语言回退到基础语言与默认。
class FallbackChain {
public:
    // 生成回退序列：zh-CN -> zh-CN, zh, en。
    static std::vector<std::string> build(std::string_view locale) {
        std::vector<std::string> out{std::string(locale)};
        auto dash = locale.find('-');
        if (dash != std::string_view::npos) out.emplace_back(locale.substr(0, dash));
        out.emplace_back("en");
        return out;
    }
};

}  // namespace termchart::app::i18n

#endif  // TERMCHART_APP_I18N_FALLBACK_CHAIN_HPP
