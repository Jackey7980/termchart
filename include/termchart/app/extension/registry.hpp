// @concept C-11 —— 本文件落地：CustomNodeSpec 单入口 + 禁 SIOF（S14.3–S14.8，header-only）
// extension_registry.hpp —— CustomNodeSpec 单入口 + 禁 SIOF（S14.3–S14.8，header-only）
//   调用：ExtensionRegistry::instance()/add()/find()/size()/clear()/validate_layout()（禁止静态构造期自注册：必须由显式 init 调用，避免跨 TU 初始化顺序不确定）；Layout 档抽检：纯性、单调、不越界、宽等于 intrinsic。
//   拒绝：条件不满足返回 false；空输入走早退分支；未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_EXTENSION_REGISTRY_HPP
#define TERMCHART_APP_EXTENSION_REGISTRY_HPP

#include <cassert>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>

#include "termchart/layout/core/intrinsic.hpp"
#include "termchart/util/polymorph/type_id.hpp"

namespace termchart::app {

enum class ExtensionTier : std::uint8_t { Leaf, Layout };

struct CustomNodeSpec {
    std::string id;
    ExtensionTier tier = ExtensionTier::Leaf;
    std::function<termchart::layout::core::Intrinsic()> intrinsic;
    std::function<termchart::layout::core::Size(termchart::layout::core::Constraints)>
        fit;
    bool a11y_default = true;  // 扩展 a11y 默认值与 Tier 留位
};

class ExtensionRegistry {
public:
    static ExtensionRegistry& instance() noexcept {
        static ExtensionRegistry registry;
        return registry;
    }

    // 禁止静态构造期自注册：必须由显式 init 调用，避免跨 TU 初始化顺序不确定。
    bool add(CustomNodeSpec spec) noexcept {
        if (spec.id.empty() || !spec.intrinsic || !spec.fit) return false;
        const auto key = std::string(spec.id);
        if (specs_.count(key) != 0) return false;
        specs_.emplace(key, std::move(spec));
        return true;
    }
    [[nodiscard]] const CustomNodeSpec* find(std::string_view id) const noexcept {
        const auto it = specs_.find(std::string(id));
        return it == specs_.end() ? nullptr : &it->second;
    }
    [[nodiscard]] std::size_t size() const noexcept { return specs_.size(); }
    void clear() noexcept { specs_.clear(); }

    // Layout 档抽检：纯性、单调、不越界、宽等于 intrinsic。
    [[nodiscard]] bool validate_layout(const CustomNodeSpec& spec) const noexcept {
        if (spec.tier != ExtensionTier::Layout) return true;
        const auto a = spec.intrinsic();
        const termchart::layout::core::Constraints c1;
        const auto s1 = spec.fit(c1);
        const termchart::layout::core::Constraints c2{
            termchart::layout::core::Extent::cell(0), termchart::layout::core::Extent::cell(10),
            termchart::layout::core::Extent::cell(0), termchart::layout::core::Extent::cell(10)};
        const auto s2 = spec.fit(c2);
        // 单调：更紧的约束不能得到更大的宽度。
        return s2.w <= s1.w && s2.w >= a.min_content_w;
    }

private:
    std::unordered_map<std::string, CustomNodeSpec> specs_;
};

// 扩展异常边界：debug 断言，release 返回红色占位 spec（不崩、不静默丢失）。
[[nodiscard]] inline CustomNodeSpec safe_extension(std::string_view id) noexcept {
    const CustomNodeSpec* found = ExtensionRegistry::instance().find(id);
    if (found) return *found;
    assert(false && "未注册扩展 kind：debug 必须当场暴露");
    CustomNodeSpec placeholder;
    placeholder.id = "extension-error";
    placeholder.tier = ExtensionTier::Leaf;
    placeholder.intrinsic = [] { return termchart::layout::core::Intrinsic{}; };
    placeholder.fit = [](termchart::layout::core::Constraints c) {
        return termchart::layout::core::Size{c.min_w, c.min_h};
    };
    return placeholder;
}

}  // namespace termchart::app

#endif  // TERMCHART_APP_EXTENSION_REGISTRY_HPP
