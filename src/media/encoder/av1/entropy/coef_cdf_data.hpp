// AV1 �в��������Ĺ淶������ base_q_idx ��ص�ϵ�� CDF �� qcat �� 4 �ף�
// �� coef_qcat_data.hpp������������ļ�ֻ���� qidx �޹صĳ�����ѡ����ڡ�
#ifndef TERMCHART_AV1_COEF_TABLES_HPP
#define TERMCHART_AV1_COEF_TABLES_HPP
#include <cstdint>

#include "coef_qcat_data.hpp"

namespace termchart::media::encoder::av1 {
// AV1 Default_Scan_4x4 (spec 8.2.4): diagonal scan order for 4x4 transform
// blocks. In 4:2:0 the chroma block is exactly 4x4, so eob/coeff scanning
// for chroma goes through this table.
inline constexpr std::uint16_t kScan4x4[16] = {
    // Same layout convention as kScan8x8 below: the value is the col-major
    // coefficient index (rc = col * 4 + row), not the raster position.
    // Derived from AV1 Default_Scan_4x4 by rc = (pos % 4) * 4 + (pos / 4).
    0, 4, 1, 2, 5, 8, 12, 9, 6, 3, 7, 10, 13, 14, 11, 15,
};

inline constexpr std::uint16_t kScan8x8[64] = {
    0, 8, 1, 2, 9, 16, 24, 17, 10, 3, 4, 11, 18, 25, 32, 40,
    33, 26, 19, 12, 5, 6, 13, 20, 27, 34, 41, 48, 56, 49, 42, 35,
    28, 21, 14, 7, 15, 22, 29, 36, 43, 50, 57, 58, 51, 44, 37, 30,
    23, 31, 38, 45, 52, 59, 60, 53, 46, 39, 47, 54, 61, 62, 55, 63,
};
// ���� skip �����ģ���ȡ�Ϸ����� 4x4 �� level �ͣ���ȡ�����������ص� 4��
inline constexpr std::uint8_t kSkipCtxLuma[5][5] = {
    {1, 2, 2, 2, 3},
    {2, 4, 4, 4, 5},
    {2, 4, 4, 4, 5},
    {2, 4, 4, 4, 5},
    {3, 5, 5, 5, 6},
};
// reduced_tx_set=1 ? txtp_intra2��4 ���ž��� CDF��DCT_DCT ������Ϊ 1��
inline constexpr std::uint16_t kTxTypeIntra8x8Smooth[4] = {
    26214, 19661, 13107, 6554,
};
// ֡�� 8x8 �� reduced_txp_set ���� txtp_inter3[t_dim->min=1] ���� 2 ����·��
// ������ 1 ? DCT_DCT��0 ? IDTX����Ĭ�� CDF ������ 0 �ĸ����� 4167/32768��
// ���� write_bool �ĵڶ��������ǡ����� 1 �ĸ��ʡ�����ȡ 32768-4167��
// ���� CDF ���[f_one, count]��dav1d txtp_inter3 ������Ӧ����
inline constexpr std::uint16_t kTxTypeInter8x8[2] = {
    28601, 0,
};
inline constexpr std::uint8_t kLoCtxOffsetSquare[5][5] = {
    {0, 1, 6, 6, 21}, {1, 6, 6, 21, 21}, {6, 6, 21, 21, 21},
    {6, 21, 21, 21, 21}, {21, 21, 21, 21, 21},
};

// һ���� base_q_idx �󶨵�ϵ�� CDF ��ͼ��dav1d ��
//   qcat = (qidx > 20) + (qidx > 60) + (qidx > 120)
// �� default_coef_cdf[4] ѡ������� 20/60/120 �����������ȫ��ͬ��ѡ����
// ���ý���˴ӵ�һ��������ͷֲ档
struct CoefCdfSet {
    const std::uint16_t* eob_bin;               // [8]��7 ������
    const std::uint16_t (*eob_hi_bit)[2];       // [9][2]
    const std::uint16_t (*eob_base_tok)[4];     // [4][4]��3 ������
    const std::uint16_t (*base_tok)[4];         // [41][4]��4 ������
    const std::uint16_t (*br_tok)[4];           // [21][4]��4 ������
    const std::uint16_t (*dc_sign)[2];          // [3][2]
    const std::uint16_t (*skip_luma8x8)[2];     // [13][2]
    const std::uint16_t (*skip_chroma4x4)[2];
    // ---- chroma TX_4X4 set (plane=1) ----
    // AV1 keeps a separate CDF row per plane for coeff_base / eob / br / dc_sign.
    // The luma tables cannot stand in here: the first symbol would diverge from
    // the decoder's default table and every following symbol would desync.
    const std::uint16_t* eob_bin_chroma;      // [8]  eob_bin_64 (8x8)
    const std::uint16_t* eob_bin_16_chroma;   // [8]  eob_bin_16 (4x4)
    const std::uint16_t (*eob_hi_bit_chroma)[2];
    const std::uint16_t (*eob_base_tok_chroma)[4];
    const std::uint16_t (*base_tok_chroma)[4];
    const std::uint16_t (*br_tok_chroma)[4];
    const std::uint16_t (*dc_sign_chroma)[2];   // [1][2]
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
        kCoefSkipQ[q][1],       // ���� 8x8 �� t_dim->ctx = 1
        &kCoefSkipQ[q][0][0],   // 基址给 ctx=0 的第一行，调用处再用 sctx 索引；
        // 之前写成 [0][7] 又在外层按 sctx 下标，等于二次偏移 7 行（-14 个 uint16），
        // 取到了 ctx1/sctx1 那一行，色度 skip 概率整错。
        kCoefEobBin64ChromaQ[q],
        kCoefEobBin16ChromaQ[q],
        kCoefEobHiBitChromaQ[q],
        kCoefEobBaseTokChromaQ[q],
        kCoefBaseTokChromaQ[q],
        kCoefBrTokChromaQ[q],
        kCoefDcSignChromaQ[q],   // ɫ�� 4x4 �� t_dim->ctx = 0���׿� sctx = 7
    };
}

inline constexpr CoefCdfSet kCoefCdfQ100 = coef_cdf_set(100);
}  // namespace termchart::media::encoder::av1
#endif  // TERMCHART_AV1_COEF_TABLES_HPP
