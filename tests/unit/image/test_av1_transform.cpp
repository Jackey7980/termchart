// test_av1_transform.cpp —— AV1 阶段六：全尺寸变换、扫描序与量化矩阵回归
#include <doctest.h>

#include <algorithm>
#include <array>
#include <cstdint>

#include "src/media/encoder/av1/transform/transform_2d.hpp"

using namespace termchart::media::encoder::av1;

namespace {

std::int32_t signal_at(const std::int16_t* coeff, int w, int h,
                       Av1Transform1d tx, Av1Transform1d ty, int i) {
    std::array<std::int32_t, 4096> out{};
    av1_inverse_transform_2d(coeff, out.data(), w, h, tx, ty);
    return (out[static_cast<std::size_t>(i)] + 8) >> 4;
}

// 正变换→反变换的往返增益不是固定 16（>>4），它随尺寸变：
// forward 里有 <<4 的起点、按 max(w,h) 分档的 inter_shift（4x4=0、8x8=1、
// 16x16 起=2）、以及 32x32/64x64 为对齐解码端 dq_shift 补的 extra（1/2）。
// 合起来往返右移位数 = 3 + inter_shift + extra：
//   2x2/4x4 → 3、8x8 → 4、16x16 → 5、32x32 → 6、64x64 → 7。
// 旧断言一律写 >>4（那是 8x8 的口径），于是 4x4 差一半、16x16 起差两倍，
// 全表误报成"往返不闭合"，其实逐档折算后误差为 0。
constexpr int roundtrip_shift(int w, int h) noexcept {
    const int m = w > h ? w : h;
    const int inter = m <= 4 ? 0 : (m <= 8 ? 1 : 2);
    const int extra = m >= 64 ? 2 : (m >= 32 ? 1 : 0);
    return 3 + inter + extra;
}

constexpr int roundtrip_round(int w, int h) noexcept {
    return 1 << (roundtrip_shift(w, h) - 1);
}

}  // namespace

TEST_CASE("av1 transform: DCT8 DC matches the bit-exact IDCT8 kernel") {
    std::array<std::int16_t, 64> coeff{};
    coeff[0] = 256;
    // 单个 DC 系数经两遍 1D IDCT8（中间 >>1、末尾 >>4）得到常数残差 4。
    for (int i = 0; i < 64; ++i)
        CHECK(signal_at(coeff.data(), 8, 8, Av1Transform1d::Dct,
                        Av1Transform1d::Dct, i) == 4);
}

TEST_CASE("av1 transform: identity roundtrip on every block size") {
    for (int n : {2, 4, 8, 16, 32, 64}) {
        std::array<std::int32_t, 4096> residual{};
        for (int i = 0; i < n * n; ++i)
            residual[static_cast<std::size_t>(i)] = ((i * 37) % 97) - 48;
        std::array<std::int16_t, 4096> coeff{};
        av1_forward_transform_2d(residual.data(), coeff.data(), n, n,
                                 Av1Transform1d::Identity,
                                 Av1Transform1d::Identity);
        std::array<std::int32_t, 4096> out{};
        av1_inverse_transform_2d(coeff.data(), out.data(), n, n,
                                 Av1Transform1d::Identity,
                                 Av1Transform1d::Identity);
        const int sh = roundtrip_shift(n, n);
        const int rnd = roundtrip_round(n, n);
        for (int i = 0; i < n * n; ++i) {
            const int got = (out[static_cast<std::size_t>(i)] + rnd) >> sh;
            CHECK(std::abs(got - residual[static_cast<std::size_t>(i)]) <= 1);
        }
    }
}

TEST_CASE("av1 transform: DCT/ADST roundtrip and rectangular blocks") {
    const Av1Transform1d kinds[] = {Av1Transform1d::Dct, Av1Transform1d::Adst,
                                    Av1Transform1d::FlipAdst};
    for (int w : {4, 8, 16}) {
        for (int h : {4, 8, 16}) {
            for (Av1Transform1d tx : kinds) {
                for (Av1Transform1d ty : kinds) {
                    std::array<std::int32_t, 256> residual{};
                    for (int i = 0; i < w * h; ++i)
                        residual[static_cast<std::size_t>(i)] =
                            ((i * 29) % 61) - 30;
                    std::array<std::int16_t, 256> coeff{};
                    av1_forward_transform_2d(residual.data(), coeff.data(), w, h,
                                             tx, ty);
                    std::array<std::int32_t, 256> out{};
                    av1_inverse_transform_2d(coeff.data(), out.data(), w, h,
                                             tx, ty);
                    const int sh = roundtrip_shift(w, h);
                    const int rnd = roundtrip_round(w, h);
                    for (int i = 0; i < w * h; ++i) {
                        const int got = (out[static_cast<std::size_t>(i)] + rnd) >> sh;
                        CHECK(std::abs(got - residual[static_cast<std::size_t>(i)]) <= 3);
                    }
                }
            }
        }
    }
}

TEST_CASE("av1 transform: three scan orders are permutations at all sizes") {
    for (int w : {2, 4, 8, 16, 32, 64}) {
        for (int h : {2, 4, 8, 16, 32, 64}) {
            for (int scan = 0; scan < 3; ++scan) {
                std::array<int, 4096> rc{};
                av1_scan_order(w, h, scan, rc.data());
                std::array<bool, 4096> seen{};
                for (int i = 0; i < w * h; ++i) {
                    const int idx = rc[static_cast<std::size_t>(i)];
                    CHECK(idx >= 0);
                    CHECK(idx < w * h);
                    CHECK_FALSE(seen[static_cast<std::size_t>(idx)]);
                    seen[static_cast<std::size_t>(idx)] = true;
                }
            }
        }
    }
}

TEST_CASE("av1 quant matrix: 15 presets and dequant scaling") {
    auto prev = av1_qmatrix_8x8(0, false);
    for (int level = 1; level < 15; ++level) {
        const auto qm = av1_qmatrix_8x8(level, false);
        for (int i = 0; i < 64; ++i) {
            CHECK(qm[static_cast<std::size_t>(i)] > 0);
            CHECK(qm[static_cast<std::size_t>(i)] <= 255);
            CHECK(qm[static_cast<std::size_t>(i)] <= prev[static_cast<std::size_t>(i)]);
        }
        prev = qm;
    }
    // 8x8 表是规范独立预设（不是 4x4 的简单复制），DC 处亮度/色度均在 16..255。
    CHECK(av1_qmatrix_8x8(0, false)[0] >= 16);
    CHECK(av1_qmatrix_8x8(0, true)[0] <= 255);
    // 越界 level 钳到合法范围（15 = 不用 qmatrix，权重 32）。
    const auto clamped = av1_qmatrix_8x8(15, false);
    CHECK(clamped[0] == 32);
}
