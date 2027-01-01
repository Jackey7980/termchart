// idct_exact.hpp —— 与 dav1d 定点实现逐值相同的 DCT 逆变换核（4 / 8 / 16 点）。
//
// 为什么不能用 transform_2d.cpp 里那套浮点基：残差重建必须和解码端**逐像素**
// 相同，否则编码端以为的画面和解码端解出来的画面差一点，一帧接一帧地滚，
// 最后整支片子发灰、边缘起振。浮点基在 8x8 上凑巧还能对齐，是因为那档的
// 舍入刚好落在同一个整数上；换到 16x16（中间移位从 >>1 变成 >>2）就不再侥幸。
//
// 数值口径直接照 dav1d src/itx_1d.c 的 inv_dct4/8/16_1d_internal_c 逐行搬过来
// （cos_bit = 12 那一档，即 8bit 视频用的规范核），CLIP 对应 int16 范围的 iclip。
//
// 移位节奏（这条最容易错）：
//   4x4   : inv_txfm_fn84( , 4, 4, 0)   —— 两遍之间不移位
//   8x8   : inv_txfm_fn84( , 8, 8, 1)   —— 两遍之间 (x+1)>>1
//   16x16 : inv_txfm_fn16( , 16, 16, 2) —— 两遍之间 (x+2)>>2
//   32x32 : inv_txfm_fn32( , 32, 32, 2)
//   64x64 : inv_txfm_fn64( , 64, 64, 2)
// 收尾一律 (x+8)>>4。正变换要把同样的移位补回去（inter_shift = shift），
// 否则往返增益不对，量化步长的物理含义就变了。
#ifndef TERMCHART_AV1_IDCT_EXACT_HPP
#define TERMCHART_AV1_IDCT_EXACT_HPP

#include <algorithm>
#include <cstdint>

namespace termchart::media::encoder::av1 {

namespace idct_detail {

inline std::int32_t clip16(std::int32_t v) {
    return std::clamp(v, -32768, 32767);
}

// 复用 8x8 那套 btf 的口径：定点乘加后 +2048 再 >>12。
inline std::int32_t btf(std::int32_t w0, std::int32_t x0, std::int32_t w1,
                        std::int32_t x1) {
    return static_cast<std::int32_t>(
        (static_cast<std::int64_t>(w0) * x0 + static_cast<std::int64_t>(w1) * x1 +
         2048) >>
        12);
}

}  // namespace idct_detail

// 4 点：dav1d inv_dct4_1d_internal_c（tx64 = 0）。
inline void idct4_1d(int32_t* c, int stride) {
    using idct_detail::clip16;
    const int in0 = c[0], in1 = c[stride], in2 = c[2 * stride], in3 = c[3 * stride];
    const int t0 = ((in0 + in2) * 181 + 128) >> 8;
    const int t1 = ((in0 - in2) * 181 + 128) >> 8;
    const int t2 = ((in1 * 1567 - in3 * (3784 - 4096) + 2048) >> 12) - in3;
    const int t3 = ((in1 * (3784 - 4096) + in3 * 1567 + 2048) >> 12) + in1;
    c[0] = clip16(t0 + t3);
    c[stride] = clip16(t1 + t2);
    c[2 * stride] = clip16(t1 - t2);
    c[3 * stride] = clip16(t0 - t3);
}

// 8 点：dav1d inv_dct8_1d_internal_c（tx64 = 0）。
inline void idct8_1d(int32_t* c, int stride) {
    using idct_detail::clip16;
    idct4_1d(c, stride * 2);

    const int in1 = c[stride], in3 = c[3 * stride];
    const int in5 = c[5 * stride], in7 = c[7 * stride];

    int t4a = ((in1 * 799 - in7 * (4017 - 4096) + 2048) >> 12) - in7;
    int t5a = (in5 * 1703 - in3 * 1138 + 1024) >> 11;
    int t6a = (in5 * 1138 + in3 * 1703 + 1024) >> 11;
    int t7a = ((in1 * (4017 - 4096) + in7 * 799 + 2048) >> 12) + in1;

    const int t4 = clip16(t4a + t5a);
    t5a = clip16(t4a - t5a);
    const int t7 = clip16(t7a + t6a);
    t6a = clip16(t7a - t6a);

    const int t5 = ((t6a - t5a) * 181 + 128) >> 8;
    const int t6 = ((t6a + t5a) * 181 + 128) >> 8;

    const int t0 = c[0], t1 = c[2 * stride], t2 = c[4 * stride], t3 = c[6 * stride];

    c[0] = clip16(t0 + t7);
    c[stride] = clip16(t1 + t6);
    c[2 * stride] = clip16(t2 + t5);
    c[3 * stride] = clip16(t3 + t4);
    c[4 * stride] = clip16(t3 - t4);
    c[5 * stride] = clip16(t2 - t5);
    c[6 * stride] = clip16(t1 - t6);
    c[7 * stride] = clip16(t0 - t7);
}

// 16 点：dav1d inv_dct16_1d_internal_c（tx64 = 0）。
inline void idct16_1d(int32_t* c, int stride) {
    using idct_detail::clip16;
    idct8_1d(c, stride * 2);

    const int in1 = c[stride], in3 = c[3 * stride];
    const int in5 = c[5 * stride], in7 = c[7 * stride];
    const int in9 = c[9 * stride], in11 = c[11 * stride];
    const int in13 = c[13 * stride], in15 = c[15 * stride];

    int t8a = ((in1 * 401 - in15 * (4076 - 4096) + 2048) >> 12) - in15;
    int t9a = (in9 * 1583 - in7 * 1299 + 1024) >> 11;
    int t10a = ((in5 * 1931 - in11 * (3612 - 4096) + 2048) >> 12) - in11;
    int t11a = ((in13 * (3920 - 4096) - in3 * 1189 + 2048) >> 12) + in13;
    int t12a = ((in13 * 1189 + in3 * (3920 - 4096) + 2048) >> 12) + in3;
    int t13a = ((in5 * (3612 - 4096) + in11 * 1931 + 2048) >> 12) + in5;
    int t14a = (in9 * 1299 + in7 * 1583 + 1024) >> 11;
    int t15a = ((in1 * (4076 - 4096) + in15 * 401 + 2048) >> 12) + in1;

    int t8 = clip16(t8a + t9a);
    int t9 = clip16(t8a - t9a);
    int t10 = clip16(t11a - t10a);
    int t11 = clip16(t11a + t10a);
    int t12 = clip16(t12a + t13a);
    int t13 = clip16(t12a - t13a);
    int t14 = clip16(t15a - t14a);
    int t15 = clip16(t15a + t14a);

    t9a = ((t14 * 1567 - t9 * (3784 - 4096) + 2048) >> 12) - t9;
    t14a = ((t14 * (3784 - 4096) + t9 * 1567 + 2048) >> 12) + t14;
    t10a = ((-(t13 * (3784 - 4096) + t10 * 1567) + 2048) >> 12) - t13;
    t13a = ((t13 * 1567 - t10 * (3784 - 4096) + 2048) >> 12) - t10;

    t8a = clip16(t8 + t11);
    t9 = clip16(t9a + t10a);
    t10 = clip16(t9a - t10a);
    t11a = clip16(t8 - t11);
    t12a = clip16(t15 - t12);
    t13 = clip16(t14a - t13a);
    t14 = clip16(t14a + t13a);
    t15a = clip16(t15 + t12);

    t10a = ((t13 - t10) * 181 + 128) >> 8;
    t13a = ((t13 + t10) * 181 + 128) >> 8;
    t11 = ((t12a - t11a) * 181 + 128) >> 8;
    t12 = ((t12a + t11a) * 181 + 128) >> 8;

    const int t0 = c[0], t1 = c[2 * stride], t2 = c[4 * stride], t3 = c[6 * stride];
    const int t4 = c[8 * stride], t5 = c[10 * stride], t6 = c[12 * stride],
              t7 = c[14 * stride];

    c[0] = clip16(t0 + t15a);
    c[stride] = clip16(t1 + t14);
    c[2 * stride] = clip16(t2 + t13a);
    c[3 * stride] = clip16(t3 + t12);
    c[4 * stride] = clip16(t4 + t11);
    c[5 * stride] = clip16(t5 + t10a);
    c[6 * stride] = clip16(t6 + t9);
    c[7 * stride] = clip16(t7 + t8a);
    c[8 * stride] = clip16(t7 - t8a);
    c[9 * stride] = clip16(t6 - t9);
    c[10 * stride] = clip16(t5 - t10a);
    c[11 * stride] = clip16(t4 - t11);
    c[12 * stride] = clip16(t3 - t12);
    c[13 * stride] = clip16(t2 - t13a);
    c[14 * stride] = clip16(t1 - t14);
    c[15 * stride] = clip16(t0 - t15a);
}

// ---------------------------------------------------------------- 32 / 64 点
// 32x32 与 64x64 的规范核。dav1d 把它们写成「16 点内部核 + 一层蝶形」，
// 64x64 再套一层、用 tx64=1 那一档：奇数项直接算 (in * c + 2048) >> 12，
// 不读对应的偶数输入（64x64 里那些输入根本不存在），系数表也换成 64 点档
// （201 / 2751 / 4091 这些）。所以 tx64 那一份必须原样搬，不能拿 16 点核
// 拼出来——拼出来的值在 64x64 上会系统性偏 1~2 个电平，一帧帧滚成灰雾。
namespace idct_detail {

// dav1d inv_dct4_1d_internal_c（tx64 = 1）。
inline void dct4_x64(std::int32_t* c, int stride) {
    const int in0 = c[0], in1 = c[stride];
    const int t0 = (in0 * 181 + 128) >> 8;
    const int t2 = (in1 * 1567 + 2048) >> 12;
    const int t3 = (in1 * 3784 + 2048) >> 12;
    c[0] = clip16(t0 + t3);
    c[stride] = clip16(t0 + t2);
    c[2 * stride] = clip16(t0 - t2);
    c[3 * stride] = clip16(t0 - t3);
}

// dav1d inv_dct8_1d_internal_c。
inline void dct8_i(std::int32_t* c, int stride, bool tx64) {
    if (tx64) {
        dct4_x64(c, stride << 1);
    } else {
        idct4_1d(c, stride << 1);
    }
    const int in1 = c[1 * stride], in3 = c[3 * stride];
    int t4a, t5a, t6a, t7a;
    if (tx64) {
        t4a = (in1 * 799 + 2048) >> 12;
        t5a = (in3 * -2276 + 2048) >> 12;
        t6a = (in3 * 3406 + 2048) >> 12;
        t7a = (in1 * 4017 + 2048) >> 12;
    } else {
        const int in5 = c[5 * stride], in7 = c[7 * stride];
        t4a = ((in1 * 799 - in7 * (4017 - 4096) + 2048) >> 12) - in7;
        t5a = (in5 * 1703 - in3 * 1138 + 1024) >> 11;
        t6a = (in5 * 1138 + in3 * 1703 + 1024) >> 11;
        t7a = ((in1 * (4017 - 4096) + in7 * 799 + 2048) >> 12) + in1;
    }
    const int t4 = clip16(t4a + t5a);
    t5a = clip16(t4a - t5a);
    const int t7 = clip16(t7a + t6a);
    t6a = clip16(t7a - t6a);
    const int t5 = (((t6a - t5a) * 181) + 128) >> 8;
    const int t6 = (((t6a + t5a) * 181) + 128) >> 8;
    const int t0 = c[0 * stride];
    const int t1 = c[2 * stride];
    const int t2 = c[4 * stride];
    const int t3 = c[6 * stride];
    c[0 * stride] = clip16(t0 + t7);
    c[1 * stride] = clip16(t1 + t6);
    c[2 * stride] = clip16(t2 + t5);
    c[3 * stride] = clip16(t3 + t4);
    c[4 * stride] = clip16(t3 - t4);
    c[5 * stride] = clip16(t2 - t5);
    c[6 * stride] = clip16(t1 - t6);
    c[7 * stride] = clip16(t0 - t7);
}

// dav1d inv_dct16_1d_internal_c。
inline void dct16_i(std::int32_t* c, int stride, bool tx64) {
    dct8_i(c, stride << 1, tx64);
    const int in1 = c[1 * stride], in3 = c[3 * stride];
    const int in5 = c[5 * stride], in7 = c[7 * stride];
    int t8a, t9a, t10a, t11a, t12a, t13a, t14a, t15a;
    if (tx64) {
        t8a = (in1 * 401 + 2048) >> 12;
        t9a = (in7 * -2598 + 2048) >> 12;
        t10a = (in5 * 1931 + 2048) >> 12;
        t11a = (in3 * -1189 + 2048) >> 12;
        t12a = (in3 * 3920 + 2048) >> 12;
        t13a = (in5 * 3612 + 2048) >> 12;
        t14a = (in7 * 3166 + 2048) >> 12;
        t15a = (in1 * 4076 + 2048) >> 12;
    } else {
        const int in9 = c[9 * stride], in11 = c[11 * stride];
        const int in13 = c[13 * stride], in15 = c[15 * stride];
        t8a = ((in1 * 401 - in15 * (4076 - 4096) + 2048) >> 12) - in15;
        t9a = (in9 * 1583 - in7 * 1299 + 1024) >> 11;
        t10a = ((in5 * 1931 - in11 * (3612 - 4096) + 2048) >> 12) - in11;
        t11a = ((in13 * (3920 - 4096) - in3 * 1189 + 2048) >> 12) + in13;
        t12a = ((in13 * 1189 + in3 * (3920 - 4096) + 2048) >> 12) + in3;
        t13a = ((in5 * (3612 - 4096) + in11 * 1931 + 2048) >> 12) + in5;
        t14a = (in9 * 1299 + in7 * 1583 + 1024) >> 11;
        t15a = ((in1 * (4076 - 4096) + in15 * 401 + 2048) >> 12) + in1;
    }
    int t8 = clip16(t8a + t9a);
    int t9 = clip16(t8a - t9a);
    int t10 = clip16(t11a - t10a);
    int t11 = clip16(t11a + t10a);
    int t12 = clip16(t12a + t13a);
    int t13 = clip16(t12a - t13a);
    int t14 = clip16(t15a - t14a);
    int t15 = clip16(t15a + t14a);
    t9a = ((t14 * 1567 - t9 * (3784 - 4096) + 2048) >> 12) - t9;
    t14a = ((t14 * (3784 - 4096) + t9 * 1567 + 2048) >> 12) + t14;
    t10a = ((-(t13 * (3784 - 4096) + t10 * 1567) + 2048) >> 12) - t13;
    t13a = ((t13 * 1567 - t10 * (3784 - 4096) + 2048) >> 12) - t10;
    t8a = clip16(t8 + t11);
    t9 = clip16(t9a + t10a);
    t10 = clip16(t9a - t10a);
    t11a = clip16(t8 - t11);
    t12a = clip16(t15 - t12);
    t13 = clip16(t14a - t13a);
    t14 = clip16(t14a + t13a);
    t15a = clip16(t15 + t12);
    t10a = (((t13 - t10) * 181) + 128) >> 8;
    t13a = (((t13 + t10) * 181) + 128) >> 8;
    t11 = (((t12a - t11a) * 181) + 128) >> 8;
    t12 = (((t12a + t11a) * 181) + 128) >> 8;
    const int t0 = c[0 * stride];
    const int t1 = c[2 * stride];
    const int t2 = c[4 * stride];
    const int t3 = c[6 * stride];
    const int t4 = c[8 * stride];
    const int t5 = c[10 * stride];
    const int t6 = c[12 * stride];
    const int t7 = c[14 * stride];
    c[0 * stride] = clip16(t0 + t15a);
    c[1 * stride] = clip16(t1 + t14);
    c[2 * stride] = clip16(t2 + t13a);
    c[3 * stride] = clip16(t3 + t12);
    c[4 * stride] = clip16(t4 + t11);
    c[5 * stride] = clip16(t5 + t10a);
    c[6 * stride] = clip16(t6 + t9);
    c[7 * stride] = clip16(t7 + t8a);
    c[8 * stride] = clip16(t7 - t8a);
    c[9 * stride] = clip16(t6 - t9);
    c[10 * stride] = clip16(t5 - t10a);
    c[11 * stride] = clip16(t4 - t11);
    c[12 * stride] = clip16(t3 - t12);
    c[13 * stride] = clip16(t2 - t13a);
    c[14 * stride] = clip16(t1 - t14);
    c[15 * stride] = clip16(t0 - t15a);
}

// dav1d inv_dct32_1d_internal_c（64 点就是它 tx64 = 1 那一档）。
inline void dct32_i(std::int32_t* c, int stride, bool tx64) {
    dct16_i(c, stride << 1, tx64);
    const int in1 = c[1 * stride], in3 = c[3 * stride];
    const int in5 = c[5 * stride], in7 = c[7 * stride];
    const int in9 = c[9 * stride], in11 = c[11 * stride];
    const int in13 = c[13 * stride], in15 = c[15 * stride];
    int t16a, t17a, t18a, t19a, t20a, t21a, t22a, t23a;
    int t24a, t25a, t26a, t27a, t28a, t29a, t30a, t31a;
    if (tx64) {
        t16a = (in1 * 201 + 2048) >> 12;
        t17a = (in15 * -2751 + 2048) >> 12;
        t18a = (in9 * 1751 + 2048) >> 12;
        t19a = (in7 * -1380 + 2048) >> 12;
        t20a = (in5 * 995 + 2048) >> 12;
        t21a = (in11 * -2106 + 2048) >> 12;
        t22a = (in13 * 2440 + 2048) >> 12;
        t23a = (in3 * -601 + 2048) >> 12;
        t24a = (in3 * 4052 + 2048) >> 12;
        t25a = (in13 * 3290 + 2048) >> 12;
        t26a = (in11 * 3513 + 2048) >> 12;
        t27a = (in5 * 3973 + 2048) >> 12;
        t28a = (in7 * 3857 + 2048) >> 12;
        t29a = (in9 * 3703 + 2048) >> 12;
        t30a = (in15 * 3035 + 2048) >> 12;
        t31a = (in1 * 4091 + 2048) >> 12;
    } else {
        const int in17 = c[17 * stride], in19 = c[19 * stride];
        const int in21 = c[21 * stride], in23 = c[23 * stride];
        const int in25 = c[25 * stride], in27 = c[27 * stride];
        const int in29 = c[29 * stride], in31 = c[31 * stride];
        t16a = ((in1 * 201 - in31 * (4091 - 4096) + 2048) >> 12) - in31;
        t17a = ((in17 * (3035 - 4096) - in15 * 2751 + 2048) >> 12) + in17;
        t18a = ((in9 * 1751 - in23 * (3703 - 4096) + 2048) >> 12) - in23;
        t19a = ((in25 * (3857 - 4096) - in7 * 1380 + 2048) >> 12) + in25;
        t20a = ((in5 * 995 - in27 * (3973 - 4096) + 2048) >> 12) - in27;
        t21a = ((in21 * (3513 - 4096) - in11 * 2106 + 2048) >> 12) + in21;
        t22a = (in13 * 1220 - in19 * 1645 + 1024) >> 11;
        t23a = ((in29 * (4052 - 4096) - in3 * 601 + 2048) >> 12) + in29;
        t24a = ((in29 * 601 + in3 * (4052 - 4096) + 2048) >> 12) + in3;
        t25a = (in13 * 1645 + in19 * 1220 + 1024) >> 11;
        t26a = ((in21 * 2106 + in11 * (3513 - 4096) + 2048) >> 12) + in11;
        t27a = ((in5 * (3973 - 4096) + in27 * 995 + 2048) >> 12) + in5;
        t28a = ((in25 * 1380 + in7 * (3857 - 4096) + 2048) >> 12) + in7;
        t29a = ((in9 * (3703 - 4096) + in23 * 1751 + 2048) >> 12) + in9;
        t30a = ((in17 * 2751 + in15 * (3035 - 4096) + 2048) >> 12) + in15;
        t31a = ((in1 * (4091 - 4096) + in31 * 201 + 2048) >> 12) + in1;
    }
    int t16 = clip16(t16a + t17a);
    int t17 = clip16(t16a - t17a);
    int t18 = clip16(t19a - t18a);
    int t19 = clip16(t19a + t18a);
    int t20 = clip16(t20a + t21a);
    int t21 = clip16(t20a - t21a);
    int t22 = clip16(t23a - t22a);
    int t23 = clip16(t23a + t22a);
    int t24 = clip16(t24a + t25a);
    int t25 = clip16(t24a - t25a);
    int t26 = clip16(t27a - t26a);
    int t27 = clip16(t27a + t26a);
    int t28 = clip16(t28a + t29a);
    int t29 = clip16(t28a - t29a);
    int t30 = clip16(t31a - t30a);
    int t31 = clip16(t31a + t30a);
    t17a = ((t30 * 799 - t17 * (4017 - 4096) + 2048) >> 12) - t17;
    t30a = ((t30 * (4017 - 4096) + t17 * 799 + 2048) >> 12) + t30;
    t18a = ((-(t29 * (4017 - 4096) + t18 * 799) + 2048) >> 12) - t29;
    t29a = ((t29 * 799 - t18 * (4017 - 4096) + 2048) >> 12) - t18;
    t21a = (t26 * 1703 - t21 * 1138 + 1024) >> 11;
    t26a = (t26 * 1138 + t21 * 1703 + 1024) >> 11;
    t22a = (-(t25 * 1138 + t22 * 1703) + 1024) >> 11;
    t25a = (t25 * 1703 - t22 * 1138 + 1024) >> 11;
    t16a = clip16(t16 + t19);
    t17 = clip16(t17a + t18a);
    t18 = clip16(t17a - t18a);
    t19a = clip16(t16 - t19);
    t20a = clip16(t23 - t20);
    t21 = clip16(t22a - t21a);
    t22 = clip16(t22a + t21a);
    t23a = clip16(t23 + t20);
    t24a = clip16(t24 + t27);
    t25 = clip16(t25a + t26a);
    t26 = clip16(t25a - t26a);
    t27a = clip16(t24 - t27);
    t28a = clip16(t31 - t28);
    t29 = clip16(t30a - t29a);
    t30 = clip16(t30a + t29a);
    t31a = clip16(t31 + t28);
    t18a = ((t29 * 1567 - t18 * (3784 - 4096) + 2048) >> 12) - t18;
    t29a = ((t29 * (3784 - 4096) + t18 * 1567 + 2048) >> 12) + t29;
    t19 = ((t28a * 1567 - t19a * (3784 - 4096) + 2048) >> 12) - t19a;
    t28 = ((t28a * (3784 - 4096) + t19a * 1567 + 2048) >> 12) + t28a;
    t20 = ((-(t27a * (3784 - 4096) + t20a * 1567) + 2048) >> 12) - t27a;
    t27 = ((t27a * 1567 - t20a * (3784 - 4096) + 2048) >> 12) - t20a;
    t21a = ((-(t26 * (3784 - 4096) + t21 * 1567) + 2048) >> 12) - t26;
    t26a = ((t26 * 1567 - t21 * (3784 - 4096) + 2048) >> 12) - t21;
    t16 = clip16(t16a + t23a);
    t17a = clip16(t17 + t22);
    t18 = clip16(t18a + t21a);
    t19a = clip16(t19 + t20);
    t20a = clip16(t19 - t20);
    t21 = clip16(t18a - t21a);
    t22a = clip16(t17 - t22);
    t23 = clip16(t16a - t23a);
    t24 = clip16(t31a - t24a);
    t25a = clip16(t30 - t25);
    t26 = clip16(t29a - t26a);
    t27a = clip16(t28 - t27);
    t28a = clip16(t28 + t27);
    t29 = clip16(t29a + t26a);
    t30a = clip16(t30 + t25);
    t31 = clip16(t31a + t24a);
    t20 = (((t27a - t20a) * 181) + 128) >> 8;
    t27 = (((t27a + t20a) * 181) + 128) >> 8;
    t21a = (((t26 - t21) * 181) + 128) >> 8;
    t26a = (((t26 + t21) * 181) + 128) >> 8;
    t22 = (((t25a - t22a) * 181) + 128) >> 8;
    t25 = (((t25a + t22a) * 181) + 128) >> 8;
    t23a = (((t24 - t23) * 181) + 128) >> 8;
    t24a = (((t24 + t23) * 181) + 128) >> 8;
    const int t0 = c[0 * stride];
    const int t1 = c[2 * stride];
    const int t2 = c[4 * stride];
    const int t3 = c[6 * stride];
    const int t4 = c[8 * stride];
    const int t5 = c[10 * stride];
    const int t6 = c[12 * stride];
    const int t7 = c[14 * stride];
    const int t8 = c[16 * stride];
    const int t9 = c[18 * stride];
    const int t10 = c[20 * stride];
    const int t11 = c[22 * stride];
    const int t12 = c[24 * stride];
    const int t13 = c[26 * stride];
    const int t14 = c[28 * stride];
    const int t15 = c[30 * stride];
    c[0 * stride] = clip16(t0 + t31);
    c[1 * stride] = clip16(t1 + t30a);
    c[2 * stride] = clip16(t2 + t29);
    c[3 * stride] = clip16(t3 + t28a);
    c[4 * stride] = clip16(t4 + t27);
    c[5 * stride] = clip16(t5 + t26a);
    c[6 * stride] = clip16(t6 + t25);
    c[7 * stride] = clip16(t7 + t24a);
    c[8 * stride] = clip16(t8 + t23a);
    c[9 * stride] = clip16(t9 + t22);
    c[10 * stride] = clip16(t10 + t21a);
    c[11 * stride] = clip16(t11 + t20);
    c[12 * stride] = clip16(t12 + t19a);
    c[13 * stride] = clip16(t13 + t18);
    c[14 * stride] = clip16(t14 + t17a);
    c[15 * stride] = clip16(t15 + t16);
    c[16 * stride] = clip16(t15 - t16);
    c[17 * stride] = clip16(t14 - t17a);
    c[18 * stride] = clip16(t13 - t18);
    c[19 * stride] = clip16(t12 - t19a);
    c[20 * stride] = clip16(t11 - t20);
    c[21 * stride] = clip16(t10 - t21a);
    c[22 * stride] = clip16(t9 - t22);
    c[23 * stride] = clip16(t8 - t23a);
    c[24 * stride] = clip16(t7 - t24a);
    c[25 * stride] = clip16(t6 - t25);
    c[26 * stride] = clip16(t5 - t26a);
    c[27 * stride] = clip16(t4 - t27);
    c[28 * stride] = clip16(t3 - t28a);
    c[29 * stride] = clip16(t2 - t29);
    c[30 * stride] = clip16(t1 - t30a);
    c[31 * stride] = clip16(t0 - t31);
}

}  // namespace idct_detail

// 32x32：inv_dct32_1d_c（tx64 = 0）。
inline void idct32_1d(std::int32_t* c, int stride) {
    idct_detail::dct32_i(c, stride, false);
}

// 64x64：inv_dct64_1d_c —— 32 点内部核按 tx64 = 1、stride 翻倍再跑一遍。
inline void idct64_1d(std::int32_t* c, int stride) {
    idct_detail::dct32_i(c, stride << 1, true);
}

// 反变换 1D 分派：本仓残差一律 DCT_DCT，所以只给 DCT 一条路。
inline void idct_1d(int32_t* c, int stride, int n) {
    switch (n) {
    case 4: idct4_1d(c, stride); break;
    case 8: idct8_1d(c, stride); break;
    case 16: idct16_1d(c, stride); break;
    case 32: idct32_1d(c, stride); break;
    case 64: idct64_1d(c, stride); break;
    default: break;
    }
}

// 两遍之间的移位档；与 dav1d inv_txfm_fn* 第三个参数一一对应。
inline int idct_inter_shift(int w, int h) {
    const int m = std::max(w, h);
    if (m <= 4) return 0;
    if (m <= 8) return 1;
    return 2;
}

// 二维反变换：先按行，再按 idct_inter_shift 移位，再按列，最后 (x+8)>>4。
// in 是已反量化的系数（行主序 w*h），out 是残差信号（行主序 w*h）。
// 与 dav1d inv_txfm_add_c 的顺序完全一致：行 → 移位 → 列 → 收尾。
template <int W, int H>
inline void idct2d_dct(const std::int32_t* in, std::int32_t* out) {
    std::int32_t tmp[static_cast<std::size_t>(W) * H];
    for (int y = 0; y < H; ++y) {
        std::int32_t row[static_cast<std::size_t>(W)];
        for (int x = 0; x < W; ++x) row[x] = in[y * W + x];
        idct_1d(row, 1, W);
        for (int x = 0; x < W; ++x) tmp[y * W + x] = row[x];
    }
    const int shift = idct_inter_shift(W, H);
    if (shift > 0) {
        const int rnd = (1 << shift) >> 1;
        for (int i = 0; i < W * H; ++i)
            tmp[i] = static_cast<std::int32_t>((tmp[i] + rnd) >> shift);
    }
    for (int x = 0; x < W; ++x) {
        std::int32_t col[static_cast<std::size_t>(H)];
        for (int y = 0; y < H; ++y) col[y] = tmp[y * W + x];
        idct_1d(col, 1, H);
        for (int y = 0; y < H; ++y) tmp[y * W + x] = col[y];
    }
    for (int i = 0; i < W * H; ++i)
        out[i] = static_cast<std::int32_t>((tmp[i] + 8) >> 4);
}

}  // namespace termchart::media::encoder::av1

#endif  // TERMCHART_AV1_IDCT_EXACT_HPP
