// cdf_manager.hpp —— 多符号 CDF 编码 / 解码 / 自适应更新
//
// cdf 采用 Q15 逆累积表：cdf[0..n-1] 单调递减，cdf[n-1] == 0（最后一个符号没有下界）。
// 若表在 cdf[n] 处还有一槽，则用作自适应计数（0..32），与规范一致。
#ifndef TERMCHART_SRC_IMAGE_CODEC_AV1_ENTROPY_CDF_MANAGER_HPP
#define TERMCHART_SRC_IMAGE_CODEC_AV1_ENTROPY_CDF_MANAGER_HPP

#include <cstdint>

#include "range_coder.hpp"

namespace termchart::media::encoder::av1 {

// 写入一个符号；cdf 为逆累积表，n 为符号数。
void write_symbol(RangeEncoder& enc, const std::uint16_t* cdf, int n, int symbol);

// 解码一个符号；返回 [0, n) 内的下标。
unsigned read_symbol(RangeDecoder& dec, const std::uint16_t* cdf, int n);

// 编码 / 解码成功后的自适应更新（rate 随计数增长而降低）。
void update_cdf(std::uint16_t* cdf, int n, unsigned symbol);

// 写完 / 读完立即更新 CDF 的状态机封装；编解码端必须成对调用。
void write_symbol_adaptive(RangeEncoder& enc, const std::uint16_t* cdf, int n, int symbol);

// 布尔符号自适应：cdf 指向 2 符号表（[f_one, f_zero, count]），与 dav1d
// dav1d_msac_decode_bool_adapt 的 update_cdf(cdf, 2, bit) 对齐。
void write_bool_adaptive(RangeEncoder& enc, const std::uint16_t* cdf, int bit);
unsigned read_symbol_adaptive(RangeDecoder& dec, const std::uint16_t* cdf, int n);

// 布尔符号解码 + 自适应演进；与 write_bool_adaptive 严格成对。
unsigned read_bool_adaptive(RangeDecoder& dec, const std::uint16_t* cdf);

}  // namespace termchart::media::encoder::av1

#endif  // TERMCHART_SRC_IMAGE_CODEC_AV1_ENTROPY_CDF_MANAGER_HPP
