// AV1 残差编码所需的规范表。与 base_q_idx 相关的系数 CDF 按 qcat 分 4 套，
// 见 coef_qcat_data.hpp（生成物）；本文件只放与 qidx 无关的常量与选表入口。
#ifndef TERMCHART_AV1_COEF_TABLES_HPP
#define TERMCHART_AV1_COEF_TABLES_HPP
#include <cstdint>

#include "coef_qcat_data.hpp"

namespace termchart::media::encoder::av1 {
inline constexpr std::uint16_t kScan8x8[64] = {
    0, 8, 1, 2, 9, 16, 24, 17, 10, 3, 4, 11, 18, 25, 32, 40,
    33, 26, 19, 12, 5, 6, 13, 20, 27, 34, 41, 48, 56, 49, 42, 35,
    28, 21, 14, 7, 15, 22, 29, 36, 43, 50, 57, 58, 51, 44, 37, 30,
    23, 31, 38, 45, 52, 59, 60, 53, 46, 39, 47, 54, 61, 62, 55, 63,
};
// 亮度 skip 上下文：行取上方两个 4x4 的 level 和，列取左方两个，均截到 4。
inline constexpr std::uint8_t kSkipCtxLuma[5][5] = {
    {1, 2, 2, 2, 3},
    {2, 4, 4, 4, 5},
    {2, 4, 4, 4, 5},
    {2, 4, 4, 4, 5},
    {3, 5, 5, 5, 6},
};
// reduced_tx_set=1 ? txtp_intra2，4 符号均匀 CDF；DCT_DCT 的索引为 1。
inline constexpr std::uint16_t kTxTypeIntra8x8Smooth[4] = {
    26214, 19661, 13107, 6554,
};
// 帧间 8x8 在 reduced_txp_set 下走 txtp_inter3[t_dim->min=1] 这条 2 符号路径
// （符号 1 ? DCT_DCT，0 ? IDTX）。默认 CDF 给符号 0 的概率是 4167/32768，
// 本仓 write_bool 的第二个参数是「符号 1 的概率」，故取 32768-4167。
// 布尔 CDF 两项：[f_one, count]；dav1d txtp_inter3 的自适应表。
inline constexpr std::uint16_t kTxTypeInter8x8[2] = {
    28601, 0,
};
inline constexpr std::uint8_t kLoCtxOffsetSquare[5][5] = {
    {0, 1, 6, 6, 21}, {1, 6, 6, 21, 21}, {6, 6, 21, 21, 21},
    {6, 21, 21, 21, 21}, {21, 21, 21, 21, 21},
};

// 一套与 base_q_idx 绑定的系数 CDF 视图。dav1d 按
//   qcat = (qidx > 20) + (qidx > 60) + (qidx > 120)
// 从 default_coef_cdf[4] 选表，因此 20/60/120 两侧的码流完全不同，选错表
// 会让解码端从第一个符号起就分叉。
struct CoefCdfSet {
    const std::uint16_t* eob_bin;               // [8]，7 个符号
    const std::uint16_t (*eob_hi_bit)[2];       // [9][2]
    const std::uint16_t (*eob_base_tok)[4];     // [4][4]，3 个符号
    const std::uint16_t (*base_tok)[4];         // [41][4]，4 个符号
    const std::uint16_t (*br_tok)[4];           // [21][4]，4 个符号
    const std::uint16_t (*dc_sign)[2];          // [3][2]
    const std::uint16_t (*skip_luma8x8)[2];     // [13][2]
    const std::uint16_t (*skip_chroma4x4)[2];   // [1][2]
};

constexpr int coef_qcat(int base_q_idx) noexcept {
    return (base_q_idx > 20) + (base_q_idx > 60) + (base_q_idx > 120);
}

constexpr CoefCdfSet coef_cdf_set(int base_q_idx) noexcept {
    const int q = coef_qcat(base_q_idx);
    return CoefCdfSet{
        kCoefEobBin64Q[q],
        kCoefEobHiBitQ[q],
        kCoefEobBaseTokQ[q],
        kCoefBaseTokQ[q],
        kCoefBrTokQ[q],
        kCoefDcSignQ[q],
        kCoefSkipQ[q][1],       // 亮度 8x8 → t_dim->ctx = 1
        &kCoefSkipQ[q][0][7],   // 色度 4x4 → t_dim->ctx = 0、首块 sctx = 7
    };
}

inline constexpr CoefCdfSet kCoefCdfQ100 = coef_cdf_set(100);
}  // namespace termchart::media::encoder::av1
#endif  // TERMCHART_AV1_COEF_TABLES_HPP
