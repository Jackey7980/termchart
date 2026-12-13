#include "loop_restoration.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

namespace termchart::media::encoder::av1 {
namespace {

int at(const std::uint8_t* src, int stride, int w, int h, int x, int y) {
    return src[std::clamp(y, 0, h - 1) * stride + std::clamp(x, 0, w - 1)];
}

void box_filter(const std::uint8_t* src, int stride, int w, int h, int r,
                std::vector<int>& mean, std::vector<int>& var) {
    const int n = (2 * r + 1) * (2 * r + 1);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            long long sum = 0, sq = 0;
            for (int dy = -r; dy <= r; ++dy)
                for (int dx = -r; dx <= r; ++dx) {
                    const int v = at(src, stride, w, h, x + dx, y + dy);
                    sum += v;
                    sq += static_cast<long long>(v) * v;
                }
            const int m = static_cast<int>(sum / n);
            mean[static_cast<std::size_t>(y * w + x)] = m;
            var[static_cast<std::size_t>(y * w + x)] =
                static_cast<int>((sq - static_cast<long long>(m) * m * n) / n);
        }
    }
}

}  // namespace

void av1_lr_wiener_unit(std::uint8_t* dst, int dst_stride,
                        const std::uint8_t* src, int src_stride,
                        int w, int h, const Av1WienerParams& params) {
    if (w <= 0 || h <= 0) return;
    // 8-bit 规范常数：水平 (sum + 4) >> 3 钳到 [0, 8191]，竖直 (sum + 1024) >> 11。
    const int h_sum = params.h[0] + params.h[1] + params.h[2];
    const int v_sum = params.v[0] + params.v[1] + params.v[2];
    // 水平：8-bit 路径把「+128 的中心」拆成显式 128*src[x] 与 -2*Σh 两项，
    // 两者合并后中心系数仍是 128 - 2*(h0+h1+h2)。
    // 抽头-距离配对按 spec/dav1d 约定：params.h[0] 是 ±3（最外圈），
    // h[1] 是 ±2，h[2] 是 ±1（见 dav1d filter[0][i] = tap[i] 作用于 x+i-3）。
    std::vector<std::uint16_t> tmp(static_cast<std::size_t>(w) * static_cast<std::size_t>(h));
    for (int y = 0; y < h; ++y) {
        const std::uint8_t* row = src + y * src_stride;
        for (int x = 0; x < w; ++x) {
            int sum = 16384 + (128 - 2 * h_sum) * row[x];
            for (int d = 1; d <= 3; ++d) {
                const int k = 3 - d;  // 距离 d ↔ 抽头 h[3-d]
                const int a = at(row, 1, w, 1, x - d, 0);
                const int b = at(row, 1, w, 1, x + d, 0);
                sum += params.h[k] * (a + b);
            }
            tmp[static_cast<std::size_t>(y * w + x)] = static_cast<std::uint16_t>(
                std::clamp((sum + 4) >> 3, 0, 8191));
        }
    }
    // 竖直：中心 128 - 2*(v0+v1+v2)，输入是上一步的 16-bit 中间结果。
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            int sum = -262144 + (128 - 2 * v_sum) *
                                    static_cast<int>(tmp[static_cast<std::size_t>(y * w + x)]);
            for (int d = 1; d <= 3; ++d) {
                const int k = 3 - d;
                const int yy0 = std::clamp(y - d, 0, h - 1);
                const int yy1 = std::clamp(y + d, 0, h - 1);
                sum += params.v[k] *
                       (static_cast<int>(tmp[static_cast<std::size_t>(yy0 * w + x)]) +
                        static_cast<int>(tmp[static_cast<std::size_t>(yy1 * w + x)]));
            }
            dst[y * dst_stride + x] = static_cast<std::uint8_t>(
                std::clamp((sum + 1024) >> 11, 0, 255));
        }
    }
}

void av1_lr_sgrproj_unit(std::uint8_t* dst, int dst_stride,
                         const std::uint8_t* src, int src_stride,
                         int w, int h, const Av1SgrParams& params) {
    if (w <= 0 || h <= 0) return;
    if (params.w0 == 0 && params.w1 == 0) {
        if (dst != src)
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x)
                    dst[y * dst_stride + x] = src[y * src_stride + x];
        return;
    }
    const int n = w * h;
    const auto un = static_cast<std::size_t>(n);
    std::vector<int> m3(un), v3(un), m5(un), v5(un);
    if (params.w0) box_filter(src, src_stride, w, h, 2, m5, v5);
    if (params.w1) box_filter(src, src_stride, w, h, 1, m3, v3);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const int i = y * w + x;
            const int p = src[y * src_stride + x];
            int out = p << 7;
            if (params.w0) {
                const int a = (v5[static_cast<std::size_t>(i)] * 156) >> 8;
                const int denom = params.s0 + v5[static_cast<std::size_t>(i)];
                const int aa = denom ? (a << 8) / denom : 0;
                const int bb = ((m5[static_cast<std::size_t>(i)] << 8) -
                                aa * m5[static_cast<std::size_t>(i)]) >> 8;
                out += params.w0 * std::clamp(((aa * p >> 8) + bb), 0, 255);
            }
            if (params.w1) {
                const int a = (v3[static_cast<std::size_t>(i)] * 156) >> 8;
                const int denom = params.s1 + v3[static_cast<std::size_t>(i)];
                const int aa = denom ? (a << 8) / denom : 0;
                const int bb = ((m3[static_cast<std::size_t>(i)] << 8) -
                                aa * m3[static_cast<std::size_t>(i)]) >> 8;
                out += params.w1 * std::clamp(((aa * p >> 8) + bb), 0, 255);
            }
            dst[y * dst_stride + x] = static_cast<std::uint8_t>(
                std::clamp((out + 64) >> 7, 0, 255));
        }
    }
}

}  // namespace termchart::media::encoder::av1
