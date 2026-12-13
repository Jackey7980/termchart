// @concept C-10 C-11
// types.hpp —— L08 字符整形的公共数据类型
//
// 设计要点（与"照抄文档"的区别）：
//   * 度量一律是**字体单位（UPEM）**整数，不是 float 像素。整形与输出尺寸解耦，
//     换字号不需要重新整形，字形缓存可以跨 DPI 复用。
//   * 输出用 std::pmr::vector，而不是自造 GlyphAllocator 虚基类：<memory_resource>
//     是标准库现成抽象，Arena 只需继承它，测试里可用栈上 pool 资源。
//   * 字形 id 用 uint16_t（TTF 上限 65535）+ 独立 font 字段，而不是把字体指针
//     塞进每个字形——回退字体混合时才不会退化成"每条字形一次指针解引用"。
#ifndef TERMCHART_TEXT_SHAPING_TYPES_HPP
#define TERMCHART_TEXT_SHAPING_TYPES_HPP

#include <cstdint>
#include <memory_resource>
#include <span>

#include "termchart/font/font_face.hpp"
#include "termchart/font/font_set.hpp"

namespace termchart::text_shaping {

// 书写方向。只区分行内方向：LTR / RTL。
// 竖排（ttb）属于排版层（L11）的段落属性，不该进入整形接口——
// 竖排在等宽终端里就是"换一种断行策略"，字形本身不变。
enum class Direction : std::uint8_t { LeftToRight = 0, RightToLeft = 1 };

// 脚本集合。刻意**不**照抄 Unicode 全量 160+ Script：终端里区分 Ogham 与 Runic
// 没有任何下游用途（没有 GSUB 表可查），只会让 coverage 位图溢出 64 位。
// 这里取"有方向差异 / 有断行差异 / 常见"的 51 个，其余归 Unknown。
enum class Script : std::uint8_t {
    Common = 0,
    Inherited,
    Latin,
    Greek,
    Cyrillic,
    Armenian,
    Hebrew,
    Arabic,
    Syriac,
    Thaana,
    Nko,
    Samaritan,
    Mandaic,
    Devanagari,
    Bengali,
    Gurmukhi,
    Gujarati,
    Oriya,
    Tamil,
    Telugu,
    Kannada,
    Malayalam,
    Sinhala,
    Thai,
    Lao,
    Tibetan,
    Myanmar,
    Georgian,
    Hangul,
    Ethiopic,
    Cherokee,
    CanadianAboriginal,
    Khmer,
    Mongolian,
    Hiragana,
    Katakana,
    Bopomofo,
    Han,
    Yi,
    Braille,
    Buginese,
    Balinese,
    Javanese,
    Sundanese,
    Batak,
    Cham,
    TaiTham,
    TaiViet,
    Lisu,
    Vai,
    Unknown,
};

// 字形属性位。
inline constexpr std::uint8_t kGlyphMissing = 1u << 0;       // 该码点在所有字体里都缺字
inline constexpr std::uint8_t kGlyphClusterStart = 1u << 1;  // 一个 cluster 的首个字形
inline constexpr std::uint8_t kGlyphRtl = 1u << 2;           // 属于 RTL run

// 一个输出字形。
struct GlyphInfo {
    std::uint16_t glyph = 0;      // 字形 id（0 = .notdef）
    std::uint32_t cluster = 0;    // 该字形对应的首个码点在输入 run 中的下标
    std::int32_t advance_x = 0;   // 字体单位（UPEM）
    std::int32_t advance_y = 0;
    std::int32_t offset_x = 0;    // 相对笔位的偏移（字体单位）
    std::int32_t offset_y = 0;
    std::uint64_t font = 0;       // FontFace::identity()，回退字体混合时区分来源
    std::uint8_t flags = 0;       // kGlyph* 位
};

// 整形输入：**一个 run**（方向与脚本已确定）。整段文本请走 ShapePipeline。
struct ShapeInput {
    std::span<const char32_t> text{};
    // 每个码点的 cluster 起始下标；为空表示 0..n-1（1 码点 1 cluster）。
    std::span<const std::uint32_t> clusters{};
    Direction direction = Direction::LeftToRight;
    Script script = Script::Common;
    // 字体链（非空才可整形）。整形层不持有字体所有权。
    const font::FontSet* fonts = nullptr;
    // 特性位（kFeature*）。basic shaper 忽略；留给 GSUB 级 shaper。
    std::uint32_t features = 0;
};

inline constexpr std::uint32_t kFeatureKerning = 1u << 0;
inline constexpr std::uint32_t kFeatureLigatures = 1u << 1;

// 簇属性位（1.5.6）。
inline constexpr std::uint8_t kClusterCanBreak = 1u << 0;  // 该簇之后是候选断点
inline constexpr std::uint8_t kClusterWide = 1u << 1;      // 占 2 格
inline constexpr std::uint8_t kClusterEmoji = 1u << 2;     // 含 emoji 序列（ZWJ/VS16/肤色/旗标）

// 一个字形簇的**终端**度量：格宽是权威，advance_x 只是字体侧参考。
//
// 为什么格宽必须在这里算、而不是让下游按 advance_x 反推：
// 终端的"格"与字体的 advance 不是线性关系（emoji 序列、CJK 宽字、缺字回退都
// 会破坏它），唯一可信来源是规格 1.5.7 的规则表 + 运行期探测（1.5.8）。
struct ClusterInfo {
    std::uint32_t first_glyph = 0;  // 首字形在 glyphs 中的下标
    std::uint32_t glyph_count = 0;  // 该簇占用多少个字形
    std::uint32_t codepoint = 0;    // 簇首码点在输入 run 中的下标（逻辑顺序）
    std::int32_t advance_x = 0;     // 簇内字形 advance_x 之和（UPEM）
    std::uint8_t cell_width = 0;    // 终端格宽：0 / 1 / 2（探测后可能更大）
    std::uint8_t flags = 0;         // kCluster*
};

// 整形输出。glyphs / clusters 由传入的 memory_resource 分配。
//
// `clusters` 恒按**逻辑顺序**排列（与输入文本同序），而 `first_glyph` 指向
// `glyphs` 里的实际位置——RTL run 的 glyphs 是视觉顺序，所以 RTL 时
// first_glyph 是递减的。需要视觉顺序请按 glyphs 遍历。
struct ShapeOutput {
    std::pmr::vector<GlyphInfo> glyphs;
    std::pmr::vector<ClusterInfo> clusters;
    Direction direction = Direction::LeftToRight;
    bool missing_glyphs = false;

    explicit ShapeOutput(std::pmr::memory_resource* resource = std::pmr::get_default_resource())
        : glyphs(resource), clusters(resource) {}
};

}  // namespace termchart::text_shaping

#endif  // TERMCHART_TEXT_SHAPING_TYPES_HPP
