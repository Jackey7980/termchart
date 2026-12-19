// @concept C-06 C-09
// scope.hpp —— 词法作用域、闭包捕获、层叠与主题切换（规格 1.11.3 / 1.11.4 五个补丁 / 1.11.7，header-only）
//
// Scope 由树的位置决定，与调用顺序无关；portal 捕获 ThemeScope 句柄而非解析后的值，
// 所以切主题后浮层跟着变。generation 帧开始捕获一次，整帧所有 resolve 用同一个值。
#ifndef TERMCHART_WIDGET_STYLE_SCOPE_HPP
#define TERMCHART_WIDGET_STYLE_SCOPE_HPP

#include <algorithm>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "termchart/core/node_handle.hpp"
#include "termchart/widget/style/token.hpp"

namespace termchart::widget::style {

// mask 位：C++ 结构体没有"未设置"，必须位图区分。字段上限 64。
enum class TokenField : std::uint8_t {
    Fg = 0, Bg, Muted, Accent, AccentFg, Danger, Warning, Success, Info,
    SelectionBg, FocusRing, FontSize, LineHeight, IconSize, Count,
};
[[nodiscard]] constexpr std::uint64_t token_bit(TokenField f) noexcept {
    return std::uint64_t{1} << static_cast<unsigned>(f);
}

struct ThemeScope {
    termchart::NodeHandle id{};
    termchart::NodeHandle parent{};
    Palette delta_p;
    Metrics delta_m;
    ExtMap delta_ext;
    std::uint64_t mask = 0;  // 哪些字段真被设置了
};

struct ResolvedTheme {
    Palette p;
    Metrics m;
    ExtMap e;
    // 派生 token：显式设置优先，这里算的是未显式设置的那些。
    color::Rgba on_accent{};
    color::Rgba hover_bg{};
    color::Rgba border_soft{};
    std::uint64_t generation = 0;
    [[nodiscard]] bool operator==(const ResolvedTheme&) const noexcept = default;
};

// 就近覆盖：内层没定义就找最近的定义。布局属性不进 Scope（pad/border 只走 node.override）。
[[nodiscard]] inline ResolvedTheme resolve(const ThemeScope* leaf, std::uint64_t generation,
                                           const std::vector<ThemeScope>& all) noexcept {
    std::vector<const ThemeScope*> chain;
    for (const ThemeScope* cur = leaf; cur != nullptr;) {
        chain.push_back(cur);
        const ThemeScope* next = nullptr;
        for (const ThemeScope& s : all) {
            if (s.id == cur->parent) {
                next = &s;
                break;
            }
        }
        cur = next;
    }
    ResolvedTheme out;
    out.generation = generation;
    for (auto it = chain.rbegin(); it != chain.rend(); ++it) {
        const ThemeScope& s = **it;
        if (s.mask & token_bit(TokenField::Fg)) out.p.fg = s.delta_p.fg;
        if (s.mask & token_bit(TokenField::Bg)) out.p.bg = s.delta_p.bg;
        if (s.mask & token_bit(TokenField::Muted)) out.p.muted = s.delta_p.muted;
        if (s.mask & token_bit(TokenField::Accent)) out.p.accent = s.delta_p.accent;
        if (s.mask & token_bit(TokenField::AccentFg)) out.p.accent_fg = s.delta_p.accent_fg;
        if (s.mask & token_bit(TokenField::FocusRing)) out.p.focus_ring = s.delta_p.focus_ring;
        if (s.mask & token_bit(TokenField::FontSize)) out.m.font_size = s.delta_m.font_size;
        if (s.mask & token_bit(TokenField::LineHeight)) out.m.line_height = s.delta_m.line_height;
        if (s.mask & token_bit(TokenField::IconSize)) out.m.icon_size = s.delta_m.icon_size;
        // #5 ext 类型不许改：由 ExtMap::get_or 兜默认值，这里只覆盖同类型键。
        for (const auto& [key, value] : s.delta_ext.snapshot()) {
            out.e.set(key, value);
        }
    }
    // 补丁(1)派生 token 按 DAG 在 resolve 末尾求值，不存储。
    const termchart::Rgb accent = flatten(out.p.accent, out.p.bg.to_rgb());
    const termchart::Rgb on = flatten(out.p.accent_fg, accent);
    out.on_accent = color::Rgba{on.r, on.g, on.b};
    const termchart::Rgb hover = flatten(color::Rgba{out.p.accent.r, out.p.accent.g,
                                                out.p.accent.b, 26}, out.p.bg.to_rgb());
    out.hover_bg = color::Rgba{hover.r, hover.g, hover.b};
    const termchart::Rgb soft = flatten(color::Rgba{out.p.bg.r, out.p.bg.g, out.p.bg.b, 128},
                                   out.p.accent.to_rgb());
    out.border_soft = color::Rgba{soft.r, soft.g, soft.b};
    return out;
}

// 补丁(2)对比度审计：正文 ≥4.5、大字 ≥3.0、禁用态 ≥3.0。
enum class AuditLevel : std::uint8_t { Body, Large, Disabled };
[[nodiscard]] constexpr double required_contrast(AuditLevel level) noexcept {
    return level == AuditLevel::Body ? 4.5 : 3.0;
}
[[nodiscard]] inline bool audit_pair(termchart::Rgb fg, termchart::Rgb bg, AuditLevel level) noexcept {
    return contrast_ratio(fg, bg) >= required_contrast(level);
}

// 补丁(3)生命周期：Scope 放 ThemeArena，按 generation 批量回收，不逐个 delete。
// 补丁(4)切换整帧原子：帧开始捕获 generation，下一帧整体生效。
class ThemeArena {
public:
    termchart::NodeHandle create_scope(termchart::NodeHandle parent, ThemeScope delta) noexcept {
        delta.id = termchart::NodeHandle{next_id_, static_cast<std::uint32_t>(generation_)};
        ++next_id_;
        delta.parent = parent;
        scopes_.push_back(delta);
        return delta.id;
    }
    [[nodiscard]] ResolvedTheme resolve_at(termchart::NodeHandle scope,
                                           std::uint64_t frame_generation) const noexcept {
        for (const ThemeScope& s : scopes_) {
            if (s.id == scope) {
                const ResolvedTheme value = style::resolve(&s, frame_generation, scopes_);
                return value;
            }
        }
        return ResolvedTheme{};
    }
    void next_generation() noexcept { ++generation_; }
    [[nodiscard]] std::uint64_t generation() const noexcept { return generation_; }
    void collect(std::uint64_t oldest_generation) noexcept {
        // 按代批量回收：句柄带 generation，过期自然失效，不做逐个 delete。
        std::erase_if(scopes_, [oldest_generation](const ThemeScope& s) {
            return s.id.version < oldest_generation;
        });
    }
    [[nodiscard]] std::size_t scope_count() const noexcept { return scopes_.size(); }

private:
    std::vector<ThemeScope> scopes_;
    std::uint32_t next_id_ = 1;
    std::uint64_t generation_ = 1;
};

// 层叠层序先于"特异性"：本库没有 !important 这个字段，层序是唯一的优先级来源。
enum class CascadeLayer : std::uint8_t { Theme = 0, Scope = 1, Node = 2, State = 3 };
[[nodiscard]] constexpr std::uint8_t layer_rank(CascadeLayer layer) noexcept {
    return static_cast<std::uint8_t>(layer);
}

// container query：组件问自己的 inline 尺寸，不问视口。
struct ContainerQuery {
    std::string_view name;
    std::int32_t min_inline = 0;
    std::int32_t max_inline = INT32_MAX;
};
[[nodiscard]] constexpr bool matches(const ContainerQuery& q, std::string_view own_name,
                                     std::int32_t own_inline_cells) noexcept {
    return q.name == own_name && own_inline_cells >= q.min_inline &&
           own_inline_cells <= q.max_inline;
}

// 三条切换路径，代价不同，别混：全局切 generation / 子树改 Scope delta / 单点 node.override。
enum class ThemeSwitchPath : std::uint8_t { GlobalGeneration, ScopeDelta, NodeOverride };

}  // namespace termchart::widget::style

#endif  // TERMCHART_WIDGET_STYLE_SCOPE_HPP
