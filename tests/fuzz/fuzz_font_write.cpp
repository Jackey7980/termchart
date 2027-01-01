// fuzz_font_write.cpp —— 字体写侧变换 fuzz（ttx dump、table_edit、subset、convert、WOFF/WOFF2）
//
// 输入按字体字节流解释：任意字节经 read_tables/validate 判错退出；合法种子
// 覆盖 TTF/WOFF/WOFF2/CFF 等，会把 dump_ttx→compile_ttx、rename/save、子集化、
// 轮廓转换、WOFF/WOFF2 重编码（含 glyf/loca 变换版编码与回退）全部走一遍。
#include <cstddef>
#include <cstdint>

#include "fuzz_common.hpp"
#include "font_fuzz_seeds.hpp"
#include "termchart/font/transform/font_convert.hpp"
#include "termchart/font/transform/font_validate.hpp"
#include "termchart/font/transform/subset.hpp"
#include "termchart/font/transform/table_edit.hpp"
#include "termchart/font/transform/ttx.hpp"
#include "termchart/font/transform/woff_writer.hpp"

namespace {

void target(const std::uint8_t* data, std::size_t size) {
    namespace tf = termchart::font::transform;

    (void)tf::validate_font(data, size);

    std::uint32_t flavor = 0;
    auto tables = tf::read_tables(data, size, 0, &flavor);
    if (tables.has_value() && !tables->empty()) {
        (void)tf::write_woff(flavor, *tables);
        (void)tf::write_woff2(flavor, *tables);
        auto face = tf::load_face(data, size);
        if (face.has_value()) {
            (void)tf::rename_family(*face, "Fuzz Family");
            (void)tf::save_face(*face);
        }
        tf::SubsetRequest sreq;
        (void)tf::subset_font(data, size, sreq);
        tf::ConvertRequest creq;
        (void)tf::convert_font(data, size, creq);
    }

    // TTX 往返：dump 成功则 compile 回字体并再过一遍结构校验。
    const auto xml = tf::dump_ttx(data, size);
    if (xml.has_value()) {
        const auto compiled = tf::compile_ttx(*xml);
        if (compiled.has_value()) {
            (void)tf::validate_font(compiled->data(), compiled->size());
        }
    }
}

}  // namespace

TERMCHART_FUZZ_MAIN_WITH_SEEDS(target, fuzz_font::valid_font_seeds)
