// fuzz_font_parse.cpp —— 字体解析/嗅探 fuzz（sfnt、WOFF、WOFF2、CFF、BDF/PCF、Type1 等）
//
// 关注点：任意字节流都只能得到 Result 错误码，不得崩溃/挂死/OOM；合法种子
// 覆盖：TTF（简单/复合/点匹配/可变）、WOFF、WOFF2（变换版）、OTF-CFF、BDF、PCF。
// 结构感知变异种子见 font_fuzz_seeds.hpp（截断/位翻转/尾部追加）。
#include <cstddef>
#include <cstdint>

#include "fuzz_common.hpp"
#include "font_fuzz_seeds.hpp"
#include "termchart/font/font_face.hpp"
#include "termchart/font/parse/ttf_font.hpp"
#include "termchart/font/transform/font_validate.hpp"

namespace {

void target(const std::uint8_t* data, std::size_t size) {
    namespace tf = termchart::font::transform;

    // 1) 统一嗅探入口：sfnt/CFF/WOFF/WOFF2/BDF/PCF/FNT/Type1/PFR/dfont
    const auto face = termchart::font::FontFace::from_memory(data, size);
    if (face.has_value()) {
        (void)face->valid();
        (void)face->format_name();
        (void)face->units_per_em();
        (void)face->glyph_count();
        (void)face->glyph_index(U'A');
        if (face->glyph_count() > 0) {
            (void)face->advance_units(0);
            (void)face->glyph(U'A', 16.0);
            (void)face->glyph_outline(U'A', 16.0);
        }
    }

    // 2) glyf 解析器直调 + 保留曲线通道（含复合/变体路径）
    const auto ttf = termchart::font::parse::TtfFont::load(data, size);
    if (ttf.has_value()) {
        const std::uint16_t n = ttf->glyph_count();
        const std::uint16_t limit = n < 16 ? n : 16;
        for (std::uint16_t g = 0; g < limit; ++g) {
            (void)ttf->advance_units(g);
            (void)ttf->glyph_curve_by_id(g);
        }
    }

    // 3) 结构校验（含 WOFF2 解包与 sfnt/TTC/WOFF 诊断路径）
    (void)tf::validate_font(data, size);
}

}  // namespace

TERMCHART_FUZZ_MAIN_WITH_SEEDS(target, fuzz_font::valid_font_seeds)
