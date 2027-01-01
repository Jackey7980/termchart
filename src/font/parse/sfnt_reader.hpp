// sfnt_reader.hpp —— font/parse 内部共享的 sfnt 表访问底座（只读）
//
// 所有基于 sfnt 的格式（TTF/OTF/TTC/OTC/WOFF 解包后）共用这里的表目录、
// 越界检查、公共度量表与 cmap 解析；禁止各后端各写一套。字节自持，span
// 生命周期不超过 reader 对象。
#ifndef TERMCHART_FONT_PARSE_SFNT_READER_HPP
#define TERMCHART_FONT_PARSE_SFNT_READER_HPP

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "termchart/core/expected.hpp"
#include "termchart/font/parse/ttf_font.hpp"

namespace termchart::font::parse::detail {

/// 内部大端读取辅助（调用前必须自行保证至少 2 字节可读）。
[[nodiscard]] std::uint16_t be16(const std::uint8_t* p) noexcept;
/// 内部大端读取辅助（调用前必须自行保证至少 4 字节可读）。
[[nodiscard]] std::uint32_t be32(const std::uint8_t* p) noexcept;

/// 一张 sfnt 表的只读视图（数据归 SfntReader 所有）。
struct SfntTable {
    const std::uint8_t* data = nullptr;
    std::uint32_t length = 0;
    [[nodiscard]] bool valid() const noexcept { return data != nullptr; }
};

/// sfnt 目录 + 公共表（head/maxp/hhea/hmtx/cmap）解析结果。
class SfntReader {
public:
    /// 打开字节流中的第 face_index 个 sfnt face；非集合字体只有 face 0。
    [[nodiscard]] static Result<SfntReader> open(const std::uint8_t* data, std::size_t size,
                                                 std::uint32_t face_index = 0) noexcept;
    /// 集合中 face 数量；非集合返回 1，数据损坏返回 0。
    [[nodiscard]] static std::uint32_t face_count(const std::uint8_t* data,
                                                  std::size_t size) noexcept;

    [[nodiscard]] std::uint32_t flavor() const noexcept { return flavor_; }
    [[nodiscard]] double units_per_em() const noexcept { return units_per_em_; }
    [[nodiscard]] std::uint16_t glyph_count() const noexcept { return glyph_count_; }
    [[nodiscard]] TtfMetrics metrics() const noexcept { return metrics_; }
    [[nodiscard]] std::uint16_t glyph_index(char32_t cp) const noexcept;
    [[nodiscard]] std::uint16_t advance_units(std::uint16_t glyph) const noexcept;

    /// 按 tag 查表；缺失返回 invalid view。
    [[nodiscard]] SfntTable table(std::uint32_t tag) const noexcept;
    /// 目录中出现的全部 tag（按原目录顺序，含重复项按出现次序保留）。
    [[nodiscard]] const std::vector<std::uint32_t>& tags() const noexcept { return tags_; }
    /// 解析出的码点→字形号映射（写侧子集重建 cmap 时读取）。
    [[nodiscard]] const std::unordered_map<std::uint32_t, std::uint16_t>& cmap_map()
        const noexcept {
        return cmap_;
    }
    /// 是否存在指定表。
    [[nodiscard]] bool has(std::uint32_t tag) const noexcept { return table(tag).valid(); }

    /// 重建独立 sfnt 字节流（WOFF/WOFF2 解包与写侧共用），失败返回错误码。
    [[nodiscard]] Result<std::vector<std::uint8_t>> rebuild_sfnt() const;

private:
    std::vector<std::uint8_t> data_{};
    std::unordered_map<std::uint32_t, std::pair<std::uint32_t, std::uint32_t>> tables_{};
    std::vector<std::uint32_t> tags_{};
    std::uint32_t flavor_ = 0;
    double units_per_em_ = 0.0;
    std::uint16_t glyph_count_ = 0;
    TtfMetrics metrics_{};
    std::unordered_map<std::uint32_t, std::uint16_t> cmap_{};
    std::vector<std::uint16_t> advances_{};
};

/// 进程内跨格式唯一的后端 identity（与 TtfFont 的计数区间隔离）。
[[nodiscard]] std::uint64_t next_backend_identity() noexcept;

}  // namespace termchart::font::parse::detail

#endif  // TERMCHART_FONT_PARSE_SFNT_READER_HPP
