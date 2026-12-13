// cluster_width.hpp —— 簇宽真值（规格 1.5.7）
//
// 终端里的显示宽度**不是** per-codepoint 的 wcwidth 之和：
//   * 👨‍👩‍👧 (ZWJ 家族) 是 1 个簇、2 格，不是 6 格；
//   * 🇨🇳 (两个地区旗标) 是 1 个簇、2 格，不是 4 格；
//   * ❤️ (U+2764 + VS16) 是 1 个簇、emoji 呈现 → 2 格；
//   * 👍🏽 (基字 + 肤色) 是 1 个簇、2 格；
//   * é (e + U+0301) 是 1 个簇、1 格（组合记号宽 0）。
// 所有下游（折行、对齐、命中测试、光标定位）都必须用**簇宽**，而不是码点宽。
//
// 分层：本头是纯规则表（无状态、全 inline），实现在这里而不在 util/wcwidth.cpp
// 里，因为 `util` 是最底层公共件，不该知道"终端格"这种 L08 语义；上层要码点宽
// 时仍走 util::codepoint_width。
//
// 规则优先级（1.5.7 原文顺序，数字小者胜）：
//   1 含 ZWJ           → 2 格
//   2 两个相邻地区旗标 → 2 格
//   3 含 VS16          → 2 格
//   4 含肤色修饰符     → 2 格
//   5 其余             → 簇内基字的 wcwidth
//   6 命中缺字         → 1 格（缺字不许撑宽，否则整行错位）
//   7 运行期探测值     → 覆盖以上全部（capability_probe 的实测优先于规范表）
#ifndef TERMCHART_TEXT_SHAPING_CLUSTER_WIDTH_HPP
#define TERMCHART_TEXT_SHAPING_CLUSTER_WIDTH_HPP

#include <cstdint>
#include <span>

#include "termchart/text_shaping/types.hpp"
#include "termchart/util/grapheme.hpp"
#include "termchart/util/wcwidth.hpp"

namespace termchart::text_shaping {

inline constexpr char32_t kZeroWidthJoiner = 0x200Du;
inline constexpr char32_t kVariationSelector16 = 0xFE0Fu;

[[nodiscard]] constexpr bool is_regional_indicator(char32_t cp) noexcept {
    return cp >= 0x1F1E6u && cp <= 0x1F1FFu;
}

[[nodiscard]] constexpr bool is_emoji_modifier(char32_t cp) noexcept {
    return cp >= 0x1F3FBu && cp <= 0x1F3FFu;
}

// 一个簇的终端宽度 + 标志位。`cell_width` 是权威值，`flags` 供布局/对齐提速。
struct ClusterWidth {
    std::uint8_t cell_width = 0;
    std::uint8_t flags = 0;
};

// probed_width：capability_probe 的实测值；0 = 未探测（用规范表）。
// 缺字（missing_glyph）优先于 1–5，但**低于**实测值——用户眼睛比规范可靠。
[[nodiscard]] inline ClusterWidth cluster_cell_width(
    std::span<const char32_t> cluster, bool missing_glyph = false,
    std::uint8_t probed_width = 0,
    const util::WidthOptions& options = {}) noexcept {
    ClusterWidth out{};
    if (cluster.empty()) {
        return out;
    }

    bool has_zwj = false;
    bool has_vs16 = false;
    bool has_modifier = false;
    // 只看**相邻**的两个旗标：三个旗标是 1+1 两个簇，不能算成一对。
    bool ri_pair = false;
    std::size_t ri_run = 0;
    for (char32_t cp : cluster) {
        if (cp == kZeroWidthJoiner) {
            has_zwj = true;
        }
        if (cp == kVariationSelector16) {
            has_vs16 = true;
        }
        if (is_emoji_modifier(cp)) {
            has_modifier = true;
        }
        if (is_regional_indicator(cp)) {
            ++ri_run;
            if (ri_run >= 2 && !ri_pair) {
                ri_pair = true;
            }
        } else {
            ri_run = 0;
        }
    }

    std::uint8_t width = 0;
    std::uint8_t flags = 0;
    if (has_zwj) {                      // 规则 1
        width = 2;
        flags = kClusterWide | kClusterEmoji;
    } else if (ri_pair) {               // 规则 2
        width = 2;
        flags = kClusterWide | kClusterEmoji;
    } else if (has_vs16) {              // 规则 3
        width = 2;
        flags = kClusterWide | kClusterEmoji;
    } else if (has_modifier) {          // 规则 4
        width = 2;
        flags = kClusterWide | kClusterEmoji;
    } else {                            // 规则 5：基字决定
        const int base = util::codepoint_width(cluster.front(), options);
        width = base <= 0 ? 0 : (base == 1 ? 1 : 2);
        if (width == 2) {
            flags = kClusterWide;
            if (util::is_extended_pictographic(cluster.front())) {
                flags |= kClusterEmoji;
            }
        }
    }

    if (missing_glyph) {                // 规则 6：缺字不撑宽
        width = 1;
        flags &= static_cast<std::uint8_t>(~kClusterWide);
    }
    if (probed_width > 0) {             // 规则 7：实测优先
        width = probed_width;
        if (width >= 2) {
            flags |= kClusterWide;
        } else {
            flags &= static_cast<std::uint8_t>(~kClusterWide);
        }
    }

    out.cell_width = width;
    out.flags = flags;
    return out;
}

}  // namespace termchart::text_shaping

#endif  // TERMCHART_TEXT_SHAPING_CLUSTER_WIDTH_HPP
