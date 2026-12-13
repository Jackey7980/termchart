#include "rdo.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <limits>

#include "../entropy/coef_cdf_data.hpp"
#include "../predict/inter_predict.hpp"
#include "termchart/media/encoder/gpa/metrics.hpp"

namespace termchart::media::encoder::av1 {

double av1_rdo_symbol_bits(const std::uint16_t* cdf, int n_symbols, int symbol) {
    if (symbol < 0 || symbol >= n_symbols) return 24.0;
    const int lo = symbol ? cdf[symbol - 1] : 0;
    const int hi = cdf[symbol];
    const int count = std::max(1, hi - lo);
    return -std::log2(static_cast<double>(count) / 32768.0);
}

double av1_rdo_residual_bits(const std::int16_t* coeff, int n, int base_q_idx) {
    if (!coeff || n <= 0) return 0.0;
    const CoefCdfSet cc = coef_cdf_set(base_q_idx);
    // eob 位置 + txb_skip；码率用规范 CDF 的自信息而非幅值 log2 近似。
    double bits = av1_rdo_symbol_bits(cc.eob_bin, 7, 2) + 1.0;
    for (int i = 0; i < n; ++i) {
        const int v = coeff[i] < 0 ? -coeff[i] : coeff[i];
        if (!v) continue;
        const int token = std::min(v, 3);
        bits += av1_rdo_symbol_bits(cc.base_tok[0], 4, token) + 1.0;  // +符号
        if (v > 3) bits += static_cast<double>(std::bit_width(static_cast<unsigned>(v - 3)));
    }
    return bits;
}

std::uint64_t av1_rdo_sse(const std::uint8_t* a, const std::uint8_t* b, int n) {
    if (n <= 0) return 0;
    return termchart::media::encoder::gpa::ssd(a, b, static_cast<std::size_t>(n));
}

RdoModeResult av1_rdo_pick_mode(const std::uint8_t* src,
                                const std::uint8_t* candidates,
                                int n_candidates, const std::uint16_t* mode_cdf,
                                double lambda, bool early_exit,
                                int n_samples) {
    if (n_samples <= 0) n_samples = 64;
    RdoModeResult best;
    best.cost = std::numeric_limits<double>::infinity();
    for (int k = 0; k < n_candidates; ++k) {
        const std::uint8_t* pred =
            candidates + static_cast<std::size_t>(k) * static_cast<std::size_t>(n_samples);
        const double rate = mode_cdf ? av1_rdo_symbol_bits(mode_cdf, n_candidates, k)
                                     : 0.0;
        if (rate * lambda >= best.cost) continue;  // 码率下界剪枝
        double dist = 0;
        bool pruned = false;
        for (int i = 0; i < n_samples; ++i) {
            const int d = static_cast<int>(src[i]) - pred[i];
            dist += static_cast<double>(d * d);
            if (early_exit && dist * lambda + rate * lambda >= best.cost) {
                pruned = true;
                break;
            }
        }
        if (pruned) continue;
        const double cost = dist + lambda * rate;
        if (cost < best.cost) {
            best = RdoModeResult{k, static_cast<std::uint64_t>(dist), rate, cost};
        }
    }
    return best;
}

bool av1_rdo_should_split(const std::uint8_t* src, const std::uint8_t* whole,
                          const std::uint8_t* parts, int n, double lambda,
                          double whole_bits, double split_bits) {
    const double whole_cost =
        static_cast<double>(av1_rdo_sse(src, whole, n)) + lambda * whole_bits;
    const double split_cost =
        static_cast<double>(av1_rdo_sse(src, parts, n)) + lambda * split_bits;
    return split_cost < whole_cost;
}

Av1MeResult av1_me_search_8x8(const std::uint8_t* cur, int cur_stride,
                              const std::uint8_t* ref, int ref_stride,
                              int ref_left, int ref_top, int ref_width,
                              int ref_height, int range) {
    Av1MeResult best;
    if (!cur || !ref || cur_stride < 8 || ref_stride < 8 || range < 0) return best;
    for (int my = -range; my <= range; ++my) {
        for (int mx = -range; mx <= range; ++mx) {
            if (ref_left + mx < 0 || ref_top + my < 0 ||
                ref_left + mx + 8 > ref_width || ref_top + my + 8 > ref_height)
                continue;
            std::uint64_t sad = 0;
            for (int y = 0; y < 8; ++y) {
                const std::uint8_t* c =
                    cur + static_cast<std::size_t>(y) * static_cast<std::size_t>(cur_stride);
                // 边界检查保证 ref_top + my + y >= 0、ref_left + mx >= 0，转无符号不回绕。
                // 必须带 y * ref_stride：SAD 是逐行对齐比较，漏掉这一项会退化成
                // 「每行都拿参考块首行去比」，所有候选的 SAD 一起失真。
                const std::uint8_t* r =
                    ref + static_cast<std::size_t>(ref_top + my + y) *
                              static_cast<std::size_t>(ref_stride) +
                    static_cast<std::size_t>(ref_left + mx);
                for (int x = 0; x < 8; ++x)
                    sad += static_cast<unsigned>(std::abs(static_cast<int>(c[x]) -
                                                          static_cast<int>(r[x])));
            }
            if (!best.found || sad < best.sad ||
                (sad == best.sad && (std::abs(mx) + std::abs(my) <
                                     std::abs(best.mv_x) + std::abs(best.mv_y)))) {
                best = Av1MeResult{mx, my, sad, true};
            }
        }
    }
    return best;
}

namespace {

std::uint64_t mc_ssd_8x8(const std::uint8_t* cur, int cur_stride,
                         const std::uint8_t* ref, int ref_stride,
                         int ref_width, int ref_height,
                         int mv_x, int mv_y, InterpFilter filter) {
    std::array<std::uint8_t, 64> pred{};
    inter_predict_block(ref, ref_stride, ref_width, ref_height, pred.data(), 8,
                        8, 8, mv_x, mv_y, filter);
    std::uint64_t ssd = 0;
    for (int y = 0; y < 8; ++y) {
        const std::uint8_t* c = cur + static_cast<std::size_t>(y) *
                                          static_cast<std::size_t>(cur_stride);
        const std::uint8_t* p = pred.data() + static_cast<std::size_t>(y) * 8;
        for (int x = 0; x < 8; ++x) {
            const int d = static_cast<int>(c[x]) - static_cast<int>(p[x]);
            ssd += static_cast<std::uint64_t>(d * d);
        }
    }
    return ssd;
}

}  // namespace

Av1MeResult av1_me_refine_subpel_8x8(const std::uint8_t* cur, int cur_stride,
                                     const std::uint8_t* ref, int ref_stride,
                                     int ref_width, int ref_height,
                                     int mv_x, int mv_y, InterpFilter filter) {
    Av1MeResult best;
    if (!cur || !ref || cur_stride < 8 || ref_stride < 8) return best;
    best = Av1MeResult{mv_x, mv_y,
                       mc_ssd_8x8(cur, cur_stride, ref, ref_stride, ref_width,
                                  ref_height, mv_x, mv_y, filter),
                       true};
    // 1/2 → 1/4 → 1/8 样点逐级十字搜索；每级在上一级最优周围再试。
    for (int step = 4; step >= 1; step >>= 1) {
        bool improved = false;
        for (;;) {
            improved = false;
            constexpr int kDx[4] = {1, -1, 0, 0};
            constexpr int kDy[4] = {0, 0, 1, -1};
            for (int k = 0; k < 4; ++k) {
                const int nx = best.mv_x + kDx[k] * step;
                const int ny = best.mv_y + kDy[k] * step;
                const std::uint64_t ssd =
                    mc_ssd_8x8(cur, cur_stride, ref, ref_stride, ref_width,
                               ref_height, nx, ny, filter);
                if (ssd < best.sad) {
                    best = Av1MeResult{nx, ny, ssd, true};
                    improved = true;
                }
            }
            if (!improved) break;
        }
    }
    return best;
}

}  // namespace termchart::media::encoder::av1
