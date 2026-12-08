// script_analyzer.cpp —— 方向/脚本 run 切分
#include "termchart/text_shaping/core/script_analyzer.hpp"

#include <algorithm>
#include <cstdint>
#include <vector>

#include "termchart/text_shaping/core/script.hpp"

namespace termchart::text_shaping {
namespace {

enum class Strong : std::uint8_t { Neutral, Ltr, Rtl };

constexpr Strong strong_of(Script script) noexcept {
    if (is_rtl(script)) {
        return Strong::Rtl;
    }
    switch (script) {
        case Script::Common:
        case Script::Inherited:
        case Script::Unknown:
            return Strong::Neutral;
        default:
            return Strong::Ltr;
    }
}

// 数字保持 LTR：阿语段落里的 123 不该被镜像。
constexpr bool is_digit(char32_t cp) noexcept {
    return (cp >= U'0' && cp <= U'9') || (cp >= 0x0660 && cp <= 0x0669) ||
           (cp >= 0x06F0 && cp <= 0x06F9);
}

constexpr bool is_script_neutral(Script script) noexcept {
    return script == Script::Common || script == Script::Inherited || script == Script::Unknown;
}

}  // namespace

Direction paragraph_direction(std::span<const char32_t> text) {
    for (const char32_t cp : text) {
        switch (strong_of(script_of(cp))) {
            case Strong::Rtl:
                return Direction::RightToLeft;
            case Strong::Ltr:
                return Direction::LeftToRight;
            case Strong::Neutral:
                break;
        }
    }
    return Direction::LeftToRight;
}

std::vector<TextRun> analyze_runs(std::span<const char32_t> text) {
    const std::size_t n = text.size();
    if (n == 0) {
        return {};
    }

    std::vector<Script> scripts(n);
    std::vector<Strong> strong(n);
    for (std::size_t i = 0; i < n; ++i) {
        scripts[i] = script_of(text[i]);
        strong[i] = strong_of(scripts[i]);
    }

    // ── 第一级简化 Bidi：中性取两侧最近强方向 ────────────────────────────
    std::vector<Direction> dirs(n, Direction::LeftToRight);
    for (std::size_t i = 0; i < n; ++i) {
        if (strong[i] == Strong::Rtl) {
            dirs[i] = Direction::RightToLeft;
            continue;
        }
        if (strong[i] == Strong::Ltr) {
            dirs[i] = Direction::LeftToRight;
            continue;
        }
        if (is_digit(text[i])) {
            dirs[i] = Direction::LeftToRight;
            continue;
        }
        // 中性：向左找最近强方向，再向右找。
        Strong left = Strong::Neutral;
        for (std::size_t j = i; j > 0; --j) {
            if (strong[j - 1] != Strong::Neutral) {
                left = strong[j - 1];
                break;
            }
        }
        Strong right = Strong::Neutral;
        for (std::size_t j = i + 1; j < n; ++j) {
            if (strong[j] != Strong::Neutral) {
                right = strong[j];
                break;
            }
        }
        dirs[i] = (left == Strong::Rtl && right == Strong::Rtl) ? Direction::RightToLeft
                                                               : Direction::LeftToRight;
    }

    // ── 有效脚本：中性脚本跟随最近的非中性脚本（先向前，再向后补）──────────
    std::vector<Script> effective(n, Script::Common);
    Script last = Script::Common;
    for (std::size_t i = 0; i < n; ++i) {
        if (!is_script_neutral(scripts[i])) {
            last = scripts[i];
        }
        effective[i] = last;
    }
    Script next = Script::Common;
    for (std::size_t i = n; i > 0; --i) {
        if (!is_script_neutral(scripts[i - 1])) {
            next = scripts[i - 1];
        } else if (effective[i - 1] == Script::Common) {
            effective[i - 1] = next;
        }
    }

    // ── 切 run：方向变或脚本变即断开 ─────────────────────────────────────
    std::vector<TextRun> runs;
    runs.push_back(TextRun{0, 1, effective[0], dirs[0]});
    for (std::size_t i = 1; i < n; ++i) {
        TextRun& back = runs.back();
        if (dirs[i] != back.direction || effective[i] != back.script) {
            runs.push_back(TextRun{i, i + 1, effective[i], dirs[i]});
        } else {
            back.end = i + 1;
        }
    }
    return runs;
}

}  // namespace termchart::text_shaping
