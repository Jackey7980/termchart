// @concept C-12 —— 本文件落地：翻译目录（按 msgid 保存译文）
// catalog.hpp —— 翻译目录
//   调用：Catalog::set()/get()/size()（设置一条译文）；查询译文；未命中返回 msgid 本身。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_I18N_CATALOG_HPP
#define TERMCHART_APP_I18N_CATALOG_HPP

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

// 翻译目录：msgid 到译文的映射。
class Catalog {
public:
    // 设置一条译文。
    void set(std::string_view id, std::string text) { entries_[std::string(id)] = std::move(text); }
    // 查询译文；未命中返回 msgid 本身。
    std::string_view get(std::string_view id) const {
        auto it = entries_.find(std::string(id));
        return it == entries_.end() ? id : std::string_view(it->second);
    }
    // 条目数。
    std::size_t size() const noexcept { return entries_.size(); }
private:
    std::unordered_map<std::string, std::string> entries_;
};

}  // namespace termchart::app::i18n

#endif  // TERMCHART_APP_I18N_CATALOG_HPP
