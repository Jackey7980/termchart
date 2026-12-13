// inter_encoder.cpp —— AV1 阶段八：INTER 帧块级编码主循环。
//
// 决策循环与 intra_encoder 的 16x16 网格一致：64x64 超块 z 序 → 16x16 单元
// → 四个 8x8 子块。每子块：
//   ① ME：整像素全搜索（av1_me_search_8x8）→ 亚像素 refine（1/2 → 1/4 →
//      1/8 样点，解码端同构 MC 的 SSD）；
//   ② RDO：skip+GLOBALMV（MV 恒零、无残差）与 NEWMV(mv)+残差 两个候选，
//      代价 = 重建 SSD + λ × av1_measure_inter_block_bytes 实测比特；
//   ③ 决策写入 plan，块重建写入输出平面（后续块的 ME 与邻居上下文可见）。
// MVP/DRL/上下文由 av1_derive_inter_block_syntax 按 dav1d refmvs 子集推导。
#include "inter_encoder.hpp"

#include <cstdlib>  // std::abs（Emscripten libc++ 不通过 <cmath> 间接提供）

#include <algorithm>
#include <array>
#include <cstdio>
#include <limits>
#include <vector>

#include "../rdo/rdo.hpp"
#include "../transform/quant.hpp"
#include "../transform/transform_2d.hpp"

namespace termchart::media::encoder::av1 {

namespace {

constexpr int kAlign = 64;  // 帧对齐到完整超块
constexpr int kBlock = 8;   // 亮度变换块边长

inline std::uint8_t clip_u8(int v) {
    return static_cast<std::uint8_t>(v < 0 ? 0 : (v > 255 ? 255 : v));
}

// 与 intra_encoder 相同的均匀量化（含中性量化矩阵标记）。
Residual8x8 quantize_coeffs(const std::int16_t* fwd, QuantSteps q) {
    Residual8x8 res;
    res.qm_y = 15;
    for (int rc = 0; rc < 64; ++rc) {
        const int col = rc >> 3, row = rc & 7;
        const int step = rc == 0 ? q.dc : q.ac;
        const int c = fwd[row * 8 + col];
        const int mag = std::min((std::abs(c) + step / 2) / step, 32767);
        res.coeff[static_cast<std::size_t>(rc)] =
            static_cast<std::int16_t>(c < 0 ? -mag : mag);
    }
    return res;
}

void mc_luma(const PlaneFrame420& ref, int pw, int ph, int x, int y, int mv_x,
             int mv_y, InterpFilter filter, std::array<std::uint8_t, 64>& pred) {
    inter_predict_block(ref.y.data(), pw, pw, ph, pred.data(), 8, 8, 8, mv_x,
                        mv_y, filter);
}

void mc_chroma(const PlaneFrame420& ref, int cw, int ch, int x, int y, int mv_x,
               int mv_y, InterpFilter filter, std::array<std::uint8_t, 16>& u,
               std::array<std::uint8_t, 16>& v) {
    // 相位函数的 x0/y0 是相对 ref 指针起点的坐标。必须传「块位置 + MV 整数
    // 部分」的绝对坐标而不是偏移 ref 指针：偏移后 clamp_coord 的边界仍是
    // 整幅平面，右下角块会越过缓冲区尾部读到别的平面（重建色度出现垃圾值）。
    const int cx = (mv_x >> 4) + x;
    const int cy = (mv_y >> 4) + y;
    const int px = mv_x & 15, py = mv_y & 15;
    inter_predict_block_phase(ref.u.data(), cw, cw, ch, u.data(), 4, 4, 4,
                              cx, cy, px, py, filter, true, true);
    inter_predict_block_phase(ref.v.data(), cw, cw, ch, v.data(), 4, 4, 4,
                              cx, cy, px, py, filter, true, true);
}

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

}  // namespace

PlaneFrame420 reconstruct_inter_frame(const PlaneFrame420& ref_rec,
                                      const InterFramePlan& plan,
                                      int base_q_idx, InterpFilter filter) {
    PlaneFrame420 out;
    const int pw = plan.width, ph = plan.height;
    if (pw <= 0 || ph <= 0 || (pw & 15) || (ph & 15)) return out;
    out.width = pw;
    out.height = ph;
    const int cw = pw / 2, ch = ph / 2;
    out.y.assign(static_cast<std::size_t>(pw) * static_cast<std::size_t>(ph), 128);
    out.u.assign(static_cast<std::size_t>(cw) * static_cast<std::size_t>(ch), 128);
    out.v.assign(out.u.size(), 128);
    if (ref_rec.y.size() < out.y.size() || plan.blocks16.empty()) return out;

    const int units_x = pw >> 4;
    for (int uy = 0; uy < (ph >> 4); ++uy) {
        for (int ux = 0; ux < units_x; ++ux) {
            const std::size_t unit =
                static_cast<std::size_t>(uy) * static_cast<std::size_t>(units_x) +
                static_cast<std::size_t>(ux);
            if (unit >= plan.blocks16.size()) return out;
            for (int k = 0; k < 4; ++k) {
                const int bx = (k & 1) * kBlock, by = (k >> 1) * kBlock;
                const int x = ux * 16 + bx, y = uy * 16 + by;
                const InterFrameBlock& blk =
                    plan.blocks16[unit][static_cast<std::size_t>(k)];
                const int mv_x = blk.skip ? 0 : blk.mv_x;
                const int mv_y = blk.skip ? 0 : blk.mv_y;
                std::array<std::uint8_t, 64> pred{};
                mc_luma(ref_rec, pw, ph, x, y, mv_x, mv_y, filter, pred);
                if (!blk.skip) {
                    const auto signal =
                        av1_intra_residual_signal_8x8(blk.residual, base_q_idx);
                    for (int i = 0; i < 64; ++i) {
                        pred[static_cast<std::size_t>(i)] =
                            clip_u8(static_cast<int>(pred[static_cast<std::size_t>(i)]) +
                                    signal[static_cast<std::size_t>(i)]);
                    }
                }
                write_plane(out.y.data(), pw, x, y, kBlock, kBlock, pred.data());
                std::array<std::uint8_t, 16> cu{}, cv{};
                mc_chroma(ref_rec, cw, ch, x / 2, y / 2, mv_x, mv_y, filter, cu, cv);
                for (int r = 0; r < 4; ++r) {
                    for (int c = 0; c < 4; ++c) {
                        const std::size_t ci =
                            static_cast<std::size_t>((y / 2 + r) * cw + (x / 2 + c));
                        out.u[ci] = cu[static_cast<std::size_t>(r * 4 + c)];
                        out.v[ci] = cv[static_cast<std::size_t>(r * 4 + c)];
                    }
                }
            }
        }
    }
    return out;
}

InterEncodeResult encode_inter_frame(const PlaneFrame420& src_in,
                                     const PlaneFrame420& ref_rec,
                                     const InterEncodeOptions& options,
                                     CdfShadowStore* adapt) {
    InterEncodeResult result;
    const int in_w = src_in.width, in_h = src_in.height;
    if (in_w <= 0 || in_h <= 0 || ref_rec.width != in_w || ref_rec.height != in_h)
        return result;
    if (src_in.y.size() < static_cast<std::size_t>(in_w) * static_cast<std::size_t>(in_h))
        return result;
    if (ref_rec.y.size() < static_cast<std::size_t>(in_w) * static_cast<std::size_t>(in_h))
        return result;

    if (std::getenv("TERMCHART_AV1_TRACE"))
        std::fprintf(stderr, "=== FRAMEBEGIN inter ===\n");

    // 对齐到完整 64x64 超块（解码端对越界块仍读符号，网格必须铺满）。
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
                src_in.y[static_cast<std::size_t>(sy) * static_cast<std::size_t>(in_w) +
                         static_cast<std::size_t>(sx)];
        }
    }
    const int in_cw = src_in.chroma_width(), in_ch = src_in.chroma_height();
    src.u.assign(static_cast<std::size_t>(cw) * static_cast<std::size_t>(ch), 128);
    src.v.assign(src.u.size(), 128);
    const bool have_chroma =
        in_cw > 0 && in_ch > 0 &&
        src_in.u.size() >= static_cast<std::size_t>(in_cw) * static_cast<std::size_t>(in_ch) &&
        src_in.v.size() == src_in.u.size();
    if (have_chroma) {
        for (int y = 0; y < ch; ++y) {
            for (int x = 0; x < cw; ++x) {
                const int sx = std::min(x, in_cw - 1), sy = std::min(y, in_ch - 1);
                const std::size_t si = static_cast<std::size_t>(sy) *
                                           static_cast<std::size_t>(in_cw) +
                                       static_cast<std::size_t>(sx);
                src.u[static_cast<std::size_t>(y) * static_cast<std::size_t>(cw) +
                      static_cast<std::size_t>(x)] = src_in.u[si];
                src.v[static_cast<std::size_t>(y) * static_cast<std::size_t>(cw) +
                      static_cast<std::size_t>(x)] = src_in.v[si];
            }
        }
    }

    const QuantSteps q = quant_steps_from_qindex(options.base_q_idx);
    const std::int64_t lambda =
        std::max<std::int64_t>(1, (q.ac * q.ac) / std::max(1, options.lambda_div));
    const int mi_rows = ph >> 2, mi_cols = pw >> 2;
    const int units_x = pw >> 4, units_y = ph >> 4;

    result.plan.width = pw;
    result.plan.height = ph;
    result.plan.blocks16.assign(
        static_cast<std::size_t>(units_x) * static_cast<std::size_t>(units_y),
        std::array<InterFrameBlock, 4>{});
    result.recon.width = pw;
    result.recon.height = ph;
    result.recon.y.assign(static_cast<std::size_t>(pw) * static_cast<std::size_t>(ph), 128);
    result.recon.u.assign(static_cast<std::size_t>(cw) * static_cast<std::size_t>(ch), 128);
    result.recon.v.assign(result.recon.u.size(), 128);

    InterNeighbors nb;
    nb.mi_cols = mi_cols;
    nb.mi_rows = mi_rows;
    nb.cell.assign(
        static_cast<std::size_t>(mi_rows) * static_cast<std::size_t>(mi_cols),
        InterNeighborCell{});

    // 编码循环：单元 z 序 → 子块 z 序（与 write_tile_group_inter_frame 一致）。
    for (int sb_y = 0; sb_y < ph; sb_y += 64) {
        for (int sb_x = 0; sb_x < pw; sb_x += 64) {
            for (int qy = 0; qy < 2; ++qy) {
                for (int qx = 0; qx < 2; ++qx) {
                    for (int uy = 0; uy < 2; ++uy) {
                        for (int ux = 0; ux < 2; ++ux) {
                            const int px = sb_x + qx * 32 + ux * 16;
                            const int py = sb_y + qy * 32 + uy * 16;
                            const std::size_t unit =
                                static_cast<std::size_t>(py >> 4) *
                                    static_cast<std::size_t>(units_x) +
                                static_cast<std::size_t>(px >> 4);
                            for (int k = 0; k < 4; ++k) {
                                const int bx = (k & 1) * kBlock,
                                          by = (k >> 1) * kBlock;
                                const int x = px + bx, y = py + by;
                                const InterBlockSyntax syn =
                                    av1_derive_inter_block_syntax(nb, x >> 2, y >> 2);

                                // —— ① ME ——
                                const std::uint8_t* cur =
                                    src.y.data() +
                                    static_cast<std::size_t>(y) *
                                        static_cast<std::size_t>(pw) +
                                    static_cast<std::size_t>(x);
                                int mv_x = 0, mv_y = 0;
                                std::uint64_t best_sad =
                                    std::numeric_limits<std::uint64_t>::max();
                                if (options.me_range > 0) {
                                    const auto full = av1_me_search_8x8(
                                        cur, pw, ref_rec.y.data(), pw, x, y, pw,
                                        ph, options.me_range);
                                    if (full.found) {
                                        mv_x = full.mv_x * 8;
                                        mv_y = full.mv_y * 8;
                                        best_sad = full.sad;
                                    }
                                }
                                if (best_sad > 0) {
                                    const auto refined = av1_me_refine_subpel_8x8(
                                        cur, pw, ref_rec.y.data(), pw, pw, ph,
                                        mv_x, mv_y, options.filter);
                                    if (refined.found && refined.sad < best_sad) {
                                        mv_x = refined.mv_x;
                                        mv_y = refined.mv_y;
                                        best_sad = refined.sad;
                                    }
                                }

                                // —— ② RDO：skip+GLOBALMV vs NEWMV+残差 ——
                                std::array<std::uint8_t, 64> pred_skip{};
                                mc_luma(ref_rec, pw, ph, x, y, 0, 0, options.filter,
                                        pred_skip);
                                std::int64_t sse_skip = 0;
                                for (int i = 0; i < 64; ++i) {
                                    const std::int64_t d =
                                        static_cast<std::int64_t>(
                                            cur[static_cast<std::size_t>(i)]) -
                                        pred_skip[static_cast<std::size_t>(i)];
                                    sse_skip += d * d;
                                }
                                const std::size_t bytes_skip =
                                    av1_measure_inter_block_bytes(1, syn, 0, 0,
                                                                  Residual8x8{});
                                const std::int64_t cost_skip =
                                    sse_skip +
                                    lambda * static_cast<std::int64_t>(bytes_skip) * 8;

                                std::array<std::uint8_t, 64> pred_mv{};
                                mc_luma(ref_rec, pw, ph, x, y, mv_x, mv_y,
                                        options.filter, pred_mv);
                                std::array<std::int32_t, 64> residual{};
                                for (int i = 0; i < 64; ++i) {
                                    residual[static_cast<std::size_t>(i)] =
                                        static_cast<std::int32_t>(
                                            cur[static_cast<std::size_t>(i)]) -
                                        pred_mv[static_cast<std::size_t>(i)];
                                }
                                std::array<std::int16_t, 64> fwd{};
                                av1_forward_transform_2d(residual.data(), fwd.data(),
                                                         kBlock, kBlock,
                                                         Av1Transform1d::Dct,
                                                         Av1Transform1d::Dct);
                                const Residual8x8 qres =
                                    quantize_coeffs(fwd.data(), q);
                                const auto signal = av1_intra_residual_signal_8x8(
                                    qres, options.base_q_idx);
                                std::array<std::uint8_t, 64> recon_mv{};
                                std::int64_t sse_mv = 0;
                                for (int i = 0; i < 64; ++i) {
                                    recon_mv[static_cast<std::size_t>(i)] =
                                        clip_u8(
                                            static_cast<int>(pred_mv[static_cast<std::size_t>(i)]) +
                                            signal[static_cast<std::size_t>(i)]);
                                    const std::int64_t d =
                                        static_cast<std::int64_t>(
                                            cur[static_cast<std::size_t>(i)]) -
                                        recon_mv[static_cast<std::size_t>(i)];
                                    sse_mv += d * d;
                                }
                                const std::size_t bytes_mv =
                                    av1_measure_inter_block_bytes(0, syn, mv_x, mv_y,
                                                                  qres);
                                const std::int64_t cost_mv =
                                    sse_mv +
                                    lambda * static_cast<std::int64_t>(bytes_mv) * 8;

                                InterFrameBlock blk{};
                                if (cost_mv < cost_skip) {
                                    blk.skip = 0;
                                    blk.mv_x = mv_x;
                                    blk.mv_y = mv_y;
                                    blk.residual = qres;
                                } else {
                                    blk.skip = 1;
                                }

                                // —— ③ 写回 plan / 重建 / 邻居状态 ——
                                result.plan.blocks16[unit][static_cast<std::size_t>(k)] = blk;
                                const std::array<std::uint8_t, 64>& rec =
                                    blk.skip ? pred_skip : recon_mv;
                                write_plane(result.recon.y.data(), pw, x, y,
                                            kBlock, kBlock, rec.data());
                                std::array<std::uint8_t, 16> cu{}, cv{};
                                const int cmv_x = blk.skip ? 0 : mv_x;
                                const int cmv_y = blk.skip ? 0 : mv_y;
                                mc_chroma(ref_rec, cw, ch, x / 2, y / 2, cmv_x,
                                          cmv_y, options.filter, cu, cv);
                                for (int r = 0; r < 4; ++r) {
                                    for (int c = 0; c < 4; ++c) {
                                        const std::size_t ci =
                                            static_cast<std::size_t>((y / 2 + r) * cw +
                                                                     (x / 2 + c));
                                        result.recon.u[ci] =
                                            cu[static_cast<std::size_t>(r * 4 + c)];
                                        result.recon.v[ci] =
                                            cv[static_cast<std::size_t>(r * 4 + c)];
                                    }
                                }
                                for (int r = 0; r < 2; ++r) {
                                    for (int c = 0; c < 2; ++c) {
                                        auto& cell = nb.at((x >> 2) + c, (y >> 2) + r);
                                        cell.mv_x = blk.skip ? 0 : mv_x;
                                        cell.mv_y = blk.skip ? 0 : mv_y;
                                        cell.mf = blk.skip ? 1 : 2;
                                        cell.is_inter = 1;
                                        cell.skip = blk.skip;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    result.tile_data = write_tile_group_inter_frame(result.plan, adapt,
                                                    options.base_q_idx);
    return result;
}

}  // namespace termchart::media::encoder::av1
