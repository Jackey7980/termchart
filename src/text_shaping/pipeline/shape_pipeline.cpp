// shape_pipeline.cpp —— 整形执行入口
#include "termchart/text_shaping/pipeline/shape_pipeline.hpp"

#include <algorithm>
#include <utility>
#include <vector>

#include "termchart/text_shaping/core/script_analyzer.hpp"
#include "termchart/text_shaping/shaper_registry.hpp"
#include "termchart/util/grapheme.hpp"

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
            out.clusters.assign(hit->clusters.begin(), hit->clusters.end());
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
        value.clusters.assign(shaped->clusters.begin(), shaped->clusters.end());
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

    // 字形簇分割全段一次算完（规格 1.5.6）：每个码点记录"所属簇的首码点下标"。
    // 分簇必须在 run 切分**之后**仍保持稳定——run 边界由脚本分析给出，理论上
    // 不会切进 emoji 序列（序列内脚本同为 Common），但即便切了，两个 run 内的
    // cluster 下标仍指向同一逻辑位置，下游不会看到错位。
    std::vector<std::uint32_t> cluster_of(text.size());
    {
        std::size_t pos = 0;
        while (pos < text.size()) {
            const std::size_t step = util::next_boundary(
                std::span<const char32_t>(text.data(), text.size()), pos);
            if (step == 0) {
                break;
            }
            const auto head = static_cast<std::uint32_t>(pos);
            for (std::size_t k = 0; k < step && pos + k < cluster_of.size(); ++k) {
                cluster_of[pos + k] = head;
            }
            pos += step;
        }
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
        // clusters 的语义是 **run 内相对下标**：shaper 只看得到本 run，pipeline
        // 之后统一加 run.begin 还原成整段绝对下标。传绝对下标会与那一步叠加成双倍。
        std::vector<std::uint32_t> local_clusters(run.length());
        for (std::size_t k = 0; k < run.length(); ++k) {
            const std::uint32_t head = cluster_of[run.begin + k];
            // run 边界理论上不切进簇；万一切了，把后半簇并到 run 首簇（clamp 0）。
            local_clusters[k] = head >= run.begin ? head - static_cast<std::uint32_t>(run.begin) : 0u;
        }

        ShapeInput input;
        input.text = text.subspan(run.begin, run.length());
        input.clusters = std::span<const std::uint32_t>(local_clusters);
        input.direction = run.direction;
        input.script = run.script;
        input.fonts = &fonts;
        input.features = features;

        auto shaped = shape_run(input, cache, arena);
        if (!shaped) {
            return Unexpected<ErrorCode>(shaped.error());
        }
        out.missing_glyphs = out.missing_glyphs || shaped->missing_glyphs;

        const auto glyph_offset = static_cast<std::uint32_t>(out.glyphs.size());
        for (GlyphInfo glyph : shaped->glyphs) {
            glyph.cluster += static_cast<std::uint32_t>(run.begin);
            out.glyphs.push_back(glyph);
        }
        for (ClusterInfo cluster : shaped->clusters) {
            cluster.first_glyph += glyph_offset;
            cluster.codepoint += static_cast<std::uint32_t>(run.begin);
            out.clusters.push_back(cluster);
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
