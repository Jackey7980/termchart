// loop_restoration.hpp —— AV1 Loop Restoration：Wiener 与 Sgrproj 8-bit 定点核。
#ifndef TERMCHART_SRC_IMAGE_CODEC_AV1_POSTPROC_LOOP_RESTORATION_HPP_
#define TERMCHART_SRC_IMAGE_CODEC_AV1_POSTPROC_LOOP_RESTORATION_HPP_

#include <cstdint>

namespace termchart::media::encoder::av1 {

// 规范 wiener 的 6 个抽头（对称三抽头：filter[0] 对应 ±3、filter[1] 对应 ±2、
// filter[2] 对应 ±1），中心抽头由 128 - 2*(f0+f1+f2) 推出，不单独给出。
// 全 0 表示恒等（中心 128）。
struct Av1WienerParams {
    std::int16_t v[3] = {3, -7, 15};  // filter_v[0..2]
    std::int16_t h[3] = {3, -7, 15};  // filter_h[0..2]
};

// 规范 wiener 两段实现（与 dav1d 的 8-bit 定点路径逐位一致）：
//   水平 7 抽头 → 舍入 (sum + 4) >> 3 并钳到 [0, 8191]；
//   竖直 7 抽头 → 舍入 (sum + 1024) >> 11 并钳到 [0, 255]。
// 边界按「钳制到单元内」扩展：单元覆盖整帧时即帧边界语义（dav1d 同款）。
// 注意：若单元只覆盖帧的一部分，规范要用单元外的真实像素，此处的钳制会偏；
// 生产接线前需换成整平面版本。
void av1_lr_wiener_unit(std::uint8_t* dst, int dst_stride,
                        const std::uint8_t* src, int src_stride,
                        int w, int h, const Av1WienerParams& params);

struct Av1SgrParams {
    int s0 = 0, s1 = 0;  // 3x3 / 5x5 的平滑度（规范 sgr_params 表）
    int w0 = 0, w1 = 0;  // 混合权重（w1 隐含 w0+w1+w2=128）
};

// 引导滤波：3x3 与 5x5 方框均值/方差求 a/b，再按权重混合。
void av1_lr_sgrproj_unit(std::uint8_t* dst, int dst_stride,
                         const std::uint8_t* src, int src_stride,
                         int w, int h, const Av1SgrParams& params);

}  // namespace termchart::media::encoder::av1

#endif  // TERMCHART_SRC_IMAGE_CODEC_AV1_POSTPROC_LOOP_RESTORATION_HPP_
