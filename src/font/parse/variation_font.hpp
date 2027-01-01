// variation_font.hpp —— 可变字体公共引擎（fvar/avar/gvar/HVAR + ItemVariationStore）
//
// 所有解析都在 font/parse 内部；坐标先按 fvar 钳制、经 avar 映射，得到
// 归一化实例坐标。gvar 的 tuple/IUP 与 HVAR/CFF2 的 ItemVariationStore
// 共用同一套 region scalar，避免两条插值路径漂移。
#ifndef TERMCHART_FONT_PARSE_VARIATION_FONT_HPP
#define TERMCHART_FONT_PARSE_VARIATION_FONT_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/core/expected.hpp"
#include "termchart/font/parse/font_backend.hpp"
#include "src/font/parse/sfnt_reader.hpp"

namespace termchart::font::parse::detail {

/// 字体单位坐标（y 向上，与 glyf/CFF 解析阶段一致）。
struct VarPoint {
    double x = 0.0;
    double y = 0.0;
};

/// fvar 轴定义。
struct VarAxis {
    std::uint32_t tag = 0;
    double minimum = 0.0;
    double default_value = 0.0;
    double maximum = 0.0;
    std::uint16_t flags = 0;
};

/// ItemVariationStore 的可复用解析器（HVAR 与 CFF2 VarStore 共用）。
class ItemVariationStore {
public:
    /// 从 p 指向的 ItemVariationStore 起始处解析；consumed 回传表实际字节数。
    [[nodiscard]] static Result<ItemVariationStore> parse(const std::uint8_t* p, std::size_t len,
                                                          std::size_t& consumed) noexcept;
    [[nodiscard]] bool empty() const noexcept { return data_.empty(); }
    [[nodiscard]] std::size_t data_count() const noexcept { return data_.size(); }

    /// 把 (outer, inner) 指向的 delta set 按 coords 加权求和，结果写入 value。
    [[nodiscard]] bool accumulate(std::uint32_t outer, std::uint32_t inner,
                                  const std::vector<double>& coords,
                                  double& value) const noexcept;
    /// CFF2 blend：给出 vsindex 指向的 active region 标量序列（顺序即 delta 顺序）。
    [[nodiscard]] bool scalars(std::uint32_t outer, const std::vector<double>& coords,
                               std::vector<double>& out) const noexcept;

private:
    struct Region {
        std::vector<std::array<double, 3>> axes{};  // start / peak / end
    };
    struct Data {
        std::uint16_t item_count = 0;
        std::uint16_t word_count = 0;
        bool long_words = false;
        std::vector<std::uint16_t> region_indexes{};
        std::vector<std::vector<double>> deltas{};  // [item][region]
    };
    std::vector<Region> regions_{};
    std::vector<Data> data_{};
};

/// 可变字体实例与 gvar/HVAR 数据。
class VariationStore {
public:
    /// 从 sfnt face 读取 fvar/avar/gvar/HVAR；非可变字体返回空 store（合法）。
    [[nodiscard]] static Result<VariationStore> load(const SfntReader& reader,
                                                     const LoadOptions& options) noexcept;
    [[nodiscard]] bool variable() const noexcept { return !axes_.empty(); }
    [[nodiscard]] const std::vector<VarAxis>& axes() const noexcept { return axes_; }
    [[nodiscard]] const std::vector<double>& coords() const noexcept { return coords_; }

    /// HVAR 步进宽增量（字体单位）；无 HVAR 返回 0。
    [[nodiscard]] double advance_delta(std::uint16_t glyph) const noexcept;
    /// 是否存在 HVAR 表（用于决定步进宽是否回退到 gvar phantom points）。
    [[nodiscard]] bool has_hvar() const noexcept { return !hvar_store_.empty(); }
    /// 无 HVAR 时，从 gvar 的 4 个 phantom points 计算步进宽增量（字体单位）。
    /// point_count 为该字形真实点数（简单字形为点数，复合字形为分量数），不含 phantom。
    [[nodiscard]] double gvar_advance_delta(std::uint16_t glyph,
                                            std::size_t point_count) const noexcept;

    /// 对简单字形的字体单位点施加 gvar 增量（含 IUP）。
    /// contour_ends 为每个轮廓最后一个点的下标（闭区间），用于逐轮廓 IUP。
    [[nodiscard]] bool apply_gvar(std::uint16_t glyph, std::vector<VarPoint>& points,
                                  const std::vector<std::size_t>& contour_ends) const noexcept;

    /// 通用 gvar 增量：除 points 外可选接收 4 个 phantom points 的增量。
    /// 复合字形把 points 当作各分量偏移（contour_ends 传空，不做 IUP）。
    [[nodiscard]] bool apply_gvar_ex(std::uint16_t glyph, std::vector<VarPoint>& points,
                                     const std::vector<std::size_t>& contour_ends,
                                     std::array<VarPoint, 4>* phantom,
                                     bool apply_iup = true) const noexcept;

private:
    struct Tuple {
        std::vector<double> start{};
        std::vector<double> peak{};
        std::vector<double> end{};
        bool intermediate = false;
        bool private_points = false;
        bool all_points = false;
        std::vector<std::uint16_t> point_numbers{};
        std::vector<double> deltas{};  // 2 * point_numbers
        std::vector<std::uint8_t> raw_deltas{};  // all_points 的 packed delta 原始字节
        double scalar = 0.0;
    };
    struct GlyphData {
        std::vector<Tuple> tuples{};
    };

    std::vector<VarAxis> axes_{};
    std::vector<double> coords_{};
    ItemVariationStore hvar_store_{};
    std::vector<std::uint32_t> hvar_map_{};
    bool hvar_map_valid_ = false;
    std::vector<GlyphData> glyphs_{};
};

/// 公开给 CFF2 后端使用：按当前实例坐标计算 region scalar 并累加 delta。
[[nodiscard]] double region_scalar(const std::vector<double>& coords,
                                   const std::array<double, 3>& axis) noexcept;

}  // namespace termchart::font::parse::detail

#endif  // TERMCHART_FONT_PARSE_VARIATION_FONT_HPP
