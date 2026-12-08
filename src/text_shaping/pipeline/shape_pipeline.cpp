// shape_pipeline.cpp —— 整形执行入口
#include "termchart/text_shaping/pipeline/shape_pipeline.hpp"

#include <algorithm>
#include <utility>
#include <vector>

#include "termchart/text_shaping/core/script_analyzer.hpp"
#include "termchart/text_shaping/shaper_registry.hpp"

namespace termchart::text_shaping {
namespace {

GlyphResource* pick_resource(GlyphResource* arena) noexcept {
    return arena != nullptr ? arena : default_glyph_resource();
}

// 走注册表选 shaper 并整形。选不到 = 注册表被清空且 basic 缺失（不该发生），
// 仍按 Unsupported 上报而不是静默返回空序列。
Result<ShapeOutput> shape_via_registry(const ShapeInput& input, GlyphResource* arena) {
    ITextShaper* shaper = ShaperRegistry::instance().select(input.script);
    if (shaper == nullptr) {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    }
    return shaper->shape(input, arena);
}

}  // namespace

Result<ShapeOutput> shape_run(const ShapeInput& input, ShapeCache* cache, GlyphResource* arena) {
    if (input.fonts == nullptr || input.fonts->empty()) {
        return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    }
    if (input.text.empty()) {
        ShapeOutput empty(pick_resource(arena));
        empty.direction = input.direction;
        return empty;
    }

    if (cache != nullptr) {
        if (const CachedShape* hit = cache->find(input); hit != nullptr) {
            ShapeOutput out(pick_resource(arena));
            out.direction = hit->direction;
            out.missing_glyphs = hit->missing_glyphs;
            out.glyphs.assign(hit->glyphs.begin(), hit->glyphs.end());
            return out;
        }
    }

    auto shaped = shape_via_registry(input, arena);
    if (!shaped) {
        return Unexpected<ErrorCode>(shaped.error());
    }
    // 只缓存非空结果：空结果通常是"字体缺字到了极致"，缓存它反而把稀有路径
    // 变成常驻条目（键仍各不相同），收益为负。
    if (cache != nullptr && !shaped->glyphs.empty()) {
        CachedShape value;
        value.glyphs.assign(shaped->glyphs.begin(), shaped->glyphs.end());
        value.direction = shaped->direction;
        value.missing_glyphs = shaped->missing_glyphs;
        cache->store(input, std::move(value));
    }
    return shaped;
}

Result<ShapeOutput> shape_text(std::span<const char32_t> text, const font::FontSet& fonts,
                               ShapeCache* cache, GlyphResource* arena, std::uint32_t features) {
    ShapeOutput out(pick_resource(arena));
    out.direction = paragraph_direction(text);

    if (text.empty()) {
        return out;
    }
    if (fonts.empty()) {
        return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    }

    std::vector<TextRun> runs = analyze_runs(text);
    if (runs.empty()) {
        return out;  // 防御：analyze_runs 对非空输入恒非空，但不靠这个假设
    }

    // 一级重排：RTL 段落里 run 的逻辑顺序与视觉顺序相反；每个 run 内部字形顺序
    // 由 shaper 负责（basic 对 RTL 做 reverse），这里只倒 run 的排列。
    if (out.direction == Direction::RightToLeft) {
        std::reverse(runs.begin(), runs.end());
    }

    std::size_t total = 0;
    for (const TextRun& run : runs) {
        total += run.length();
    }
    out.glyphs.reserve(total);

    for (const TextRun& run : runs) {
        ShapeInput input;
        input.text = text.subspan(run.begin, run.length());
        input.direction = run.direction;
        input.script = run.script;
        input.fonts = &fonts;
        input.features = features;

        auto shaped = shape_run(input, cache, arena);
        if (!shaped) {
            return Unexpected<ErrorCode>(shaped.error());
        }
        out.missing_glyphs = out.missing_glyphs || shaped->missing_glyphs;

        const auto offset = static_cast<std::uint32_t>(run.begin);
        for (GlyphInfo glyph : shaped->glyphs) {
            glyph.cluster += offset;
            out.glyphs.push_back(glyph);
        }
    }
    return out;
}

std::int64_t total_advance_units(const ShapeOutput& output) noexcept {
    std::int64_t total = 0;
    for (const GlyphInfo& glyph : output.glyphs) {
        total += glyph.advance_x;
    }
    return total;
}

}  // namespace termchart::text_shaping
