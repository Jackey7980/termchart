#include "partition_tree.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <initializer_list>
#include <utility>
#include <cstdio>

#include "../entropy/cdf_manager.hpp"

namespace termchart::media::encoder::av1 {
namespace {

// 临时对拍 trace：TERMCHART_AV1_TRACE=1 时打印每个 partition 节点的写符号决定。
// 字段与 libaom 侧 AOM_TRACE_PART 的输出格式一致：r c sz kind sym ctx
inline void ptrace(int mi_row, int mi_col, int size_log2, int kind, int sym,
                   int ctx) {
    if (std::getenv("TERMCHART_AV1_TRACE")) {
        std::fprintf(stderr, "PTREE r=%d c=%d sz=%d kind=%d sym=%d ctx=%d\n",
                     mi_row, mi_col, size_log2, kind, sym, ctx);
    }
}

// 解码侧打点：与 dav1d PREAD 同口径（c = dif>>48 是读符号**之前**的码点）。
inline void pdectrace(int mi_row, int mi_col, int size_log2, int idx, int sym,
                      unsigned c, unsigned rng) {
    if (std::getenv("TERMCHART_AV1_TRACE")) {
        std::fprintf(stderr, "PDEC r=%d c=%d sz=%d idx=%d sym=%d c_=%u rng=%u\n",
                     mi_row, mi_col, size_log2, idx, sym, c, rng);
    }
}

// 带 range 的变体：用于与解码端逐符号对齐（解码端打印 msac->rng）。
inline void ptrange(RangeEncoder& enc, int mi_row, int mi_col, int size_log2,
                    int kind, int sym, int ctx, int c0 = -1, int cnt = -1) {
    if (std::getenv("TERMCHART_AV1_TRACE")) {
        std::fprintf(stderr,
                     "PTREE[%s] r=%d c=%d sz=%d kind=%d sym=%d ctx=%d rng=%u "
                     "low=%llu cnt=%d c0=%d count=%d\n",
                     enc.trace_tag(), mi_row, mi_col, size_log2, kind, sym, ctx,
                     enc.range(),
                     static_cast<unsigned long long>(enc.trace_low()),
                     enc.trace_cnt(), c0, cnt);
    }
}

constexpr int kTop = 32768;

int lookup_above(int w_log2, int h_log2) {
    struct Entry { int w, h, above, left; };
    static constexpr Entry kTable[] = {
        {2, 2, 31, 31}, {2, 3, 31, 30}, {3, 2, 30, 31}, {3, 3, 30, 30},
        {3, 4, 30, 28}, {4, 3, 28, 30}, {4, 4, 28, 28}, {4, 5, 28, 24},
        {5, 4, 24, 28}, {5, 5, 24, 24}, {5, 6, 24, 16}, {6, 5, 16, 24},
        {6, 6, 16, 16}, {6, 7, 16, 0},  {7, 6, 0, 16},  {7, 7, 0, 0},
        {2, 4, 31, 28}, {4, 2, 28, 31}, {3, 5, 30, 24}, {5, 3, 24, 30},
        {4, 6, 28, 16}, {6, 4, 16, 28},
    };
    for (const auto& e : kTable)
        if (e.w == w_log2 && e.h == h_log2) return e.above;
    return 31;
}

int lookup_left(int w_log2, int h_log2) {
    struct Entry { int w, h, above, left; };
    static constexpr Entry kTable[] = {
        {2, 2, 31, 31}, {2, 3, 31, 30}, {3, 2, 30, 31}, {3, 3, 30, 30},
        {3, 4, 30, 28}, {4, 3, 28, 30}, {4, 4, 28, 28}, {4, 5, 28, 24},
        {5, 4, 24, 28}, {5, 5, 24, 24}, {5, 6, 24, 16}, {6, 5, 16, 24},
        {6, 6, 16, 16}, {6, 7, 16, 0},  {7, 6, 0, 16},  {7, 7, 0, 0},
        {2, 4, 31, 28}, {4, 2, 28, 31}, {3, 5, 30, 24}, {5, 3, 24, 30},
        {4, 6, 28, 16}, {6, 4, 16, 28},
    };
    for (const auto& e : kTable)
        if (e.w == w_log2 && e.h == h_log2) return e.left;
    return 31;
}

int prob(const std::uint16_t* cdf, int symbol) {
    return (symbol > 0 ? cdf[symbol - 1] : kTop) - cdf[symbol];
}

// 边界划分的二元折叠：一维越界时只剩「二分」或 SPLIT，解码端改用二元符号读入。
// 折叠把「同方向族」的概率累加成一个质量 mass，二元 cdf 取 cdf[0] = mass，
// 于是符号 1（P = mass）是 SPLIT、符号 0（P = 1 - mass）是那个方向的二分。
std::array<std::uint16_t, 2> gather_alike(const std::uint16_t* cdf,
                                          std::initializer_list<int> symbols) {
    int acc = 0;
    for (int s : symbols) acc += prob(cdf, s);
    return {static_cast<std::uint16_t>(acc), 0};
}

// has_rows && !has_cols（右边越界）：只剩 HORZ / SPLIT。
// 水平族 = HORZ + SPLIT + HORZ_A + HORZ_B + VERT_A (+ HORZ_4)。
std::array<std::uint16_t, 2> gather_horz_alike(const std::uint16_t* cdf,
                                               int size_log2) {
    auto out = gather_alike(cdf, {1, 3, 4, 5, 6});
    if (size_log2 != 7)
        out[0] = static_cast<std::uint16_t>(out[0] + prob(cdf, 8));
    return out;
}

// !has_rows（底边越界）：只剩 VERT / SPLIT。
// 垂直族 = VERT + SPLIT + HORZ_A + VERT_A + VERT_B (+ VERT_4)。
std::array<std::uint16_t, 2> gather_vert_alike(const std::uint16_t* cdf,
                                               int size_log2) {
    auto out = gather_alike(cdf, {2, 3, 4, 6, 7});
    if (size_log2 != 7) {
        // VERT_4 的概率是 cdf[8] - cdf[9]；解码端 cdf[9] 是恒 0 的表尾分界值，
        // 而仓内表把自适应 count 放在 cdf[9]，自适应后它不再为 0。这里必须
        // 直接用 cdf[8]，否则折叠质量会少算 count，边界符号必然分歧。
        out[0] = static_cast<std::uint16_t>(out[0] + cdf[8]);
    }
    return out;
}

int symbol_length(int size_log2) {
    // dav1d 的 dav1d_partition_type_count[bl] 存的是"界数"，符号数比它多 1：
    //   BL_128X128 -> N_PARTITIONS-3 = 7 -> 8 个符号（128 块没有 HORZ_4/VERT_4）
    //   BL_64/32/16 -> N_PARTITIONS-1 = 9 -> 10 个符号
    //   BL_8X8     -> N_SUB8X8_PARTITIONS-1 = 3 -> 4 个符号
    if (size_log2 <= 3) return 4;
    if (size_log2 == 7) return 8;
    return 10;
}

PartitionType clamp_type(PartitionType wanted, int size_log2,
                         bool has_rows, bool has_cols) {
    if (!has_rows && !has_cols) return PartitionType::Split;
    if (size_log2 <= 3) return PartitionType::None;
    // 一维越界时语法上只剩「二分 / SPLIT」两个选项；本编码器不做一维二分，
    // 统一选 SPLIT（8x8 子块越界部分会被两端一致地跳过）。
    if (!has_rows) return PartitionType::Split;
    if (!has_cols) return PartitionType::Split;
    const unsigned s = static_cast<unsigned>(wanted);
    if (s >= static_cast<unsigned>(symbol_length(size_log2)))
        return PartitionType::Split;
    return wanted;
}

std::vector<PartitionNode> make_children(const PartitionNode& node) {
    std::vector<PartitionNode> out;
    const int r = node.row, c = node.col, w = node.w_log2, h = node.h_log2;
    const auto add = [&](int rr, int cc, int ww, int hh) {
        out.push_back(PartitionNode{rr, cc, ww, hh, PartitionType::None, {}});
    };
    switch (node.type) {
        case PartitionType::None:
            break;
        case PartitionType::Horizontal:
            add(r, c, w, h - 1);
            add(r + (1 << (h - 3)), c, w, h - 1);
            break;
        case PartitionType::Vertical:
            add(r, c, w - 1, h);
            add(r, c + (1 << (w - 3)), w - 1, h);
            break;
        case PartitionType::Split:
            add(r, c, w - 1, h - 1);
            add(r, c + (1 << (w - 3)), w - 1, h - 1);
            add(r + (1 << (h - 3)), c, w - 1, h - 1);
            add(r + (1 << (h - 3)), c + (1 << (w - 3)), w - 1, h - 1);
            break;
        case PartitionType::TopSplit:
            add(r, c, w - 1, h - 1);
            add(r, c + (1 << (w - 3)), w - 1, h - 1);
            add(r + (1 << (h - 3)), c, w, h - 1);
            break;
        case PartitionType::BottomSplit:
            add(r, c, w, h - 1);
            add(r + (1 << (h - 3)), c, w - 1, h - 1);
            add(r + (1 << (h - 3)), c + (1 << (w - 3)), w - 1, h - 1);
            break;
        case PartitionType::LeftSplit:
            add(r, c, w - 1, h);
            add(r, c + (1 << (w - 3)), w - 1, h - 1);
            add(r + (1 << (h - 3)), c + (1 << (w - 3)), w - 1, h - 1);
            break;
        case PartitionType::RightSplit:
            add(r, c, w - 1, h - 1);
            add(r + (1 << (h - 3)), c, w - 1, h - 1);
            add(r, c + (1 << (w - 3)), w - 1, h);
            break;
        case PartitionType::Horizontal4:
            for (int i = 0; i < 4; ++i)
                add(r + (i << (h - 4)), c, w, h - 2);
            break;
        case PartitionType::Vertical4:
            for (int i = 0; i < 4; ++i)
                add(r, c + (i << (w - 4)), w - 2, h);
            break;
    }
    return out;
}

}  // namespace

int PartitionContext::index(int mi_row, int mi_col, int size_log2) const {
    const int bsl = size_log2 - 3;
    if (mi_row < 0 || mi_col < 0 || mi_col >= frame_mi_cols ||
        mi_row >= frame_mi_rows || above.empty() || left.empty())
        return bsl * 4;
    const int a = (above[static_cast<std::size_t>(mi_col)] >> bsl) & 1;
    const int l = (left[static_cast<std::size_t>(mi_row)] >> bsl) & 1;
    return (l * 2 + a) + bsl * 4;
}

void PartitionContext::reset() {
    const std::size_t rows =
        static_cast<std::size_t>(frame_mi_rows < 1 ? 1 : frame_mi_rows);
    const std::size_t cols =
        static_cast<std::size_t>(frame_mi_cols < 1 ? 1 : frame_mi_cols);
    above.assign(rows > cols ? rows : cols, 0);
    left.assign(above.size(), 0);
}

void PartitionContext::update(int mi_row, int mi_col, int w_log2, int h_log2) {
    if (above.size() < static_cast<std::size_t>(frame_mi_cols) ||
        left.size() < static_cast<std::size_t>(frame_mi_rows))
        reset();
    // above/left 以 4x4 为单位（与 mi_row/mi_col 一致），而块本身是 2^w_log2 像素
    // 见方，因此元素个数是 2^(w_log2-2) 而不是 2^(w_log2-3)——后者按 8x8 计，
    // 会让 128 块只填 64 像素宽、8x8 块只填 1 个 4x4，邻居 ctx 从此读脏值。
    const int wmi = 1 << (w_log2 - 2);
    const int hmi = 1 << (h_log2 - 2);
    const int a = lookup_above(w_log2, h_log2);
    const int l = lookup_left(w_log2, h_log2);
    for (int i = 0; i < wmi && mi_col + i < frame_mi_cols; ++i)
        above[static_cast<std::size_t>(mi_col + i)] = static_cast<std::uint8_t>(a);
    for (int i = 0; i < hmi && mi_row + i < frame_mi_rows; ++i)
        left[static_cast<std::size_t>(mi_row + i)] = static_cast<std::uint8_t>(l);
}

PartitionNode write_partition_tree(RangeEncoder& enc, PartitionCdf cdf,
                                   PartitionContext& ctx, int mi_row, int mi_col,
                                   int size_log2, const PartitionChooser& chooser,
                                   const PartitionLeafWriter& leaf_writer) {
    PartitionNode node{mi_row, mi_col, size_log2, size_log2,
                       PartitionType::None, {}};
    // 越过帧的块在解码端直接返回、不读任何符号。
    if (mi_row >= ctx.frame_mi_rows || mi_col >= ctx.frame_mi_cols) return node;
    if (size_log2 <= 3) {
        // 8x8 层：dav1d 总会读一次 4 符号 partition（NONE/H/V/SPLIT）。
        if (cdf) {
            const int idx = ctx.index(mi_row, mi_col, 3);
            const auto& sh8 = enc.cdf_shadow(cdf[4][idx & 3], 4);
            const int c0 = sh8[0];
            const int cnt = sh8[3];
            write_symbol_adaptive(enc, cdf[4][idx & 3], 4, 0);
            ptrange(enc, mi_row, mi_col, size_log2, 0, 0, idx & 3, c0, cnt);
        }
        ctx.update(mi_row, mi_col, size_log2, size_log2);
        if (leaf_writer) leaf_writer(node);
        return node;
    }
    const int hmi = 1 << (size_log2 - 3);
    const bool has_rows = mi_row + hmi < ctx.frame_mi_rows;
    const bool has_cols = mi_col + hmi < ctx.frame_mi_cols;
    const int idx = ctx.index(mi_row, mi_col, size_log2);
    // 每层（BL_128X128..BL_8X8）有独立的 partition 表；bl = 7 - size_log2。
    const int bl = std::clamp(7 - size_log2, 0, 4);
    const std::uint16_t* row = cdf[bl][idx & 3];
    const auto wanted = chooser(mi_row, mi_col, size_log2, size_log2,
                                has_rows, has_cols);
    node.type = clamp_type(wanted, size_log2, has_rows, has_cols);

    if (!has_rows && !has_cols) {
        // 块越过帧的两个方向：dav1d 不读符号，且只在同一个原点递归一层
        // （不是生成四个子块）。16x16 帧的 64/32 层就走这里。
        ptrange(enc, mi_row, mi_col, size_log2, 3, 1, idx);
        const PartitionNode child =
            write_partition_tree(enc, cdf, ctx, mi_row, mi_col,
                                 size_log2 - 1, chooser, leaf_writer);
        node.children.push_back(child);
        return node;
    } else if (!has_rows) {
        // 折叠 CDF 必须由「当前自适应后的」十符号表即时归并：解码端用同样
        // 的自适应状态算这个二元表，用默认表会从此处起彻底走偏。
        const auto& sh = enc.cdf_shadow(row, symbol_length(size_log2));
        const auto c = gather_vert_alike(sh.data(), size_log2);
        const int sym = node.type == PartitionType::Horizontal ? 0 : 1;
        write_symbol(enc, c.data(), 2, sym);
        ptrange(enc, mi_row, mi_col, size_log2, 1, sym, idx);
    } else if (!has_cols) {
        const auto& sh = enc.cdf_shadow(row, symbol_length(size_log2));
        const auto c = gather_horz_alike(sh.data(), size_log2);
        const int sym = node.type == PartitionType::Vertical ? 0 : 1;
        write_symbol(enc, c.data(), 2, sym);
        ptrange(enc, mi_row, mi_col, size_log2, 2, sym, idx);
    } else {
        const int n = symbol_length(size_log2);
        const auto& shn = enc.cdf_shadow(row, n);
        const int c0 = shn[0];
        const int cnt = shn[static_cast<std::size_t>(n) - 1];
        write_symbol_adaptive(enc, row, symbol_length(size_log2),
                              static_cast<int>(node.type));
        ptrange(enc, mi_row, mi_col, size_log2, 0,
                static_cast<int>(node.type), idx, c0, cnt);
    }

    auto children = make_children(node);
    for (auto& child : children) {
        if (child.w_log2 == child.h_log2 && child.w_log2 >= 3) {
            child = write_partition_tree(enc, cdf, ctx, child.row, child.col,
                                         child.w_log2, chooser, leaf_writer);
        } else {
            ctx.update(child.row, child.col, child.w_log2, child.h_log2);
        }
        node.children.push_back(std::move(child));
    }
    // PARTITION_NONE 且尺寸 >= 16x16：该节点本身就是编码块，不再有子划分符号。
    if (node.children.empty() && node.type == PartitionType::None &&
        size_log2 >= 4) {
        ctx.update(mi_row, mi_col, size_log2, size_log2);
        if (leaf_writer) leaf_writer(node);
    }
    return node;
}

PartitionNode read_partition_tree(RangeDecoder& dec, PartitionCdf cdf,
                                  PartitionContext& ctx, int mi_row, int mi_col,
                                  int size_log2) {
    PartitionNode node{mi_row, mi_col, size_log2, size_log2,
                       PartitionType::None, {}};
    if (size_log2 <= 3) {
        if (cdf) {
            const int idx = ctx.index(mi_row, mi_col, 3);
            const unsigned tc = dec.trace_c();
            const unsigned tr = dec.trace_range();
            node.type = static_cast<PartitionType>(
                read_symbol_adaptive(dec, cdf[4][idx & 3], 4));
            pdectrace(mi_row, mi_col, size_log2, idx, static_cast<int>(node.type),
                      tc, tr);
        }
        ctx.update(mi_row, mi_col, size_log2, size_log2);
        return node;
    }
    const int hmi = 1 << (size_log2 - 3);
    const bool has_rows = mi_row + hmi < ctx.frame_mi_rows;
    const bool has_cols = mi_col + hmi < ctx.frame_mi_cols;
    const int idx = ctx.index(mi_row, mi_col, size_log2);
    const int bl = std::clamp(7 - size_log2, 0, 4);
    const std::uint16_t* row = cdf[bl][idx & 3];

    if (!has_rows && !has_cols) {
        node.type = PartitionType::Split;
        const PartitionNode child =
            read_partition_tree(dec, cdf, ctx, mi_row, mi_col, size_log2 - 1);
        node.children.push_back(child);
        return node;
    } else if (!has_rows) {
        const auto c = gather_vert_alike(row, size_log2);
        const unsigned tc = dec.trace_c();
        const unsigned tr = dec.trace_range();
        node.type = read_symbol_adaptive(dec, c.data(), 2) == 0
                        ? PartitionType::Horizontal
                        : PartitionType::Split;
        pdectrace(mi_row, mi_col, size_log2, idx, static_cast<int>(node.type), tc,
                  tr);
    } else if (!has_cols) {
        const auto c = gather_horz_alike(row, size_log2);
        const unsigned tc = dec.trace_c();
        const unsigned tr = dec.trace_range();
        node.type = read_symbol_adaptive(dec, c.data(), 2) == 0
                        ? PartitionType::Vertical
                        : PartitionType::Split;
        pdectrace(mi_row, mi_col, size_log2, idx, static_cast<int>(node.type), tc,
                  tr);
    } else {
        const unsigned tc = dec.trace_c();
        const unsigned tr = dec.trace_range();
        node.type = static_cast<PartitionType>(
            read_symbol_adaptive(dec, row, symbol_length(size_log2)));
        pdectrace(mi_row, mi_col, size_log2, idx, static_cast<int>(node.type), tc,
                  tr);
    }

    if (node.children.empty() && node.type == PartitionType::None &&
        size_log2 >= 4)
        ctx.update(mi_row, mi_col, size_log2, size_log2);
    auto children = make_children(node);
    for (auto& child : children) {
        if (child.w_log2 == child.h_log2 && child.w_log2 >= 3) {
            child = read_partition_tree(dec, cdf, ctx, child.row, child.col,
                                        child.w_log2);
        } else {
            ctx.update(child.row, child.col, child.w_log2, child.h_log2);
        }
        node.children.push_back(std::move(child));
    }
    return node;
}

}  // namespace termchart::media::encoder::av1
