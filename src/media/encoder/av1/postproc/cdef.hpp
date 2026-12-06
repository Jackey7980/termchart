// cdef.hpp —— AV1 CDEF：8 方向搜索 + 一级/二级约束滤波（规范 7.9.2）。
#ifndef TERMCHART_SRC_IMAGE_CODEC_AV1_POSTPROC_CDEF_HPP_
#define TERMCHART_SRC_IMAGE_CODEC_AV1_POSTPROC_CDEF_HPP_

#include <cstdint>

namespace termchart::media::encoder::av1 {

struct Av1CdefParams {
    int pri_strength = 0;  // 0..15（帧头 4 bit，经方向方差调整后调用方可先调）
    int sec_strength = 0;  // 0..4（帧头 2 bit，3 表示 4）
    int damping = 5;       // 帧头 cdef_damping_minus_3 + 3
};

// 8x8 块的 8 方向搜索，返回方向 0..7，并通过 var 输出方向方差（供 strength 调整）。
int av1_cdef_find_dir(const std::uint8_t* img, int stride, unsigned* var);

// dav1d adjust_strength 的等价实现：方向方差为 0 时一级强度清零，
// 否则 pri 按方差档位按比例放大（(pri * (4 + i) + 8) >> 4）。
int av1_cdef_adjust_strength(int pri_strength, unsigned var);

// 单个 8x8 块滤波；dst 与 src 可以是同一块的不同缓冲。
// edges 位：1=左 2=右 4=上 8=下；缺边侧按规范填 0x8000 哨兵（不参与约束与 min/max）。
void av1_cdef_filter_8x8(std::uint8_t* dst, int dst_stride,
                         const std::uint8_t* src, int src_stride,
                         int dir, const Av1CdefParams& params, int edges);

// 逐块选择性滤波：coded 非 NULL 时仅对 coded[i] != 0 的 8x8 块滤波
// （对应解码端 noskip_mask：skip 块不参与 CDEF）。set_idx 非 NULL 时按块选强度档。
// 滤波读的是滤波前的整面快照，因此同一平面内多块互不影响。
void av1_cdef_plane_blocks(std::uint8_t* plane, int stride, int w, int h,
                           const Av1CdefParams* sets, int n_sets,
                           const std::uint8_t* coded, const std::uint8_t* set_idx);

// 整个平面全块单档滤波（coded/set_idx 全开放的简写）。
void av1_cdef_plane(std::uint8_t* plane, int stride, int w, int h,
                    const Av1CdefParams& params);

}  // namespace termchart::media::encoder::av1

#endif  // TERMCHART_SRC_IMAGE_CODEC_AV1_POSTPROC_CDEF_HPP_
