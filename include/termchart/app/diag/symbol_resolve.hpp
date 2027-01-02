// @concept C-12 —— 本文件落地：符号解析缓存（把地址缓存为符号名）
// symbol_resolve.hpp —— 符号解析缓存
//   调用：SymbolResolve::add()/resolve()（登记一个地址符号）；解析地址；未登记返回空串。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DIAG_SYMBOL_RESOLVE_HPP
#define TERMCHART_APP_DIAG_SYMBOL_RESOLVE_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::diag {

// 符号解析缓存：地址到符号名的映射。
class SymbolResolve {
public:
    // 登记一个地址符号。
    void add(std::uintptr_t addr, std::string symbol) { symbols_[addr] = std::move(symbol); }
    // 解析地址；未登记返回空串。
    std::string_view resolve(std::uintptr_t addr) const {
        auto it = symbols_.find(addr);
        return it == symbols_.end() ? std::string_view{} : std::string_view(it->second);
    }
private:
    std::unordered_map<std::uintptr_t, std::string> symbols_;
};

}  // namespace termchart::app::diag

#endif  // TERMCHART_APP_DIAG_SYMBOL_RESOLVE_HPP
