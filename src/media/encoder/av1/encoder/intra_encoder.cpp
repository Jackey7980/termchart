// intra_encoder.cpp —— 真实帧内编码主循环。
//
// 每个 16x16 划分单元做两轮决策：
//   ① SPLIT（四个 8x8 子块）：逐块在 13 个基础帧内模式里做 RDO ——
//      预测 → 残差 → 正向 DCT8 → 量化 → 反量化 + 反 DCT8 → 重建；
//      代价 = 真实重建像素的 SSD + λ × 区间编码器实测比特数（非幅值近似）。
//   ② NONE（单个 16x16 块、skip=1、纯预测）：与四个子块代价之和比较。
// 邻居上下文（上/左的模式与 skip）按 4x4 粒度记录，编码顺序与
// write_tile_group_intra_frame 的树遍历完全一致（超块内按 z 序走 16x16 单元）。
#include "intra_encoder.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <utility>
#include <vector>

#include "../bitstream/tile_group.hpp"
#include "../predict/intra_predict.hpp"
#include "../transform/quant.hpp"
#include "../transform/transform_2d.hpp"

namespace termchart::media::encoder::av1 {

namespace {

constexpr int kMi = 4;        // 上下文粒度（4x4）
constexpr int kAlign = 64;    // 缓冲区对齐到完整超块
constexpr int kBoundary = 8;  // 有效编码网格对齐（AV1 的 mi 网格上限）
constexpr int kBlock = 8;     // 亮度变换块边长
constexpr int kUnit = 16;     // 划分单元边长

constexpr int kModeDc = 0;
constexpr int kModeSmooth = 9;  // SMOOTH_PRED..SMOOTH_H_PRED = 9..11

inline int round_div(int num, int den) {
    return num >= 0 ? (num + den / 2) / den : -((-num + den / 2) / den);
}

inline std::uint8_t clip_u8(int v) {
    return static_cast<std::uint8_t>(v < 0 ? 0 : (v > 255 ? 255 : v));
}

// libaom get_intra_edge_filter_type：上/左邻居属于 SMOOTH 族时边界滤波类型取 1。
inline bool is_smooth_mode(int mode) {
    return mode == kModeSmooth || mode == kModeSmooth + 1 || mode == kModeSmooth + 2;
}

// ---------------------------------------------------------------- 邻居上下文
struct SideCtx {
    int mi_rows = 1;
    int mi_cols = 1;
    std::vector<std::uint8_t> mode;  // 覆盖该 4x4 的块 y_mode
    std::vector<std::uint8_t> skip;  // 覆盖该 4x4 的块 skip 标志
    std::vector<std::uint8_t> done;  // 该 4x4 是否已经重建完（判断邻居能不能读）

    void init(int rows, int cols) {
        mi_rows = std::max(rows, 1);
        mi_cols = std::max(cols, 1);
        const std::size_t n = static_cast<std::size_t>(mi_rows) * static_cast<std::size_t>(mi_cols);
        mode.assign(n, kModeDc);
        skip.assign(n, 0);
        done.assign(n, 0);
    }

    std::size_t idx(int col, int row) const {
        return static_cast<std::size_t>(row) * static_cast<std::size_t>(mi_cols) +
               static_cast<std::size_t>(col);
    }

    int mode_above(int col, int row) const {
        return row > 0 ? static_cast<int>(mode[idx(col, row - 1)]) : kModeDc;
    }
    int mode_left(int col, int row) const {
        return col > 0 ? static_cast<int>(mode[idx(col - 1, row)]) : kModeDc;
    }
    int skip_above(int col, int row) const {
        return row > 0 ? static_cast<int>(skip[idx(col, row - 1)]) : 0;
    }
    int skip_left(int col, int row) const {
        return col > 0 ? static_cast<int>(skip[idx(col - 1, row)]) : 0;
    }

    void commit(int x, int y, int w, int h, int y_mode, int skip_flag) {
        const int c0 = x / kMi, r0 = y / kMi;
        for (int r = r0; r < r0 + h / kMi; ++r) {
            for (int c = c0; c < c0 + w / kMi; ++c) {
                if (c >= mi_cols || r >= mi_rows) continue;
                mode[idx(c, r)] = static_cast<std::uint8_t>(y_mode);
                skip[idx(c, r)] = static_cast<std::uint8_t>(skip_flag);
                done[idx(c, r)] = 1;
            }
        }
    }
};

// 一块方形区域的上下文快照（在 NONE 与 SPLIT 之间来回切换用）。N 是 4x4 格边长：
// 16x16 单元用 4、32x32 用 8。越界的格子只做安全索引，不进快照。
template <int N>
struct RegionSnapshot {
    int c0 = 0;
    int r0 = 0;
    std::array<std::uint8_t, N * N> mode{};
    std::array<std::uint8_t, N * N> skip{};
    std::array<std::uint8_t, N * N> done{};

    static RegionSnapshot take(const SideCtx& ctx, int x, int y) {
        RegionSnapshot s;
        s.c0 = x / kMi;
        s.r0 = y / kMi;
        for (int r = 0; r < N; ++r) {
            for (int c = 0; c < N; ++c) {
                const std::size_t i = static_cast<std::size_t>(r * N + c);
                const int cc = s.c0 + c, rr = s.r0 + r;
                if (cc < 0 || rr < 0 || cc >= ctx.mi_cols || rr >= ctx.mi_rows) continue;
                s.mode[i] = ctx.mode[ctx.idx(cc, rr)];
                s.skip[i] = ctx.skip[ctx.idx(cc, rr)];
                s.done[i] = ctx.done[ctx.idx(cc, rr)];
            }
        }
        return s;
    }

    void restore(SideCtx& ctx) const {
        for (int r = 0; r < N; ++r) {
            for (int c = 0; c < N; ++c) {
                const std::size_t i = static_cast<std::size_t>(r * N + c);
                const int cc = c0 + c, rr = r0 + r;
                if (cc < 0 || rr < 0 || cc >= ctx.mi_cols || rr >= ctx.mi_rows) continue;
                ctx.mode[ctx.idx(cc, rr)] = mode[i];
                ctx.skip[ctx.idx(cc, rr)] = skip[i];
            }
        }
    }
};

using CellSnapshot = RegionSnapshot<4>;  // 16x16 单元
using QuadSnapshot = RegionSnapshot<8>;  // 32x32 象限

// ---------------------------------------------------------------- 预测样本
// 直接指向重建平面：above 沿行连续，left 按平面 stride 逐行下行（与已验证的
// 8x16 帧内路径完全一致的取法）。
IntraSamples make_samples(const std::uint8_t* plane, int stride, int x, int y, int w, int h,
                          bool have_above, bool have_left, bool have_above_right,
                          bool have_below_left = false) {
    IntraSamples s;
    if (have_above) {
        s.above = plane + static_cast<std::size_t>(y - 1) * static_cast<std::size_t>(stride) +
                  static_cast<std::size_t>(x);
        s.num_above = w;
        s.num_above_right = have_above_right ? w : -1;
    }
    if (have_left) {
        s.left = plane + static_cast<std::size_t>(y) * static_cast<std::size_t>(stride) +
                 static_cast<std::size_t>(x - 1);
        s.left_stride = stride;
        s.num_left = h;
        // Z3 的延伸左边界：下面那块解码顺序确实更晚，但只在"确实还没解码"时才不能读。
        // 以前一律写 -1，等于把能用的真样本丢掉去复制 last，D203 因此整块分叉。
        s.num_below_left = have_below_left ? h : -1;
    }
    if (have_above && have_left)
        s.corner = plane[static_cast<std::size_t>(y - 1) * static_cast<std::size_t>(stride) +
                         static_cast<std::size_t>(x - 1)];
    return s;
}

// 一块矩形区域是不是「已经重建完」。
// 以前这里按 by/bx 猜：右上块只要 by==0 就当可用。16x16 单元按 z 序遍历时这是错的 ——
// 单元 (1,1) 的上邻行紧挨着单元 (2,0)，而 (2,0) 要等 (1,1) 那个 32x32 象限整个走完才解码，
// 于是编码端把还没重建的样本（缓冲区里是 0）当成真值参与方向预测，
// 解码端按规范判成"不可用"去复制 last。症状：只有 Z1/Z3 两条延伸边界的方向模式分叉，
// 预测里冒出一条斜的假梯度，而 SMOOTH 族、Z2、DC/V/H 全部干净。
bool region_done(const SideCtx& ctx, int x, int y, int w, int h, int frame_w, int frame_h) {
    if (x < 0 || y < 0 || x + w > frame_w || y + h > frame_h) return false;
    for (int r = y / kMi; r < (y + h + kMi - 1) / kMi; ++r) {
        for (int c = x / kMi; c < (x + w + kMi - 1) / kMi; ++c) {
            if (c >= ctx.mi_cols || r >= ctx.mi_rows) return false;
            if (!ctx.done[ctx.idx(c, r)]) return false;
        }
    }
    return true;
}

// ---------------------------------------------------------------- 量化
Residual8x8 quantize(const std::int16_t* fwd, QuantSteps q) {
    Residual8x8 res;
    res.qm_y = 15;  // 中性量化矩阵（帧头 using_qmatrix 的平铺项）
    for (int rc = 0; rc < 64; ++rc) {
        const int col = rc >> 3, row = rc & 7;
        const int step = rc == 0 ? q.dc : q.ac;
        const int c = fwd[row * 8 + col];
        const int mag = std::min((std::abs(c) + step / 2) / step, 32767);
        res.coeff[static_cast<std::size_t>(rc)] = static_cast<std::int16_t>(c < 0 ? -mag : mag);
    }
    return res;
}

bool residual_is_zero(const Residual8x8& r) {
    for (const auto c : r.coeff) {
        if (c != 0) return false;
    }
    return true;
}

// ---------------------------------------------------------------- 公共上下文
struct EncCommon {
    const PlaneFrame420* src = nullptr;
    const PlaneFrame420* rec = nullptr;
    int stride = 0;
    int frame_w = 0;
    int frame_h = 0;
    QuantSteps q{};
    int lambda = 1;
    int base_q_idx = 100;
    bool prediction_only = false;
};

// 一块色度重建相对源平面的 SSD。色度在 4:2:0 下是半尺寸平面，坐标按色度格算。
// 之所以要把它算进 RDO：色度预测只有 DC_PRED，块越大越追不上彩色渐变，
// 而"大块 vs 四小块"这个选择原来只比亮度 SSE，等于默认色度白送的
// ——海报帧上色度从 59 dB 掉到 34 dB 就是这么来的。
template <int N>
std::int64_t chroma_sse(const EncCommon& enc, int cx, int cy, int plane,
                        const std::array<std::uint8_t, N * N>& recon) {
    const int cw = enc.stride / 2;
    const std::uint8_t* src_plane = plane == 0 ? enc.src->u.data() : enc.src->v.data();
    std::int64_t sse = 0;
    for (int r = 0; r < N; ++r) {
        for (int c = 0; c < N; ++c) {
            const int d = static_cast<int>(src_plane[static_cast<std::size_t>(cy + r) *
                                                         static_cast<std::size_t>(cw) +
                                                     static_cast<std::size_t>(cx + c)]) -
                          static_cast<int>(recon[static_cast<std::size_t>(r * N + c)]);
            sse += static_cast<std::int64_t>(d) * d;
        }
    }
    return sse;
}

// ---------------------------------------------------------------- 8x8 决策
struct LumaChoice {
    std::int64_t cost = std::numeric_limits<std::int64_t>::max();
    std::int64_t sse = 0;
    BlockMode8x8 mode;
    Residual8x8 residual;
    int skip = 1;
    std::array<std::uint8_t, 64> recon{};
};

LumaChoice eval_luma_mode(const EncCommon& enc, const SideCtx& ctx, int px, int py, int bx,
                          int by, int mode) {
    const int x = px + bx, y = py + by;
    const bool have_above = y > 0;
    const bool have_left = x > 0;
    // 右上 8 个样本（row y-1, x+8..x+16）和左下 8 个样本（col x-1, y+8..y+16）
    // 能不能读，只看那两块 4x4 重建了没有，不再拿 z 序位置猜。
    const bool have_tr =
        have_above && region_done(ctx, x + kBlock, y - 1, kBlock, 1, enc.frame_w, enc.frame_h);
    const bool have_bl =
        have_left && region_done(ctx, x - 1, y + kBlock, 1, kBlock, enc.frame_w, enc.frame_h);

    const int above_raw = ctx.mode_above(x / kMi, y / kMi);
    const int left_raw = ctx.mode_left(x / kMi, y / kMi);

    IntraPredictParams p;
    p.mode = mode;
    p.width = kBlock;
    p.height = kBlock;
    p.plane = 0;
    p.neighbor_smooth = (have_above && is_smooth_mode(above_raw)) ||
                        (have_left && is_smooth_mode(left_raw));

    const IntraSamples s = make_samples(enc.rec->y.data(), enc.stride, x, y, kBlock, kBlock,
                                        have_above, have_left, have_tr, have_bl);

    std::array<std::uint8_t, 64> pred{};
    predict_intra(s, p, pred.data(), kBlock);


    std::array<std::int32_t, 64> src_buf{};
    std::array<std::int32_t, 64> residual{};
    for (int r = 0; r < kBlock; ++r) {
        for (int c = 0; c < kBlock; ++c) {
            const std::size_t i = static_cast<std::size_t>(r * kBlock + c);
            src_buf[i] = enc.src->y[static_cast<std::size_t>(y + r) *
                                       static_cast<std::size_t>(enc.stride) +
                                       static_cast<std::size_t>(x) + static_cast<std::size_t>(c)];
            residual[i] = src_buf[i] - pred[i];
        }
    }

    std::int16_t fwd[64];
    av1_forward_transform_2d(residual.data(), fwd, kBlock, kBlock, Av1Transform1d::Dct,
                             Av1Transform1d::Dct);

    if (std::getenv("TERMCHART_AV1_STATS") && x < 16 && y < 16) {
        int rmax = 0, fmax = 0;
        std::int64_t rabs = 0;
        for (int i = 0; i < 64; ++i) {
            rmax = std::max(rmax, std::abs(residual[static_cast<std::size_t>(i)]));
            rabs += std::abs(residual[static_cast<std::size_t>(i)]);
            fmax = std::max(fmax, std::abs(static_cast<int>(fwd[i])));
        }
        std::fprintf(stderr,
                     "AV1RES x=%d y=%d m=%d dc=%d ac=%d rmax=%d rabs=%lld fmax=%d src0=%d pred0=%d\n",
                     x, y, mode, enc.q.dc, enc.q.ac, rmax, static_cast<long long>(rabs), fmax,
                     src_buf[0], static_cast<int>(pred[0]));
    }
    LumaChoice choice;
    choice.mode.y_mode = mode;
    choice.mode.uv_mode = kModeDc;
    choice.residual = quantize(fwd, enc.q);
    choice.skip = residual_is_zero(choice.residual) ? 1 : 0;
    if (enc.prediction_only) {
        choice.residual = Residual8x8{};
        choice.skip = 1;
    }

    const auto signal = av1_intra_residual_signal_8x8(choice.residual, enc.base_q_idx);
    std::int64_t sse = 0;
    for (int i = 0; i < 64; ++i) {
        const int rec_val = choice.skip
                                ? static_cast<int>(pred[static_cast<std::size_t>(i)])
                                : clip_u8(static_cast<int>(pred[static_cast<std::size_t>(i)]) +
                                          signal[static_cast<std::size_t>(i)]);
        choice.recon[static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(rec_val);
        const std::int64_t d = static_cast<std::int64_t>(
            src_buf[static_cast<std::size_t>(i)] - rec_val);
        sse += d * d;
    }
    choice.sse = sse;

    const int skip_ctx = ctx.skip_above(x / kMi, y / kMi) + ctx.skip_left(x / kMi, y / kMi);
    const std::size_t bytes = av1_measure_block_bytes(
        choice.mode, av1_intra_mode_context(above_raw), av1_intra_mode_context(left_raw), skip_ctx,
        choice.skip, choice.residual);
    choice.cost = sse + enc.lambda * static_cast<std::int64_t>(bytes) * 8;
    return choice;
}

// ---------------------------------------------------------------- 4x4 色度
// 定点 IDCT4，系数取自 dav1d inv_dct4_1d_internal_c 的 tx64=0 分支
// （即 AV1 规范 7.13.3 的 IDCT4，含 1/2^12 与 1/2^8 两段缩放）。
void idct4_exact(const std::int32_t* in, std::int32_t* out) {
    const int in0 = in[0], in1 = in[1], in2 = in[2], in3 = in[3];
    const int t0 = ((in0 + in2) * 181 + 128) >> 8;
    const int t1 = ((in0 - in2) * 181 + 128) >> 8;
    const int t2 = ((in1 * 1567 - in3 * (3784 - 4096) + 2048) >> 12) - in3;
    const int t3 = ((in1 * (3784 - 4096) + in3 * 1567 + 2048) >> 12) + in1;
    out[0] = t0 + t3;
    out[1] = t1 + t2;
    out[2] = t1 - t2;
    out[3] = t0 - t3;
}

// 反量化 + 二维 IDCT4。移位节奏按 dav1d 的 inv_txfm_fn84( , 4, 4, 0)：
// 4x4 那一档 shift = 0，两遍之间不做舍入，只有最后收尾 (x+8)>>4。
// [以前抄的是 8x8 的节奏：inv_txfm_fn84( , 8, 8, 1) 才在两遍之间 (x+1)>>1，
//  照抄过来等于把色度残差幅度砍成一半。解码端症状：整片色度往 128 拉回，
//  4x4 块内是常值偏移（U 平均差 28、V 32，越大越偏），亮度因为确实是 8x8
//  所以一直 0 差，看着像"只有色度坏了"。]
std::array<std::int32_t, 16> chroma_signal_4x4(const Residual8x8& residual, QuantSteps q) {
    std::int32_t coef[16], tmp[16];
    for (int rc = 0; rc < 16; ++rc) {
        const int col = rc >> 2, row = rc & 3;
        const int dq = rc == 0 ? q.dc : q.ac;
        coef[row * 4 + col] = static_cast<std::int32_t>(residual.coeff[static_cast<std::size_t>(rc)]) * dq;
    }
    for (int y = 0; y < 4; ++y) idct4_exact(&coef[y * 4], &tmp[y * 4]);
    // 4x4 的中间一级不移位（shift=0、rnd=0）：dav1d 对 4 点这一档就是这么走的。
    std::int32_t col4[4], out_col[4];
    for (int x = 0; x < 4; ++x) {
        for (int y = 0; y < 4; ++y) col4[y] = tmp[y * 4 + x];
        idct4_exact(col4, out_col);
        for (int y = 0; y < 4; ++y) tmp[y * 4 + x] = out_col[y];
    }
    std::array<std::int32_t, 16> signal{};
    for (int i = 0; i < 16; ++i) signal[static_cast<std::size_t>(i)] = (tmp[i] + 8) >> 4;
    return signal;
}

struct ChromaChoice {
    Residual8x8 residual;
    int skip = 1;
    std::array<std::uint8_t, 16> recon{};
};

// 4:2:0 色度块（4x4）。plane: 0 = U, 1 = V。
// 预测恒为 DC_PRED（与 uv_mode 的默认写法一致），量化/重建与亮度同口径。
// luma_skip：所在亮度块已选 skip。AV1 的 skip 是对整个块（三个平面）生效的，
// 亮度 skip=1 时码流里不会再有任一平面的残差，色度必须跟着全零。
// [以前这里不看亮度 skip，色度自己按 DC 残差重建：编码端画面上少了一截
//  残差，解码端按 skip 拿到纯预测值，色度整块偏（4x4 块内常值偏差，
//  越靠下越偏，256 起步就能看到 U 通道一块块跳）。]
ChromaChoice eval_chroma_4x4(const EncCommon& enc, int cx, int cy, int plane,
                             bool luma_skip = false) {
    const int cw = enc.stride / 2;
    const bool have_above = cy > 0;
    const bool have_left = cx > 0;

    const std::uint8_t* src_plane = plane == 0 ? enc.src->u.data() : enc.src->v.data();
    // make_samples 只读邻居样本，但形参非 const；rec 本身在编码期不被这里改写。
    std::uint8_t* rec_plane = const_cast<std::uint8_t*>(
        plane == 0 ? enc.rec->u.data() : enc.rec->v.data());

    IntraPredictParams p;
    p.mode = kModeDc;
    p.width = 4;
    p.height = 4;
    p.plane = 1;

    const IntraSamples s = make_samples(rec_plane, cw, cx, cy, 4, 4, have_above, have_left, false);
    std::array<std::uint8_t, 16> pred{};
    predict_intra(s, p, pred.data(), 4);

    std::array<std::int32_t, 16> res{};
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            const std::size_t i = static_cast<std::size_t>(r * 4 + c);
            res[i] = static_cast<int>(src_plane[static_cast<std::size_t>(cy + r) *
                                                    static_cast<std::size_t>(cw) +
                                                static_cast<std::size_t>(cx + c)]) -
                     static_cast<int>(pred[i]);
        }
    }


    std::int16_t fwd[16];
    av1_forward_transform_2d(res.data(), fwd, 4, 4, Av1Transform1d::Dct, Av1Transform1d::Dct);

    ChromaChoice out;
    out.residual.qm_y = 15;
    for (int rc = 0; rc < 16; ++rc) {
        const int col = rc >> 2, row = rc & 3;
        const int step = rc == 0 ? enc.q.dc : enc.q.ac;
        const int c = fwd[row * 4 + col];
        const int mag = std::min((std::abs(c) + step / 2) / step, 32767);
        out.residual.coeff[static_cast<std::size_t>(rc)] =
            static_cast<std::int16_t>(c < 0 ? -mag : mag);
    }

    // 色度 AC 也要发：只发 DC 时每个 4x4 块只能有一个平均色，彩块边缘追不上，
    // 解码出来就是一块块红绿斑（4:2:0 上尤其明显，看着像降画质）。
    // 码流侧写的是完整 eob/token（write_residual_uv 的通用分支），重建走同一个
    // 反量化 + IDCT4，两边口径本来就一致，所以这里不再清零 AC。
    if (luma_skip) out.residual = Residual8x8{};
    bool zero = true;
    for (int i = 0; i < 16; ++i) zero = zero && (out.residual.coeff[static_cast<std::size_t>(i)] == 0);
    out.skip = zero ? 1 : 0;
    if (enc.prediction_only) {
        out.residual = Residual8x8{};
        out.skip = 1;
    }

    const auto sig = chroma_signal_4x4(out.residual, enc.q);
    for (int i = 0; i < 16; ++i) {
        out.recon[static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(
            clip_u8(out.skip ? static_cast<int>(pred[static_cast<std::size_t>(i)])
                             : static_cast<int>(pred[static_cast<std::size_t>(i)]) +
                                   static_cast<int>(sig[static_cast<std::size_t>(i)])));
    }
    return out;
}

// 13 个基础帧内模式（angle_delta=0 全部有解码端逐像素对齐验证）。

constexpr std::array<int, 13> kLumaModes = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};

// 16x16 大块候选：跳过 DC_PRED（规范不允许 16x16 用 DC 而无 filter intra 标记），
// 同时天然避开「上边界未重建时向帧外取样本」的边角情况。
constexpr std::array<int, 12> kUnit16Modes = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};

// ---------------------------------------------------------------- 16x16 决策
// 16x16 块在 TX_MODE_LARGEST 下一个变换块就盖住整块，所以亮度是 16x16 一份
// 残差、色度各 8x8 一份。这里必须算真残差：以前只有 SSE 加一个"假定 skip=1"
// 的字节数，代价里根本没有变换层开销，于是 16x16 永远赢不了四个 8x8，
// 这一档等于没开。
struct Unit16Choice {
    std::int64_t cost = std::numeric_limits<std::int64_t>::max();
    std::int64_t sse = 0;
    int y_mode = kUnit16Modes[0];
    Residual16x16 residual;
    Residual8x8 residual_u;
    Residual8x8 residual_v;
    int skip = 1;
    std::array<std::uint8_t, 256> recon{};
    std::array<std::uint8_t, 64> recon_u{};
    std::array<std::uint8_t, 64> recon_v{};
};

// 方形块的量化：与 quantize() 同口径——系数按列主序存（idx = col * N + row），
// DC 用 dc 步长、AC 用 ac 步长，四舍五入靠 +step/2。
template <int N>
std::array<std::int16_t, N * N> quantize_square(const std::int16_t* fwd, QuantSteps q) {
    std::array<std::int16_t, N * N> out{};
    for (int rc = 0; rc < N * N; ++rc) {
        const int col = rc / N, row = rc % N;
        const int step = rc == 0 ? q.dc : q.ac;
        const int c = fwd[row * N + col];
        const int mag = std::min((std::abs(c) + step / 2) / step, 32767);
        out[static_cast<std::size_t>(rc)] = static_cast<std::int16_t>(c < 0 ? -mag : mag);
    }
    return out;
}

// 全零判断：模板按容器走，16x16 / 8x8 的 coeff 数组都能直接传。
template <class CoeffArray>
bool coeffs_all_zero(const CoeffArray& c) {
    for (const auto v : c) {
        if (v != 0) return false;
    }
    return true;
}

// 色度 8x8（16x16 亮度块对应的色度块）：DC_PRED + 一个 8x8 变换块。
// 与 4x4 色度同一条口径：亮度 skip 只说明亮度不用补，色度自己判断要不要补。
struct Chroma8Choice {
    Residual8x8 residual;
    int skip = 1;
    std::array<std::uint8_t, 64> recon{};
};

Chroma8Choice eval_chroma_8x8(const EncCommon& enc, int cx, int cy, int plane,
                              bool luma_skip) {
    const int cw = enc.stride / 2;
    const bool have_above = cy > 0;
    const bool have_left = cx > 0;

    const std::uint8_t* src_plane = plane == 0 ? enc.src->u.data() : enc.src->v.data();
    std::uint8_t* rec_plane = const_cast<std::uint8_t*>(
        plane == 0 ? enc.rec->u.data() : enc.rec->v.data());

    IntraPredictParams p;
    p.mode = kModeDc;
    p.width = 8;
    p.height = 8;
    p.plane = 1;

    const IntraSamples s = make_samples(rec_plane, cw, cx, cy, 8, 8, have_above, have_left, false);
    std::array<std::uint8_t, 64> pred{};
    predict_intra(s, p, pred.data(), 8);

    std::array<std::int32_t, 64> res{};
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            const std::size_t i = static_cast<std::size_t>(r * 8 + c);
            res[i] = static_cast<int>(src_plane[static_cast<std::size_t>(cy + r) *
                                                    static_cast<std::size_t>(cw) +
                                                static_cast<std::size_t>(cx + c)]) -
                     static_cast<int>(pred[i]);
        }
    }
    std::int16_t fwd[64];
    av1_forward_transform_2d(res.data(), fwd, 8, 8, Av1Transform1d::Dct, Av1Transform1d::Dct);

    Chroma8Choice out;
    out.residual.qm_y = 15;
    if (std::getenv("TC_NOUV8")) { out.skip = 1; for (int i=0;i<64;++i) out.recon[i]=pred[i]; return out; }
    out.residual = quantize(fwd, enc.q);
    if (luma_skip) out.residual = Residual8x8{};
    out.skip = residual_is_zero(out.residual) ? 1 : 0;
    if (enc.prediction_only) {
        out.residual = Residual8x8{};
        out.skip = 1;
    }

    const auto sig = out.skip ? std::array<std::int32_t, 64>{}
                              : av1_intra_residual_signal_8x8_chroma(out.residual,
                                                                    enc.base_q_idx);
    for (int i = 0; i < 64; ++i) {
        out.recon[static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(clip_u8(
            static_cast<int>(pred[static_cast<std::size_t>(i)]) +
            (out.skip ? 0 : static_cast<int>(sig[static_cast<std::size_t>(i)]))));
    }
    return out;
}

// ---------------------------------------------------------------- 32x32 决策
// 32x32 块在 TX_MODE_LARGEST 下亮度是一个 32x32 变换块（1024 项，扫描只走
// 左上 32x32），色度在 4:2:0 下各是一个 16x16 变换块。亮度照 16x16 那一套算
// 真残差 + 真重建；色度仍是 DC_PRED 同口径。
struct Chroma16Choice {
    Residual16x16 residual;
    int skip = 1;
    std::array<std::uint8_t, 256> recon{};
};

// 色度 16x16（32x32 亮度块对应的色度块）。luma_skip 只说明亮度不用补，
// 色度自己判断要不要补——和 4x4 / 8x8 两档同一条规则。
Chroma16Choice eval_chroma_16x16(const EncCommon& enc, int cx, int cy, int plane,
                                 bool luma_skip) {
    const int cw = enc.stride / 2;
    const bool have_above = cy > 0;
    const bool have_left = cx > 0;

    const std::uint8_t* src_plane = plane == 0 ? enc.src->u.data() : enc.src->v.data();
    std::uint8_t* rec_plane = const_cast<std::uint8_t*>(
        plane == 0 ? enc.rec->u.data() : enc.rec->v.data());

    IntraPredictParams p;
    p.mode = kModeDc;
    p.width = 16;
    p.height = 16;
    p.plane = 1;

    const IntraSamples s = make_samples(rec_plane, cw, cx, cy, 16, 16, have_above, have_left,
                                        false);
    std::array<std::uint8_t, 256> pred{};
    predict_intra(s, p, pred.data(), 16);

    std::array<std::int32_t, 256> res{};
    for (int r = 0; r < 16; ++r) {
        for (int c = 0; c < 16; ++c) {
            const std::size_t i = static_cast<std::size_t>(r * 16 + c);
            res[i] = static_cast<int>(src_plane[static_cast<std::size_t>(cy + r) *
                                                    static_cast<std::size_t>(cw) +
                                                static_cast<std::size_t>(cx + c)]) -
                     static_cast<int>(pred[i]);
        }
    }
    std::int16_t fwd[256];
    av1_forward_transform_2d(res.data(), fwd, 16, 16, Av1Transform1d::Dct, Av1Transform1d::Dct);

    Chroma16Choice out;
    out.residual.coeff = quantize_square<16>(fwd, enc.q);
    if (luma_skip) out.residual = Residual16x16{};
    out.skip = coeffs_all_zero(out.residual.coeff) ? 1 : 0;
    if (enc.prediction_only) {
        out.residual = Residual16x16{};
        out.skip = 1;
    }

    const auto sig = out.skip
                         ? std::array<std::int32_t, 256>{}
                         : av1_intra_residual_signal_16x16(out.residual, enc.base_q_idx);
    for (int i = 0; i < 256; ++i) {
        out.recon[static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(clip_u8(
            static_cast<int>(pred[static_cast<std::size_t>(i)]) +
            (out.skip ? 0 : static_cast<int>(sig[static_cast<std::size_t>(i)]))));
    }
    return out;
}

struct Unit32Choice {
    std::int64_t cost = std::numeric_limits<std::int64_t>::max();
    std::int64_t sse = 0;
    int y_mode = kUnit16Modes[0];
    Residual32x32 residual;
    Residual16x16 residual_u;
    Residual16x16 residual_v;
    int skip = 1;
    std::array<std::uint8_t, 1024> recon{};
    std::array<std::uint8_t, 256> recon_u{};
    std::array<std::uint8_t, 256> recon_v{};
};

Unit32Choice eval_unit32(const EncCommon& enc, const SideCtx& ctx, int px, int py) {
    constexpr int kUnit32 = 32;
    const bool have_above = py > 0;
    const bool have_left = px > 0;
    // 右上 32 个样本、左下 32 个样本能不能读，只看那两块 4x4 重建了没有。
    // 这和 16x16 那一档是同一条判断（region_done），不是按 z 序位置猜。
    const bool have_tr = have_above && region_done(ctx, px + kUnit32, py - 1, kUnit32, 1,
                                                   enc.frame_w, enc.frame_h);
    const bool have_bl = have_left && region_done(ctx, px - 1, py + kUnit32, 1, kUnit32,
                                                  enc.frame_w, enc.frame_h);

    const int above_raw = ctx.mode_above(px / kMi, py / kMi);
    const int left_raw = ctx.mode_left(px / kMi, py / kMi);
    const int skip_ctx = ctx.skip_above(px / kMi, py / kMi) + ctx.skip_left(px / kMi, py / kMi);

    const IntraSamples s = make_samples(enc.rec->y.data(), enc.stride, px, py, kUnit32, kUnit32,
                                        have_above, have_left, have_tr, have_bl);

    Unit32Choice best;
    // 和 16x16 一样跳过 DC_PRED：32x32 的 DC 会多读一个 filter_intra 符号
    // （dav1d 的 use_filter_intra[bs - BS_32x32] 下标 0），本仓那一行还没接，
    // 剔掉 DC 就是剔掉这条风险；实际海报类画面 DC 也不是最优。
    for (const int mode : kUnit16Modes) {
        IntraPredictParams p;
        p.mode = mode;
        p.width = kUnit32;
        p.height = kUnit32;
        p.plane = 0;
        p.neighbor_smooth = (have_above && is_smooth_mode(above_raw)) ||
                            (have_left && is_smooth_mode(left_raw));

        std::array<std::uint8_t, 1024> pred{};
        predict_intra(s, p, pred.data(), kUnit32);

        std::array<std::int32_t, 1024> residual{};
        for (int r = 0; r < kUnit32; ++r) {
            for (int c = 0; c < kUnit32; ++c) {
                const std::size_t i = static_cast<std::size_t>(r * kUnit32 + c);
                residual[i] = static_cast<std::int32_t>(
                                  enc.src->y[static_cast<std::size_t>(py + r) *
                                                 static_cast<std::size_t>(enc.stride) +
                                             static_cast<std::size_t>(px) +
                                             static_cast<std::size_t>(c)]) -
                              static_cast<std::int32_t>(pred[i]);
            }
        }

        // 正向变换的中间移位按 max(w,h) 走档：32x32 和 16x16 都是 2（见
        // av1_forward_transform_2d 的说明），和 32x32 的 IDCT32 收尾档一一对上。
        std::int16_t fwd[1024];
        av1_forward_transform_2d(residual.data(), fwd, kUnit32, kUnit32, Av1Transform1d::Dct,
                                 Av1Transform1d::Dct);
        const auto qc = quantize_square<32>(fwd, enc.q);

        Residual32x32 res;
        res.coeff = qc;
        bool zero = coeffs_all_zero(qc);
        if (enc.prediction_only) {
            res = Residual32x32{};
            zero = true;
        }

        const auto signal = zero ? std::array<std::int32_t, 1024>{}
                                 : av1_intra_residual_signal_32x32(res, enc.base_q_idx);
        std::int64_t sse = 0;
        std::array<std::uint8_t, 1024> recon{};
        for (int i = 0; i < kUnit32 * kUnit32; ++i) {
            const int rec_val = clip_u8(static_cast<int>(pred[static_cast<std::size_t>(i)]) +
                                        (zero ? 0 : static_cast<int>(signal[static_cast<std::size_t>(i)])));
            recon[static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(rec_val);
            const std::int64_t d = static_cast<std::int64_t>(
                enc.src->y[static_cast<std::size_t>(py + i / kUnit32) *
                               static_cast<std::size_t>(enc.stride) +
                           static_cast<std::size_t>(px) + static_cast<std::size_t>(i % kUnit32)]) -
                                   rec_val;
            sse += d * d;
        }

        BlockMode8x8 m;
        m.y_mode = mode;
        m.uv_mode = kModeDc;
        const std::size_t bytes = av1_measure_unit32_bytes(
            m, av1_intra_mode_context(above_raw), av1_intra_mode_context(left_raw), skip_ctx,
            zero ? 1 : 0, res, Residual16x16{}, Residual16x16{}, enc.base_q_idx);
        const std::int64_t cost = sse + enc.lambda * static_cast<std::int64_t>(bytes) * 8;
        if (cost < best.cost) {
            best.cost = cost;
            best.sse = sse;
            best.y_mode = mode;
            best.residual = res;
            best.skip = zero ? 1 : 0;
            best.recon = recon;
        }
    }

    // 色度跟着亮度定：skip 是三平面共享的，亮度没残差而色度有时 skip 必须留 0。
    const Chroma16Choice cu = eval_chroma_16x16(enc, px / 2, py / 2, 0, best.skip != 0);
    const Chroma16Choice cv = eval_chroma_16x16(enc, px / 2, py / 2, 1, best.skip != 0);
    best.residual_u = cu.residual;
    best.residual_v = cv.residual;
    best.recon_u = cu.recon;
    best.recon_v = cv.recon;
    if (best.skip != 0 && !(cu.skip && cv.skip)) best.skip = 0;

    BlockMode8x8 m;
    m.y_mode = best.y_mode;
    m.uv_mode = kModeDc;
    const std::size_t bytes = av1_measure_unit32_bytes(
        m, av1_intra_mode_context(above_raw), av1_intra_mode_context(left_raw), skip_ctx,
        best.skip, best.residual, best.residual_u, best.residual_v, enc.base_q_idx);
    // 口径和 16x16 那一档一致：代价里的 SSE 亮度 + 色度，色度用各自的重建算。
    best.cost = best.sse + enc.lambda * static_cast<std::int64_t>(bytes) * 8;
    best.cost += 4 * (chroma_sse<16>(enc, px / 2, py / 2, 0, best.recon_u) +
                      chroma_sse<16>(enc, px / 2, py / 2, 1, best.recon_v));
    return best;
}

Unit16Choice eval_unit16(const EncCommon& enc, const SideCtx& ctx, int px, int py) {
    const bool have_above = py > 0;
    const bool have_left = px > 0;
    const bool have_tr =
        have_above && region_done(ctx, px + kUnit, py - 1, kUnit, 1, enc.frame_w, enc.frame_h);
    // 左下延伸：z3（D203）要往下读 h+w-1 个左列样本，越过块底那一段来自左下角。
    // 以前一律按"没有"处理，等于把真样本丢掉去复制最后一行，D203 的整个右下三角
    // 都变成一块平的 116，而解码端按分区树顺序看左下角早就重建完了，读的是真值：
    // 结果编码端残差按平预测算、解码端按斜坡预测加，差出一块 35 的暗角。
    const bool have_bl =
        have_left && region_done(ctx, px - 1, py + kUnit, 1, kUnit, enc.frame_w, enc.frame_h);

    const int above_raw = ctx.mode_above(px / kMi, py / kMi);
    const int left_raw = ctx.mode_left(px / kMi, py / kMi);
    const int skip_ctx = ctx.skip_above(px / kMi, py / kMi) + ctx.skip_left(px / kMi, py / kMi);

    const IntraSamples s = make_samples(enc.rec->y.data(), enc.stride, px, py, kUnit, kUnit,
                                        have_above, have_left, have_tr, have_bl);

    Unit16Choice best;
    for (const int mode : kUnit16Modes) {
        IntraPredictParams p;
        p.mode = mode;
        p.width = kUnit;
        p.height = kUnit;
        p.plane = 0;
        p.neighbor_smooth = (have_above && is_smooth_mode(above_raw)) ||
                            (have_left && is_smooth_mode(left_raw));

        std::array<std::uint8_t, 256> pred{};
        predict_intra(s, p, pred.data(), kUnit);

        std::array<std::int32_t, 256> residual{};
        for (int r = 0; r < kUnit; ++r) {
            for (int c = 0; c < kUnit; ++c) {
                const std::size_t i = static_cast<std::size_t>(r * kUnit + c);
                residual[i] = static_cast<std::int32_t>(
                                  enc.src->y[static_cast<std::size_t>(py + r) *
                                                 static_cast<std::size_t>(enc.stride) +
                                             static_cast<std::size_t>(px) +
                                             static_cast<std::size_t>(c)]) -
                              static_cast<std::int32_t>(pred[i]);
            }
        }

        // 正向变换的中间移位跟着尺寸换档（16x16 是 2），否则量化步长的物理
        // 含义变了：同一档 q，16x16 的系数会小一半，画面整片发糊。
        std::int16_t fwd[256];
        av1_forward_transform_2d(residual.data(), fwd, kUnit, kUnit, Av1Transform1d::Dct,
                                 Av1Transform1d::Dct);
        const auto qc = quantize_square<16>(fwd, enc.q);

        Residual16x16 res;
        res.coeff = qc;
        bool zero = coeffs_all_zero(qc);
        if (enc.prediction_only) {
            res = Residual16x16{};
            zero = true;
        }

        const auto signal =
            zero ? std::array<std::int32_t, 256>{}
                 : av1_intra_residual_signal_16x16(res, enc.base_q_idx);
        std::int64_t sse = 0;
        std::array<std::uint8_t, 256> recon{};
        for (int i = 0; i < kUnit * kUnit; ++i) {
            const int rec_val = clip_u8(static_cast<int>(pred[static_cast<std::size_t>(i)]) +
                                        (zero ? 0 : static_cast<int>(signal[static_cast<std::size_t>(i)])));
            recon[static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(rec_val);
            const std::int64_t d = static_cast<std::int64_t>(
                enc.src->y[static_cast<std::size_t>(py + i / kUnit) *
                               static_cast<std::size_t>(enc.stride) +
                           static_cast<std::size_t>(px) + static_cast<std::size_t>(i % kUnit)]) -
                                   rec_val;
            sse += d * d;
        }

        BlockMode8x8 m;
        m.y_mode = mode;
        m.uv_mode = kModeDc;
        const std::size_t bytes = av1_measure_unit16_bytes(
            m, av1_intra_mode_context(above_raw), av1_intra_mode_context(left_raw), skip_ctx,
            zero ? 1 : 0, res, Residual8x8{}, Residual8x8{}, enc.base_q_idx);
        const std::int64_t cost = sse + enc.lambda * static_cast<std::int64_t>(bytes) * 8;
        if (cost < best.cost) {
            best.cost = cost;
            best.sse = sse;
            best.y_mode = mode;
            best.residual = res;
            best.skip = zero ? 1 : 0;
            best.recon = recon;
        }
    }

    // 亮度模式定下来之后才算色度：skip 是三平面共享的，得先知道两边有没有
    // 残差才能定。色度有残差而亮度没有时 skip 必须留 0（码流里亮度发
    // txb_skip=1、色度照常发系数，规范允许）。
    const Chroma8Choice cu = eval_chroma_8x8(enc, px / 2, py / 2, 0, best.skip != 0);
    const Chroma8Choice cv = eval_chroma_8x8(enc, px / 2, py / 2, 1, best.skip != 0);
    best.residual_u = cu.residual;
    best.residual_v = cv.residual;
    best.recon_u = cu.recon;
    best.recon_v = cv.recon;
    if (best.skip != 0 && !(cu.skip && cv.skip)) best.skip = 0;

    BlockMode8x8 m;
    m.y_mode = best.y_mode;
    m.uv_mode = kModeDc;
    const std::size_t bytes = av1_measure_unit16_bytes(
        m, av1_intra_mode_context(above_raw), av1_intra_mode_context(left_raw), skip_ctx,
        best.skip, best.residual, best.residual_u, best.residual_v, enc.base_q_idx);
    // 代价里不含模式/残差以外的东西：sse 是亮度真实失真，色度失真交给下面
    // 的整块比较（SPLIT 那边的 cost 也只有亮度 SSE，两边口径一致）。
    best.cost = best.sse + enc.lambda * static_cast<std::int64_t>(bytes) * 8;
    // 色度失真也要进代价，两边（NONE / SPLIT）口径一致才可比。
    // 色度平面只有 1/4 样本量：同样的逐样本误差，SSD 天然只有亮度那边的 1/4。
    // 乘 4 之后「每样本权重相等」，色度才和亮度一样被 RDO 当真；不乘的话
    // 大块省下来的字节永远比色度那点失真划算，色度一路掉 20 dB。
    best.cost += 4 * (chroma_sse<8>(enc, px / 2, py / 2, 0, best.recon_u) +
                      chroma_sse<8>(enc, px / 2, py / 2, 1, best.recon_v));
    if (std::getenv("TC_U16")) {
        int nz = 0;
        for (const auto c : best.residual.coeff) nz += (c != 0);
        std::fprintf(stderr, "U16 px=%d py=%d mode=%d skip=%d nz=%d dc=%d\n", px, py,
                     best.y_mode, best.skip, nz, (int)best.residual.coeff[0]);
    }
    return best;
}

// ---------------------------------------------------------------- 重建回写
void write_plane(std::uint8_t* plane, int stride, int x, int y, int w, int h,
                 const std::uint8_t* src) {
    for (int r = 0; r < h; ++r) {
        for (int c = 0; c < w; ++c) {
            plane[static_cast<std::size_t>(y + r) * static_cast<std::size_t>(stride) +
                  static_cast<std::size_t>(x) + static_cast<std::size_t>(c)] =
                src[static_cast<std::size_t>(r * w + c)];
        }
    }
}

// 色度恒为 DC_PRED：4:2:0 下 4x4（SPLIT 子块）或 8x8（16x16 块）。
void write_chroma_dc(std::uint8_t* plane, int stride, int cx, int cy, int w, int h) {
    const IntraSamples s = make_samples(plane, stride, cx, cy, w, h, cy > 0, cx > 0, false);
    IntraPredictParams p;
    p.mode = kModeDc;
    p.width = w;
    p.height = h;
    p.plane = 1;
    std::array<std::uint8_t, 64> tmp{};
    predict_intra(s, p, tmp.data(), w);
    write_plane(plane, stride, cx, cy, w, h, tmp.data());
}

}  // namespace

// ---------------------------------------------------------------- 位图 → 4:2:0
PlaneFrame420 bitmap_to_yuv420(const Bitmap& bitmap) {
    PlaneFrame420 frame;
    frame.width = static_cast<int>(bitmap.width());
    frame.height = static_cast<int>(bitmap.height());
    if (frame.width <= 0 || frame.height <= 0) return frame;

    const int w = frame.width, h = frame.height;
    const int cw = frame.chroma_width(), ch = frame.chroma_height();
    frame.y.assign(static_cast<std::size_t>(w) * static_cast<std::size_t>(h), 0);
    frame.u.assign(static_cast<std::size_t>(cw) * static_cast<std::size_t>(ch), 128);
    frame.v.assign(frame.u.size(), 128);

    for (int row = 0; row < h; ++row) {
        for (int col = 0; col < w; ++col) {
            const std::uint32_t x = static_cast<std::uint32_t>(col);
            const std::uint32_t y = static_cast<std::uint32_t>(row);
            const int r = static_cast<int>(bitmap.at(x, y, 0));
            const int g = static_cast<int>(bitmap.at(x, y, 1));
            const int b = static_cast<int>(bitmap.at(x, y, 2));
            // 限幅 BT.601（16..235 / 16..240）：序列头里写的是 color_range=0，
            // 转换就必须按限幅算。以前这里套的是 JPEG 那套满幅系数（Y=0.299R…），
            // 码流声明限幅、像素却按满幅给，播放器按限幅还原时整帧发灰、
            // 高光被压：对源图 RGB 只有 25.9 dB，改成限幅后 32 dB 上下。
            frame.y[static_cast<std::size_t>(row) * static_cast<std::size_t>(w) +
                    static_cast<std::size_t>(col)] =
                clip_u8(16 + round_div(66 * r + 129 * g + 25 * b, 256));
        }
    }

    for (int cy = 0; cy < ch; ++cy) {
        for (int cx = 0; cx < cw; ++cx) {
            int sr = 0, sg = 0, sb = 0, n = 0;
            for (int dy = 0; dy < 2; ++dy) {
                for (int dx = 0; dx < 2; ++dx) {
                    const int x = cx * 2 + dx, y = cy * 2 + dy;
                    if (x >= w || y >= h) continue;
                    const std::uint32_t ux = static_cast<std::uint32_t>(x);
                    const std::uint32_t uy = static_cast<std::uint32_t>(y);
                    sr += static_cast<int>(bitmap.at(ux, uy, 0));
                    sg += static_cast<int>(bitmap.at(ux, uy, 1));
                    sb += static_cast<int>(bitmap.at(ux, uy, 2));
                    ++n;
                }
            }
            if (n == 0) continue;
            const int r = round_div(sr, n), g = round_div(sg, n), b = round_div(sb, n);
            frame.u[static_cast<std::size_t>(cy) * static_cast<std::size_t>(cw) +
                    static_cast<std::size_t>(cx)] =
                clip_u8(128 + round_div(-38 * r - 74 * g + 112 * b, 256));
            frame.v[static_cast<std::size_t>(cy) * static_cast<std::size_t>(cw) +
                    static_cast<std::size_t>(cx)] =
                clip_u8(128 + round_div(112 * r - 94 * g - 18 * b, 256));
        }
    }
    return frame;
}

// ---------------------------------------------------------------- 编码主循环
IntraEncodeResult encode_intra_frame(const PlaneFrame420& input,
                                     const IntraEncodeOptions& options,
                                     CdfShadowStore* adapt) {
    IntraEncodeResult result;
    const int in_w = input.width, in_h = input.height;
    if (in_w < kBlock || in_h < kBlock) return result;
    if (input.y.size() < static_cast<std::size_t>(in_w) * static_cast<std::size_t>(in_h))
        return result;

    if (std::getenv("TERMCHART_AV1_TRACE"))
        std::fprintf(stderr, "=== FRAMEBEGIN intra ===\n");

    // 缓冲区按 64x64 超块对齐（便于超块遍历与复用 stride），但**有效编码网格**
    // 只到 8 像素对齐：AV1 的 mi 网格由 frame_width 推出（mi_cols = 2*((w+7)>>3)），
    // 越过 mi 边界的块在解码端直接返回、不读任何符号，因此编码端也必须只编码到
    // 8 对齐边界；对齐多出的像素用边缘复制填充，解码端会照常重建、再按真实尺寸裁剪。
    const int ew = (in_w + kBoundary - 1) / kBoundary * kBoundary;
    const int eh = (in_h + kBoundary - 1) / kBoundary * kBoundary;
    const int pw = (in_w + kAlign - 1) / kAlign * kAlign;
    const int ph = (in_h + kAlign - 1) / kAlign * kAlign;
    const int cw = pw / 2, ch = ph / 2;

    PlaneFrame420 src;
    src.width = pw;
    src.height = ph;
    src.y.assign(static_cast<std::size_t>(pw) * static_cast<std::size_t>(ph), 0);
    for (int y = 0; y < ph; ++y) {
        for (int x = 0; x < pw; ++x) {
            const int sx = std::min(x, in_w - 1), sy = std::min(y, in_h - 1);
            src.y[static_cast<std::size_t>(y) * static_cast<std::size_t>(pw) +
                  static_cast<std::size_t>(x)] =
                input.y[static_cast<std::size_t>(sy) * static_cast<std::size_t>(in_w) +
                        static_cast<std::size_t>(sx)];
        }
    }

    const int in_cw = input.chroma_width(), in_ch = input.chroma_height();
    src.u.assign(static_cast<std::size_t>(cw) * static_cast<std::size_t>(ch), 128);
    src.v.assign(src.u.size(), 128);
    const bool have_chroma =
        in_cw > 0 && in_ch > 0 &&
        input.u.size() >= static_cast<std::size_t>(in_cw) * static_cast<std::size_t>(in_ch) &&
        input.v.size() == input.u.size();
    if (have_chroma) {
        for (int y = 0; y < ch; ++y) {
            for (int x = 0; x < cw; ++x) {
                const int sx = std::min(x, in_cw - 1), sy = std::min(y, in_ch - 1);
                const std::size_t si = static_cast<std::size_t>(sy) *
                                           static_cast<std::size_t>(in_cw) +
                                       static_cast<std::size_t>(sx);
                src.u[static_cast<std::size_t>(y) * static_cast<std::size_t>(cw) +
                      static_cast<std::size_t>(x)] = input.u[si];
                src.v[static_cast<std::size_t>(y) * static_cast<std::size_t>(cw) +
                      static_cast<std::size_t>(x)] = input.v[si];
            }
        }
    }

    PlaneFrame420 rec;
    rec.width = pw;
    rec.height = ph;
    rec.y.assign(static_cast<std::size_t>(pw) * static_cast<std::size_t>(ph), 0);
    rec.u.assign(static_cast<std::size_t>(cw) * static_cast<std::size_t>(ch), 128);
    rec.v.assign(rec.u.size(), 128);

    const QuantSteps q = quant_steps_from_qindex(options.base_q_idx);
    EncCommon enc;
    enc.src = &src;
    enc.rec = &rec;
    enc.stride = pw;
    enc.frame_w = ew;
    enc.frame_h = eh;
    enc.q = q;
    enc.lambda = std::max(1, (q.ac * q.ac) / std::max(1, options.lambda_div));
    enc.base_q_idx = options.base_q_idx;
    enc.prediction_only = options.prediction_only;

    const int units_x = (ew + kUnit - 1) / kUnit;
    const int units_y = (eh + kUnit - 1) / kUnit;
    IntraFramePlan plan;
    plan.width = ew;
    plan.height = eh;
    plan.split16.assign(static_cast<std::size_t>(units_x) * static_cast<std::size_t>(units_y), 1);
    plan.mode16.assign(plan.split16.size(), BlockMode8x8{});
    plan.blocks16.assign(plan.split16.size(), std::array<FrameBlock8x8, 4>{});
    // 16x16 NONE 那一条的载荷：和 split16 同长度、同索引。
    plan.skip16.assign(plan.split16.size(), 1);
    plan.res16.assign(plan.split16.size(), Residual16x16{});
    plan.res16_u.assign(plan.split16.size(), Residual8x8{});
    plan.res16_v.assign(plan.split16.size(), Residual8x8{});
    // 32x32 那一层的载荷：索引按 ceil(w/32)*ceil(h/32)。默认 split32=1（全切），
    // 这样即使一个都没选，码流也和以前逐字节相同。
    const int units32_x = (ew + 31) / 32;
    const int units32_y = (eh + 31) / 32;
    const std::size_t unit32_count =
        static_cast<std::size_t>(units32_x) * static_cast<std::size_t>(units32_y);
    plan.split32.assign(unit32_count, 1);
    plan.mode32.assign(unit32_count, BlockMode8x8{});
    plan.skip32.assign(unit32_count, 1);
    plan.res32.assign(unit32_count, Residual32x32{});
    plan.res32_u.assign(unit32_count, Residual16x16{});
    plan.res32_v.assign(unit32_count, Residual16x16{});

    // 上下文网格按单元网格向上取整成 4x4 粒度，保证边界单元做快照时不会越界；
    // 多出来的虚拟格只用于安全索引，commit 写入它们不影响真实 mi 上下文。
    SideCtx ctx;
    ctx.init(units_y * (kUnit / kMi), units_x * (kUnit / kMi));

    // 一个 16x16 单元的两轮决策：四个 8x8 子块（SPLIT）vs 单个 16x16 块（NONE），
    // 返回选中方案的代价（供上层和整块 32x32 比）。
    const auto process_unit = [&](int px, int py) -> std::int64_t {
        const bool unit_full = (px + kUnit <= ew) && (py + kUnit <= eh);
        const std::size_t unit =
            static_cast<std::size_t>(py / kUnit) * static_cast<std::size_t>(units_x) +
            static_cast<std::size_t>(px / kUnit);

        const CellSnapshot snap = CellSnapshot::take(ctx, px, py);

        // ① SPLIT：四个 8x8 子块按 z 序，上下文随实际解码顺序推进。
        // 越界子块在解码端根本不存在（mi 网格外不读符号），跳过。
        std::array<FrameBlock8x8, 4> blocks{};
        std::int64_t split_cost = 0;
        for (int k = 0; k < 4; ++k) {
            const int bx = (k & 1) * kBlock, by = (k >> 1) * kBlock;
            const int x = px + bx, y = py + by;
            if (x >= ew || y >= eh) continue;

            LumaChoice best;
            if (options.rdo_mode) {
                for (const int mode : kLumaModes) {
                    const LumaChoice c = eval_luma_mode(enc, ctx, px, py, bx, by, mode);
                    if (c.cost < best.cost) best = c;
                }
            } else {
                best = eval_luma_mode(enc, ctx, px, py, bx, by, kModeSmooth);
            }

            blocks[static_cast<std::size_t>(k)].mode = best.mode;
            blocks[static_cast<std::size_t>(k)].residual = best.residual;
            split_cost += best.cost;

            write_plane(rec.y.data(), pw, x, y, kBlock, kBlock, best.recon.data());
            // 色度先按"也许有话要说"去算，不跟随亮度 skip。
            // AV1 的 skip 是整块三平面共享的，但"亮度量化成零"不等于
            // "色度也不用补"：色度只有 DC 预测，局部彩色渐变追不上就得
            // 靠残差修。跟着亮度 skip 一起扔掉之后，漂移没人修。
            // [以前亮度 skip 直接把色度残差清零，症状是亮部暗部都干净，
            //  只有彩色渐变区一片一片偏色：海报帧色度 U 30 dB、误差最大 44,
            //  而关掉 rdo 走全 SMOOTH 时反而是 51 dB —— 看着像"rdo 伤色度"。]
            const ChromaChoice cu = eval_chroma_4x4(enc, x / 2, y / 2, 0, false);
            const ChromaChoice cv = eval_chroma_4x4(enc, x / 2, y / 2, 1, false);
            // 亮度没残差、色度有：skip 必须留 0。码流里亮度那个 txb
            // 写 txb_skip=1（全零），色度 txb 照常写系数，规范允许。
            if (best.skip && !(cu.skip && cv.skip)) best.skip = 0;
            // skip 定下来之后才回写 plan：码流里的 skip 符号和这里必须是同一个
            // 值。以前先写 skip 再算色度，翻过来的 skip 没进码流，解码端按
            // skip=1 处理整块（不读色度 txb），色度从第一个块起就整条错位。
            blocks[static_cast<std::size_t>(k)].skip = best.skip;
            write_plane(rec.u.data(), cw, x / 2, y / 2, 4, 4, cu.recon.data());
            write_plane(rec.v.data(), cw, x / 2, y / 2, 4, 4, cv.recon.data());
            blocks[static_cast<std::size_t>(k)].residual_u = cu.residual;
            blocks[static_cast<std::size_t>(k)].residual_v = cv.residual;
            // SPLIT 这一侧的色度失真也计入：4x4 色度块在这里，NONE 那边是
            // 8x8 一块，块越大 DC 预测越追不上彩色渐变，不算就永远偏向大块。
            split_cost += 4 * (chroma_sse<4>(enc, x / 2, y / 2, 0, cu.recon) +
                               chroma_sse<4>(enc, x / 2, y / 2, 1, cv.recon));
            ctx.commit(x, y, kBlock, kBlock, best.mode.y_mode, best.skip);
        }

        // 16x16 的 PARTITION_NONE 在 TX_MODE_LARGEST 下就是一个 16x16 变换块
        // + 色度两个 8x8，残差语法、重建、上下文都已按 dav1d 的 get_skip_ctx /
        // get_dc_sign_ctx 补齐，可以直接由 RDO 决定要不要用。
        if (options.rdo_partition && unit_full) {
            // ② NONE：上下文回到单元起点，再评估单个 16x16 块
            snap.restore(ctx);
            const Unit16Choice u = eval_unit16(enc, ctx, px, py);
            if (std::getenv("TERMCHART_AV1_STATS") && px < 32 && py < 32)
                std::fprintf(stderr,
                             "AV1COST px=%d py=%d split=%lld none=%lld split_skip=%d%d%d%d none_skip=%d\n",
                             px, py, static_cast<long long>(split_cost),
                             static_cast<long long>(u.cost), blocks[0].skip, blocks[1].skip,
                             blocks[2].skip, blocks[3].skip, u.skip);
            if (u.cost < split_cost) {
                plan.split16[unit] = 0;
                BlockMode8x8 m;
                m.y_mode = u.y_mode;
                m.uv_mode = kModeDc;
                plan.mode16[unit] = m;
                plan.skip16[unit] = static_cast<std::uint8_t>(u.skip);
                plan.res16[unit] = u.residual;
                plan.res16_u[unit] = u.residual_u;
                plan.res16_v[unit] = u.residual_v;
                if (std::getenv("TC_U16B"))
                    std::fprintf(stderr, "U16B px=%d py=%d mode=%d skip=%d\n", px, py,
                                 (int)u.y_mode, (int)u.skip);
                write_plane(rec.y.data(), pw, px, py, kUnit, kUnit, u.recon.data());
                write_plane(rec.u.data(), cw, px / 2, py / 2, 8, 8, u.recon_u.data());
                write_plane(rec.v.data(), cw, px / 2, py / 2, 8, 8, u.recon_v.data());
                ctx.commit(px, py, kUnit, kUnit, u.y_mode, u.skip);
                return u.cost;
            }
        }

        // 保留 SPLIT：把四个子块重新提交回上下文章
        snap.restore(ctx);
        for (int k = 0; k < 4; ++k) {
            const int bx = (k & 1) * kBlock, by = (k >> 1) * kBlock;
            ctx.commit(px + bx, py + by, kBlock, kBlock,
                       blocks[static_cast<std::size_t>(k)].mode.y_mode,
                       blocks[static_cast<std::size_t>(k)].skip);
        }
        plan.split16[unit] = 1;
        plan.blocks16[unit] = blocks;
        return split_cost;
    };

    // 遍历顺序必须与 write_tile_group_intra_frame 一致：超块光栅 → 32x32 象限
    // → 16x16 单元，各自按 (0,0)/(1,0)/(0,1)/(1,1) 的 z 序。象限的四个单元走完
    // 之后再回头比一次整块 32x32：赢了就把整个象限的三平面重建换成 32x32 那一份。
    for (int sb_y = 0; sb_y < eh; sb_y += 64) {
        for (int sb_x = 0; sb_x < ew; sb_x += 64) {
            for (int qy = 0; qy < 2; ++qy) {
                for (int qx = 0; qx < 2; ++qx) {
                    const int px32 = sb_x + qx * 32;
                    const int py32 = sb_y + qy * 32;
                    // 最后一个不完整超块的下半/右半象限，左上角可能已经越过
                    // 有效网格（eh 只 8 对齐，而超块按 64 步进）。这一格在 mi
                    // 网格里不存在，既不能 take 快照也不能写 split32：
                    // 否则 u32 = (py32/32)*units32_x + px32/32 会越过
                    // units32_count 个元素（[以前 eh=1420/1424 时最后一行
                    // 写出 1 字节堆越界，glibc 报 double free or corruption]）。
                    if (px32 >= ew || py32 >= eh) continue;
                    const std::size_t u32 =
                        static_cast<std::size_t>(py32 / 32) *
                            static_cast<std::size_t>(units32_x) +
                        static_cast<std::size_t>(px32 / 32);
                    const QuadSnapshot pre = QuadSnapshot::take(ctx, px32, py32);
                    std::int64_t split32_cost = 0;
                    for (int uy = 0; uy < 2; ++uy) {
                        for (int ux = 0; ux < 2; ++ux) {
                            const int px = px32 + ux * kUnit;
                            const int py = py32 + uy * kUnit;
                            if (px >= ew || py >= eh) continue;  // 整个单元越过 mi 边界
                            split32_cost += process_unit(px, py);
                        }
                    }

                    // 整块 32x32 只在整个象限都落在有效网格里时才评估：越界的话
                    // 解码端按 mi 边界把 NONE 夹成 SPLIT，计划和码流就对不上。
                    const bool quad_full = (px32 + 32 <= ew) && (py32 + 32 <= eh);
                    static const bool no32 = std::getenv("TERMCHART_AV1_NO32") != nullptr;
                    if (!(options.rdo_partition && quad_full) || no32) {
                        plan.split32[u32] = 1;
                        continue;
                    }

                    const QuadSnapshot post = QuadSnapshot::take(ctx, px32, py32);
                    pre.restore(ctx);
                    const Unit32Choice u = eval_unit32(enc, ctx, px32, py32);
                    if (std::getenv("TERMCHART_AV1_STATS") && px32 < 64 && py32 < 64)
                        std::fprintf(stderr, "AV1COST32 px=%d py=%d split=%lld none=%lld\n",
                                     px32, py32, static_cast<long long>(split32_cost),
                                     static_cast<long long>(u.cost));
                    if (u.cost < split32_cost ||
                        std::getenv("TC_FORCE32") != nullptr) {
                        plan.split32[u32] = 0;
                        if (std::getenv("TC_U32B"))
                            std::fprintf(stderr, "U32B px=%d py=%d mode=%d skip=%d sse=%lld\n",
                                         px32, py32, u.y_mode, u.skip,
                                         static_cast<long long>(u.sse));
                        BlockMode8x8 m;
                        m.y_mode = u.y_mode;
                        m.uv_mode = kModeDc;
                        plan.mode32[u32] = m;
                        plan.skip32[u32] = static_cast<std::uint8_t>(u.skip);
                        plan.res32[u32] = u.residual;
                        plan.res32_u[u32] = u.residual_u;
                        plan.res32_v[u32] = u.residual_v;
                        write_plane(rec.y.data(), pw, px32, py32, 32, 32, u.recon.data());
                        write_plane(rec.u.data(), cw, px32 / 2, py32 / 2, 16, 16,
                                    u.recon_u.data());
                        write_plane(rec.v.data(), cw, px32 / 2, py32 / 2, 16, 16,
                                    u.recon_v.data());
                        ctx.commit(px32, py32, 32, 32, u.y_mode, u.skip);
                    } else {
                        post.restore(ctx);
                        plan.split32[u32] = 1;
                    }
                }
            }
        }
    }

    result.recon = std::move(rec);
    if (std::getenv("TERMCHART_AV1_TRACE"))
        std::fprintf(stderr, "=== FINALBEGIN intra ===\n");
    result.tile_data =
        write_tile_group_intra_frame(plan, adapt, options.base_q_idx);
    if (const char* dbg = std::getenv("TERMCHART_AV1_STATS")) {
        (void)dbg;
        int skips = 0, total = 0, maxmag = 0;
        for (const auto& unit_blocks : plan.blocks16) {
            for (const auto& b : unit_blocks) {
                ++total;
                skips += b.skip;
                for (auto v : b.residual.coeff) maxmag = std::max(maxmag, std::abs(v));
            }
        }
        std::fprintf(stderr, "AV1PLAN skips=%d/%d maxmag=%d units=%zu\n", skips, total,
                     maxmag, plan.blocks16.size());
    }
    return result;
}

}  // namespace termchart::media::encoder::av1
