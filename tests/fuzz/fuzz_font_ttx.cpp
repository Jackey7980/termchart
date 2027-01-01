// fuzz_font_ttx.cpp —— TTX XML 编译 fuzz（compile_ttx / dump_ttx 往返）
//
// 输入按 XML 文本解释：任意字节流 → compile_ttx；编译成功则 dump_ttx → 再 compile
// 一次并做 validate_font，覆盖 XML 解析、表元素解码、glyf/cmap/name 编码与
// write_sfnt 打包的全部错误边界。种子为合成字体的合法 TTX 文本及其截断/位翻转变异。
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "fuzz_common.hpp"
#include "font_fuzz_seeds.hpp"
#include "termchart/font/transform/font_validate.hpp"
#include "termchart/font/transform/ttx.hpp"

namespace {

void target(const std::uint8_t* data, std::size_t size) {
    namespace tf = termchart::font::transform;
    const std::string_view xml(reinterpret_cast<const char*>(data), size);
    const auto compiled = tf::compile_ttx(xml);
    if (!compiled.has_value()) {
        return;
    }
    (void)tf::validate_font(compiled->data(), compiled->size());
    const auto dumped = tf::dump_ttx(compiled->data(), compiled->size());
    if (!dumped.has_value()) {
        return;
    }
    // 幂等路径：编译产物再 dump→compile 一次，不崩溃即合格。
    (void)tf::compile_ttx(*dumped);
}

}  // namespace

TERMCHART_FUZZ_MAIN_WITH_SEEDS(target, fuzz_font::ttx_xml_seeds)
