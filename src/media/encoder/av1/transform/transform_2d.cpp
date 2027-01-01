#include "transform_2d.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "qmatrix_data.hpp"

namespace termchart::media::encoder::av1 {
namespace {

constexpr double kPi = 3.14159265358979323846;

// 1D 正交基，定标 256。DCT 的 DC 基与 AV1 规范 8 抽头定点核逐值一致
// （输入 256 时直流输出 181），因此它同时兼容仓内既有的 bit-exact IDCT8 路径。
double basis_value(int n, int k, int i, Av1Transform1d type) {
    switch (type) {
    case Av1Transform1d::Identity:
        return (k == i) ? 1.0 : 0.0;
    case Av1Transform1d::Adst:
    case Av1Transform1d::FlipAdst: {
        const int kk = type == Av1Transform1d::FlipAdst ? n - 1 - k : k;
        return std::sqrt(2.0 / (n + 1.0)) *
               std::sin(kPi * (i + 1) * (kk + 1) / (n + 1.0));
    }
    case Av1Transform1d::Dct:
    default:
        // sqrt(2/n) 的整体因子由反变换末尾的 >>4 承担；这里只留 DC 的 1/sqrt(2)。
        return (k == 0 ? 1.0 / std::sqrt(2.0) : 1.0) *
               std::cos(kPi * (2 * i + 1) * k / (2.0 * n));
    }
}

int round_i(double v) {
    return static_cast<int>(v < 0 ? std::ceil(v - 0.5) : std::floor(v + 0.5));
}

// 系数 -> 样本（B·c）。B·Bᵀ = 256²·I，所以正变换用 Bᵀ/256²。
void inverse_1d(const std::int16_t* in, std::int32_t* out, int n,
                Av1Transform1d type) {
    for (int i = 0; i < n; ++i) {
        double sum = 0;
        for (int k = 0; k < n; ++k)
            sum += basis_value(n, k, i, type) * in[k];
        out[i] = round_i(sum);
    }
}

// DCT 的 B·Bᵀ = (n/2)·I，ADST(DST-VII) / IDTX 的 B·Bᵀ = I。
double basis_energy(int n, Av1Transform1d type) {
    return type == Av1Transform1d::Dct ? n / 2.0 : 1.0;
}

void forward_1d(const std::int32_t* in, std::int16_t* out, int n,
                Av1Transform1d type) {
    const double denom = basis_energy(n, type);
    for (int k = 0; k < n; ++k) {
        double sum = 0;
        for (int i = 0; i < n; ++i)
            sum += basis_value(n, k, i, type) * in[i];
        out[k] = static_cast<std::int16_t>(round_i(sum / denom));
    }
}

void clip_time(std::int32_t* v, int n) {
    for (int i = 0; i < n; ++i) v[i] = std::clamp(v[i], -32768, 32767);
}

}  // namespace

void av1_inverse_transform_2d(const std::int16_t* coeff, std::int32_t* out,
                              int w, int h, Av1Transform1d tx,
                              Av1Transform1d ty) {
    std::int32_t tmp[64][64];
    std::int16_t row_in[64], col_in[64];
    std::int32_t row_out[64], col_out[64];
    w = std::clamp(w, 2, 64);
    h = std::clamp(h, 2, 64);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) row_in[x] = coeff[y * w + x];
        inverse_1d(row_in, row_out, w, tx);
        clip_time(row_out, w);
        for (int x = 0; x < w; ++x) tmp[y][x] = row_out[x];
    }
    // 与既有残差链一致：两遍之间右移 1 位，最后再右移 4 位。
    for (int x = 0; x < w; ++x) {
        for (int y = 0; y < h; ++y) col_in[y] =
            static_cast<std::int16_t>((tmp[y][x] + 1) >> 1);
        inverse_1d(col_in, col_out, h, ty);
        clip_time(col_out, h);
        for (int y = 0; y < h; ++y) out[y * w + x] = col_out[y];
    }
}

void av1_forward_transform_2d(const std::int32_t* residual, std::int16_t* coeff,
                              int w, int h, Av1Transform1d tx,
                              Av1Transform1d ty) {
    std::int32_t tmp[64][64];
    std::int16_t row_out[64], col_out[64];
    std::int32_t row_in[64], col_in[64];
    w = std::clamp(w, 2, 64);
    h = std::clamp(h, 2, 64);
    // 两遍之间的那个 <<1 对应逆变换里"两遍之间 (x+1)>>1"那一级，档位必须跟
    // 逆变换的 inv_txfm_fn* 第三个参数一一对上：4x4 是 0、8x8 是 1、16x16 及
    // 更大是 2（inv_txfm_fn16( , 16, 16, 2)）。
    // [以前不分尺寸一律 <<1，4x4 等于增益翻倍（色度重建恒为残差两倍，源 U=157
    //  的纯色块解出来是 U=186，还跟解码端一模一样，所以对拍永远 0 差，只有看图
    //  才发现——彩块边缘过冲、暗部泛红绿）。16x16 反过来是少移一位，同一档 q
    //  的系数小一半，画面整片发糊。]
    const int m = std::max(w, h);
    const int inter_shift = m <= 4 ? 0 : (m <= 8 ? 1 : 2);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) row_in[x] = residual[y * w + x] << 4;
        forward_1d(row_in, row_out, w, tx);
        for (int x = 0; x < w; ++x) tmp[y][x] = row_out[x] << inter_shift;
    }
    for (int x = 0; x < w; ++x) {
        for (int y = 0; y < h; ++y) col_in[y] = tmp[y][x];
        forward_1d(col_in, col_out, h, ty);
        // 32x32 及更大：系数再放大 2^(log2 m - 4) 倍。解码端（dav1d 7.12.3）
        // 反量化是按 (dq * level) >> dq_shift 算的，dq_shift = max(0, ctx - 2)，
        // 于是 32x32 的解码系数只有 16x16 那套口径的一半、64x64 只有四分之一。
        // 不补这个倍数，同一组 level 在解码端重建出来的残差就只有编码端的一半：
        // 纯 DC 的 32x32 块 ours 140 / dav1d 134，看着像"量化偏淡"，其实是增益
        // 少了一半。这里放大 2 倍、重建那边同步右移 1 位，两边口径才对齐。
        const int extra = m >= 64 ? 2 : (m >= 32 ? 1 : 0);
        for (int y = 0; y < h; ++y)
            coeff[y * w + x] = static_cast<std::int16_t>(
                std::clamp(static_cast<int>(col_out[y]) << extra, -32768, 32767));
    }
}

void av1_scan_order(int w, int h, int scan_type, int* rc_out) {
    w = std::clamp(w, 2, 64);
    h = std::clamp(h, 2, 64);
    int n = 0;
    if (scan_type == 1) {  // HORZ：逐行，行内交替方向
        for (int y = 0; y < h; ++y) {
            for (int i = 0; i < w; ++i)
                rc_out[n++] = y * w + ((y & 1) ? w - 1 - i : i);
        }
    } else if (scan_type == 2) {  // VERT：逐列，列内交替方向
        for (int x = 0; x < w; ++x) {
            for (int i = 0; i < h; ++i)
                rc_out[n++] = ((x & 1) ? h - 1 - i : i) * w + x;
        }
    } else {  // ZIGZAG：反对角线，奇偶交替
        for (int s = 0; s < w + h - 1; ++s) {
            const int y0 = std::max(0, s - w + 1);
            const int y1 = std::min(h - 1, s);
            if (s & 1) {
                for (int y = y0; y <= y1; ++y) rc_out[n++] = y * w + (s - y);
            } else {
                for (int y = y1; y >= y0; --y) rc_out[n++] = y * w + (s - y);
            }
        }
    }
}

std::array<std::uint8_t, 64> av1_qmatrix_8x8(int level, bool chroma) {
    std::array<std::uint8_t, 64> qm{};
    if (level >= 15) {  // 不用 qmatrix：规范取常数 32
        qm.fill(32);
        return qm;
    }
    const int lv = std::clamp(level, 0, 14);
    const auto& src = kQMatrix8x8[lv][chroma ? 1 : 0];
    for (int i = 0; i < 64; ++i)
        qm[static_cast<std::size_t>(i)] = src[static_cast<std::size_t>(i)];
    return qm;
}

}  // namespace termchart::media::encoder::av1
