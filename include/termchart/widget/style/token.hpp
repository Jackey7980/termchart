// @concept C-06 —— 本文件落地：Palette / Metrics / ext 三张表与三档落点（规格 1.11.2 / 1.11.5 / 1.11.6，header-only）
// token.hpp —— Palette / Metrics / ext 三张表与三档落点（规格 1.11.2 / 1.11.5 / 1.11.6，header-only）
//   调用：Palette::get()/set()/find()/get_or()/size()/snapshot()。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_STYLE_TOKEN_HPP
#define TERMCHART_WIDGET_STYLE_TOKEN_HPP

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <variant>

#include "termchart/color/rgba.hpp"
#include "termchart/core/rgb.hpp"
#include "termchart/widget/style_registry.hpp"

namespace termchart::widget::style {

struct Palette {
    color::Rgba fg{200, 200, 200};
    color::Rgba bg{16, 16, 16};
    color::Rgba muted{110, 110, 110};
    color::Rgba accent{80, 160, 255};
    color::Rgba accent_fg{16, 16, 16};
    color::Rgba danger{230, 80, 80};
    color::Rgba warning{230, 180, 60};
    color::Rgba success{80, 200, 120};
    color::Rgba info{100, 180, 220};
    color::Rgba selection_bg{60, 80, 110};
    color::Rgba focus_ring{255, 255, 255};

    [[nodiscard]] bool operator==(const Palette&) const noexcept = default;
    [[nodiscard]] const color::Rgba& get(std::string_view name) const noexcept {
        if (name == "fg") return fg;
        if (name == "bg") return bg;
        if (name == "muted") return muted;
        if (name == "accent") return accent;
        if (name == "accent-fg") return accent_fg;
        if (name == "danger") return danger;
        if (name == "warning") return warning;
        if (name == "success") return success;
        if (name == "info") return info;
        if (name == "selection-bg") return selection_bg;
        return focus_ring;
    }
};

// 影响布局的度量与颜色分开：前者编译器就拦住"把颜色塞进 Metrics"。
struct Metrics {
    std::int32_t font_size = 12;
    std::int32_t line_height = 1;
    std::int32_t pad_x = 1;
    std::int32_t pad_y = 1;
    std::int32_t border_width = 0;
    std::int32_t icon_size = 1;
    [[nodiscard]] bool operator==(const Metrics&) const noexcept = default;
};

struct ExtValue {
    using Value = std::variant<color::Rgba, std::int64_t, std::string_view>;
    Value value = std::int64_t{0};
    [[nodiscard]] bool operator==(const ExtValue&) const noexcept = default;
};

// 扩展表：键名随便写，查不到给默认值，类型不符也给默认值 + note，不抛不崩。
class ExtMap {
public:
    void set(std::string_view key, ExtValue value) { values_[std::string(key)] = value; }
    [[nodiscard]] std::optional<ExtValue> find(std::string_view key) const noexcept {
        const auto it = values_.find(std::string(key));
        return it == values_.end() ? std::nullopt : std::optional<ExtValue>(it->second);
    }
    template <class T>
    [[nodiscard]] T get_or(std::string_view key, T fallback, bool& type_mismatch) const noexcept {
        type_mismatch = false;
        const auto found = find(key);
        if (!found || !std::holds_alternative<T>(found->value)) {
            type_mismatch = found.has_value();
            return fallback;
        }
        return std::get<T>(found->value);
    }
    [[nodiscard]] std::size_t size() const noexcept { return values_.size(); }
    [[nodiscard]] const std::unordered_map<std::string, ExtValue>& snapshot() const noexcept {
        return values_;
    }

private:
    std::unordered_map<std::string, ExtValue> values_;
};

// 三档落点：没有"可忽略"这一档——忽略之后语义还在不在才是判据。
enum class FallbackTier : std::uint8_t {
    Direct,              // 端直接支持该 token
    Adapt,               // 端不支持但能换表达：终端用粗体 / 反显保住层级
    StructuralFallback,  // 语义必须保留，换结构表达（baseline 两端不同构）
};

[[nodiscard]] constexpr FallbackTier fallback_tier(std::string_view token) noexcept {
    // 字重在不支持字号的终端上用粗体，焦点环用反显——不是忽略。
    if (token == "font-size" || token == "focus-ring" || token == "accent") {
        return FallbackTier::Adapt;
    }
    if (token == "baseline") {
        return FallbackTier::StructuralFallback;
    }
    return FallbackTier::Direct;
}

// density 是乘数，不是档位：终端不承诺三档视觉，只承诺间距按比例。
enum class Density : std::uint8_t { Compact, Normal, Comfortable };
[[nodiscard]] constexpr std::int32_t density_scale(Density d) noexcept {
    switch (d) {
        case Density::Compact: return 0;
        case Density::Normal: return 1;
        case Density::Comfortable: return 2;
    }
    return 1;
}

// alpha 合成的三条边界之一：库内压平用 color::blend（唯一真源），不新增第二套混合。
[[nodiscard]] constexpr termchart::Rgb flatten(const color::Rgba& src, termchart::Rgb background) noexcept {
    return color::blend(src, background);
}

// 相对亮度：对比度审计只用它，避免各处各算一套。
[[nodiscard]] constexpr double luminance(termchart::Rgb c) noexcept {
    const auto channel = [](std::uint8_t v) noexcept {
        const double s = static_cast<double>(v) / 255.0;
        return s <= 0.03928 ? s / 12.92 : ((s + 0.055) / 1.055) * ((s + 0.055) / 1.055);
    };
    return 0.2126 * channel(c.r) + 0.7152 * channel(c.g) + 0.0722 * channel(c.b);
}
[[nodiscard]] constexpr double contrast_ratio(termchart::Rgb a, termchart::Rgb b) noexcept {
    const double l1 = luminance(a), l2 = luminance(b);
    return (l1 > l2 ? l1 + 0.05 : l2 + 0.05) / (l1 > l2 ? l2 + 0.05 : l1 + 0.05);
}

}  // namespace termchart::widget::style

#endif  // TERMCHART_WIDGET_STYLE_TOKEN_HPP
