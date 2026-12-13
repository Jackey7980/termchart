#include "cdef.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace termchart::media::encoder::av1 {
namespace {

// 方向偏移以 12 行为单位（滤波缓冲 stride），与规范 cdef_directions 一致。
constexpr std::int8_t kDirections[12][2] = {
    {12, 24}, {12, 23}, {-11, -22}, {1, -10},
    {1, 2}, {1, 14}, {13, 26}, {12, 25},
    {12, 24}, {12, 23}, {-11, -22}, {1, -10},
};
// 帧外样点的哨兵：规范把它当作 0x8000。作为有符号数它是极大的负数，
// 于是 constrain() 恒返回 0（不贡献），min/max 也不会被它推动。
constexpr int kMissing = -0x8000;
constexpr int log2_floor(int v) {
    int n = 0;
    while (v > 1) { v >>= 1; ++n; }
    return n;
}
int constrain(int diff, int threshold, int shift) {
    const int a = std::abs(diff);
    const int v = std::min(a, std::max(0, threshold - (a >> shift)));
    return diff < 0 ? -v : v;
}

}  // namespace

int av1_cdef_find_dir(const std::uint8_t* img, int stride, unsigned* var) {
    int sum_hv[2][8] = {};
    int sum_diag[2][15] = {};
    int sum_alt[4][11] = {};
    for (int y = 0; y < 8; ++y) {
        for (int x = 0; x < 8; ++x) {
            const int px = static_cast<int>(img[y * stride + x]) - 128;
            sum_diag[0][y + x] += px;
            sum_alt[0][y + (x >> 1)] += px;
            sum_hv[0][y] += px;
            sum_alt[1][3 + y - (x >> 1)] += px;
            sum_diag[1][7 + y - x] += px;
            sum_alt[2][3 - (y >> 1) + x] += px;
            sum_hv[1][x] += px;
            sum_alt[3][(y >> 1) + x] += px;
        }
    }
    unsigned cost[8] = {};
    for (int n = 0; n < 8; ++n) {
        cost[2] += static_cast<unsigned>(sum_hv[0][n] * sum_hv[0][n]);
        cost[6] += static_cast<unsigned>(sum_hv[1][n] * sum_hv[1][n]);
    }
    cost[2] *= 105; cost[6] *= 105;
    constexpr int div_tab[7] = {840, 420, 280, 210, 168, 140, 120};
    for (int n = 0; n < 7; ++n) {
        const int d = div_tab[n];
        cost[0] += static_cast<unsigned>((sum_diag[0][n] * sum_diag[0][n] +
                                          sum_diag[0][14 - n] * sum_diag[0][14 - n]) * d);
        cost[4] += static_cast<unsigned>((sum_diag[1][n] * sum_diag[1][n] +
                                          sum_diag[1][14 - n] * sum_diag[1][14 - n]) * d);
    }
    cost[0] += static_cast<unsigned>(sum_diag[0][7] * sum_diag[0][7] * 105);
    cost[4] += static_cast<unsigned>(sum_diag[1][7] * sum_diag[1][7] * 105);
    for (int n = 0; n < 4; ++n) {
        unsigned& c = cost[n * 2 + 1];
        for (int m = 0; m < 5; ++m)
            c += static_cast<unsigned>(sum_alt[n][3 + m] * sum_alt[n][3 + m]);
        c *= 105;
        for (int m = 0; m < 3; ++m) {
            const int d = div_tab[2 * m + 1];
            c += static_cast<unsigned>((sum_alt[n][m] * sum_alt[n][m] +
                                        sum_alt[n][10 - m] * sum_alt[n][10 - m]) * d);
        }
    }
    int best = 0;
    for (int n = 1; n < 8; ++n)
        if (cost[n] > cost[best]) best = n;
    *var = (cost[best] - cost[best ^ 4]) >> 10;
    return best;
}

int av1_cdef_adjust_strength(int pri_strength, unsigned var) {
    if (!var) return 0;
    const unsigned m = var >> 6;
    int i = m ? log2_floor(static_cast<int>(m)) : 0;
    if (i > 12) i = 12;
    return (pri_strength * (4 + i) + 8) >> 4;
}

void av1_cdef_filter_8x8(std::uint8_t* dst, int dst_stride,
                         const std::uint8_t* src, int src_stride,
                         int dir, const Av1CdefParams& params, int edges) {
    // 12x12 扩展缓冲：中心偏移 (2,2)。有邻居的一侧读真实邻块样点（CDEF 读的是
    // 滤波前的整面数据），帧边界侧填 0x8000 哨兵——这与解码器逐像素一致。
    std::int16_t tmp[12 * 12];
    const bool has_left = (edges & 1) != 0;
    const bool has_right = (edges & 2) != 0;
    const bool has_top = (edges & 4) != 0;
    const bool has_bottom = (edges & 8) != 0;
    for (int y = -2; y < 10; ++y) {
        for (int x = -2; x < 10; ++x) {
            const bool outside =
                (x < 0 && !has_left) || (x > 7 && !has_right) ||
                (y < 0 && !has_top) || (y > 7 && !has_bottom);
            tmp[(y + 2) * 12 + (x + 2)] = static_cast<std::int16_t>(
                outside ? kMissing : static_cast<int>(src[y * src_stride + x]));
        }
    }

    const int pri = std::clamp(params.pri_strength, 0, 31);
    const int sec = std::clamp(params.sec_strength, 0, 31);
    const int damping = std::clamp(params.damping, 3, 15);
    const int pri_tap = 4 - (pri & 1);
    const int pri_shift = pri ? std::max(0, damping - log2_floor(pri)) : 0;
    const int sec_shift = sec ? std::max(0, damping - log2_floor(sec)) : 0;
    const int d = dir & 7;
    const bool both = pri != 0 && sec != 0;
    const auto dir_pair = [&](int table_idx) {
        return std::pair<int, int>{kDirections[table_idx][0],
                                   kDirections[table_idx][1]};
    };
    for (int y = 0; y < 8; ++y) {
        for (int x = 0; x < 8; ++x) {
            const int base = (y + 2) * 12 + x + 2;
            const int px = tmp[base];
            int sum = 0;
            int lo = px;
            int hi = px;
            const auto add = [&](int off, int tap, int strength, int shift) {
                const int a = tmp[base + off];
                if (a == kMissing) return;
                sum += tap * constrain(a - px, strength, shift);
                if (both) {
                    lo = std::min(lo, a);
                    hi = std::max(hi, a);
                }
            };
            if (pri) {
                int tap = pri_tap;
                for (int k = 0; k < 2; ++k) {
                    const auto p = dir_pair(2 + d);
                    const int off = k == 0 ? p.first : p.second;
                    add(off, tap, pri, pri_shift);
                    add(-off, tap, pri, pri_shift);
                    tap = (tap & 3) | 2;
                }
            }
            if (sec) {
                for (int k = 0; k < 2; ++k) {
                    const auto p1 = dir_pair(4 + d);
                    const auto p0 = dir_pair(d);
                    const int o1 = k == 0 ? p1.first : p1.second;
                    const int o0 = k == 0 ? p0.first : p0.second;
                    const int tap = 2 - k;
                    add(o1, tap, sec, sec_shift);
                    add(-o1, tap, sec, sec_shift);
                    add(o0, tap, sec, sec_shift);
                    add(-o0, tap, sec, sec_shift);
                }
            }
            const int v = px + ((sum - (sum < 0) + 8) >> 4);
            // 一级+二级同时生效时解码器把结果夹在原始 8 邻域的 [min,max] 内；
            // 只开一级/二级时直接写 pixel（8bit 下按 256 取模回绕）。
            dst[y * dst_stride + x] = static_cast<std::uint8_t>(
                both ? std::clamp(v, lo, hi) : v);
        }
    }
}

void av1_cdef_plane_blocks(std::uint8_t* plane, int stride, int w, int h,
                           const Av1CdefParams* sets, int n_sets,
                           const std::uint8_t* coded, const std::uint8_t* set_idx) {
    if (sets == nullptr || n_sets <= 0 || w < 8 || h < 8) return;
    // 滤波必须读「滤波前」的整面数据（同块内邻点也必须来自快照）。
    std::vector<std::uint8_t> src(static_cast<std::size_t>(w) * static_cast<std::size_t>(h));
    for (int y = 0; y < h; ++y)
        std::memcpy(src.data() + y * w, plane + y * stride, static_cast<std::size_t>(w));

    const int bw = w / 8;
    const int bh = h / 8;
    for (int by = 0; by < bh; ++by) {
        for (int bx = 0; bx < bw; ++bx) {
            const int bi = by * bw + bx;
            if (coded && !coded[bi]) continue;
            int idx = set_idx ? set_idx[bi] : 0;
            if (idx < 0 || idx >= n_sets) idx = 0;
            Av1CdefParams p = sets[idx];
            if (p.pri_strength) {
                unsigned var = 0;
                const int dir = av1_cdef_find_dir(src.data() + (by * 8) * w + bx * 8,
                                                  w, &var);
                p.pri_strength = av1_cdef_adjust_strength(p.pri_strength, var);
                if (!p.pri_strength && !p.sec_strength) continue;
                const int edges = (bx > 0 ? 1 : 0) | (bx + 1 < bw ? 2 : 0) |
                                  (by > 0 ? 4 : 0) | (by + 1 < bh ? 8 : 0);
                av1_cdef_filter_8x8(plane + (by * 8) * stride + bx * 8, stride,
                                    src.data() + (by * 8) * w + bx * 8, w, dir,
                                    p, edges);
                continue;
            }
            if (!p.sec_strength) continue;
            const int edges = (bx > 0 ? 1 : 0) | (bx + 1 < bw ? 2 : 0) |
                              (by > 0 ? 4 : 0) | (by + 1 < bh ? 8 : 0);
            av1_cdef_filter_8x8(plane + (by * 8) * stride + bx * 8, stride,
                                src.data() + (by * 8) * w + bx * 8, w, 0, p, edges);
        }
    }
}

void av1_cdef_plane(std::uint8_t* plane, int stride, int w, int h,
                    const Av1CdefParams& params) {
    av1_cdef_plane_blocks(plane, stride, w, h, &params, 1, nullptr, nullptr);
}

}  // namespace termchart::media::encoder::av1
