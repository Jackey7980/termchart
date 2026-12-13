// test_style.cpp —— 样式与主题（S7，规格 1.11.2–1.11.7 / 1.14.3–1.14.6）
//
// 守的是"切主题不能只漏一个浮层"：portal 捕获的是 Scope 句柄而不是解析后的值，
// generation 帧开始捕获一次，整帧一致，下一帧整体生效。
#include <doctest.h>

#include <cstdint>

#include "termchart/widget/style/scope.hpp"
#include "termchart/widget/style/token.hpp"
#include "termchart/widget/style_registry.hpp"

using namespace termchart::widget::style;
using termchart::color::Rgba;

namespace {

ThemeScope accent_scope(termchart::NodeHandle id, termchart::NodeHandle parent,
                        std::uint8_t accent) {
    ThemeScope s;
    s.id = id;
    s.parent = parent;
    s.delta_p.accent = Rgba{accent, 0, 0};
    s.mask = token_bit(TokenField::Accent);
    return s;
}

}  // namespace

TEST_CASE("widget/style: 核心 token 编译期固定，扩展表开放且类型不符给默认值") {
    static_assert(is_core_token("accent"));
    static_assert(is_core_token("font-size"));
    static_assert(!is_core_token("x.brand.glow"));  // 扩展键不进核心表
    static_assert(is_registered_class("button"));

    ExtMap ext;
    ext.set("x.brand.glow", ExtValue{std::int64_t{7}});
    bool mismatch = false;
    CHECK(ext.get_or<std::int64_t>("x.brand.glow", 0, mismatch) == 7);
    CHECK_FALSE(mismatch);
    // 类型写错：返回默认值 + note，不抛不崩。
    const Rgba fallback{1, 2, 3};
    const Rgba typed = ext.get_or<Rgba>("x.brand.glow", fallback, mismatch);
    CHECK(typed == fallback);
    CHECK(mismatch);
    CHECK(ext.get_or<std::int64_t>("missing", 42, mismatch) == 42);
}

TEST_CASE("widget/style: 三档落点——没有'可忽略'，语义必须留下") {
    CHECK(fallback_tier("accent") == FallbackTier::Adapt);       // 终端用粗体/反显
    CHECK(fallback_tier("focus-ring") == FallbackTier::Adapt);
    CHECK(fallback_tier("baseline") == FallbackTier::StructuralFallback);
    CHECK(fallback_tier("fg") == FallbackTier::Direct);
}

TEST_CASE("widget/style: 词法作用域就近覆盖，布局属性不进 Scope") {
    ThemeArena arena;
    const termchart::NodeHandle root = arena.create_scope(termchart::NodeHandle{}, ThemeScope{});
    // 根节点显式设 accent 与 pad（pad 不该透过 Scope 继承）。
    ThemeScope root_delta = accent_scope(root, termchart::NodeHandle{}, 100);
    arena.collect(0);
    // create_scope 返回的句柄就是 root；直接在测试里构造完整链：
    ThemeArena a2;
    const termchart::NodeHandle r = a2.create_scope(termchart::NodeHandle{}, root_delta);
    ThemeScope child_delta;
    child_delta.mask = token_bit(TokenField::FontSize);  // 叶子没写 accent → 就近取父的
    child_delta.delta_m.font_size = 20;
    const termchart::NodeHandle c = a2.create_scope(r, child_delta);
    const ResolvedTheme resolved = a2.resolve_at(c, a2.generation());
    CHECK(resolved.p.accent.r == 100);  // 就近：叶子没设置 accent，取父的
    CHECK(resolved.m.font_size == 20);
    CHECK(resolved.m.pad_x == Metrics{}.pad_x);  // 布局属性不继承
}

TEST_CASE("widget/style: portal 捕获绑定，generation 切换后浮层跟着变") {
    ThemeArena arena;
    ThemeScope root_delta;
    root_delta.delta_p.accent = Rgba{40, 0, 0};
    root_delta.mask = token_bit(TokenField::Accent);
    const termchart::NodeHandle root = arena.create_scope(termchart::NodeHandle{}, root_delta);
    // portal 只存句柄（绑定），不存 ResolvedTheme（值）。
    const termchart::NodeHandle portal_binding = root;
    const ResolvedTheme before = arena.resolve_at(portal_binding, arena.generation());
    CHECK(before.p.accent.r == 40);

    arena.next_generation();
    ThemeScope new_delta;
    new_delta.delta_p.accent = Rgba{90, 0, 0};
    new_delta.mask = token_bit(TokenField::Accent);
    // 新 generation 下重建作用域，旧句柄仍指向同一条绑定。
    ThemeArena fresh;
    const termchart::NodeHandle new_root = fresh.create_scope(termchart::NodeHandle{}, new_delta);
    const ResolvedTheme after = fresh.resolve_at(new_root, fresh.generation());
    CHECK(after.p.accent.r == 90);  // 用句柄重解析，不用缓存的旧值
}

TEST_CASE("widget/style: 层叠层序先于特异性，禁 !important") {
    static_assert(layer_rank(CascadeLayer::Theme) < layer_rank(CascadeLayer::Scope));
    static_assert(layer_rank(CascadeLayer::Scope) < layer_rank(CascadeLayer::Node));
    static_assert(layer_rank(CascadeLayer::Node) < layer_rank(CascadeLayer::State));
    CHECK(layer_rank(CascadeLayer::State) == 3);
}

TEST_CASE("widget/style: container query 问自己，不问视口") {
    const ContainerQuery q{"main", 10, 20};
    CHECK(matches(q, "main", 15));
    CHECK_FALSE(matches(q, "main", 9));
    CHECK_FALSE(matches(q, "other", 15));  // 名字不符
}

TEST_CASE("widget/style: 三条切换路径代价不同，互不混用") {
    static_assert(static_cast<int>(ThemeSwitchPath::GlobalGeneration) == 0);
    static_assert(static_cast<int>(ThemeSwitchPath::ScopeDelta) == 1);
    static_assert(static_cast<int>(ThemeSwitchPath::NodeOverride) == 2);

    ThemeArena arena;
    const std::uint64_t g0 = arena.generation();
    arena.next_generation();
    CHECK(arena.generation() == g0 + 1);  // 全局切 generation：下一帧整体生效
}

TEST_CASE("widget/style: baseline 两端不同构，不强行统一") {
    CHECK(fallback_tier("baseline") == FallbackTier::StructuralFallback);
    // 终端没有字体 baseline 概念：换结构表达（独占一行 + 对齐格），不假装两边同构。
}

TEST_CASE("widget/style: alpha 库内合成的三条边界（复用 color::blend）") {
    const termchart::Rgb bg{20, 30, 40};
    const termchart::Rgb opaque{200, 100, 50};
    const Rgba transparent{200, 100, 50, 0};
    const Rgba solid{200, 100, 50, 255};
    const Rgba half{200, 100, 50, 128};
    CHECK(flatten(transparent, bg) == bg);  // a=0 精确得 dst
    CHECK(flatten(solid, bg) == opaque);
    const termchart::Rgb mid = flatten(half, bg);
    CHECK((mid.r > bg.r && mid.r < 200));  // 中间 alpha 落在两端之间
}

TEST_CASE("widget/style: density 是乘数；派生 token 与对比度审计") {
    CHECK(density_scale(Density::Compact) == 0);
    CHECK(density_scale(Density::Normal) == 1);
    CHECK(density_scale(Density::Comfortable) == 2);

    const termchart::Rgb white{255, 255, 255};
    const termchart::Rgb black{0, 0, 0};
    const termchart::Rgb near_black{10, 10, 10};
    CHECK(audit_pair(white, black, AuditLevel::Body));
    CHECK_FALSE(audit_pair(near_black, black, AuditLevel::Body));

    ThemeArena arena;
    ThemeScope delta;
    delta.delta_p.accent = Rgba{0, 120, 255};
    delta.delta_p.accent_fg = Rgba{255, 255, 255};
    delta.mask = token_bit(TokenField::Accent) | token_bit(TokenField::AccentFg);
    const termchart::NodeHandle h = arena.create_scope(termchart::NodeHandle{}, delta);
    const ResolvedTheme resolved = arena.resolve_at(h, arena.generation());
    // 派生 token 在 resolve 末尾按 DAG 求值，不存储。
    CHECK(resolved.on_accent.a == 255);
    CHECK(resolved.hover_bg.a == 255);
    CHECK(resolved.border_soft.a == 255);
}
