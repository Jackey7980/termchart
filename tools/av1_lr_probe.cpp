// av1_lr_probe.cpp —— 阶段七探针：8x16 KEY 帧 + 去块 + 亮度 Wiener 环路恢复。
// 用法: av1_lr_probe <level_y> <sharpness> <v0> <v1> <v2> <h0> <h1> <h2>
//                     <out.ivf> <out.yuv>
// 期望 YUV 由本库的「去块 → Wiener」生成，再用 ffmpeg/libdav1d 解码码流逐像素对拍。
// 帧内只有一个 64x64 LR 单元（被帧边界裁到 8x16），因此单元内钳制 == 帧边界语义。
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "media/encoder/av1/bitstream/headers.hpp"
#include "media/encoder/av1/bitstream/ivf_muxer.hpp"
#include "media/encoder/av1/bitstream/obu_header.hpp"
#include "media/encoder/av1/bitstream/tile_group.hpp"
#include "media/encoder/av1/entropy/coef_cdf_data.hpp"
#include "media/encoder/av1/entropy/default_cdf.hpp"
#include "media/encoder/av1/postproc/deblock.hpp"
#include "media/encoder/av1/postproc/loop_restoration.hpp"

using namespace termchart::media::encoder::av1;

int main(int argc, char** argv) {
    if (argc < 11) {
        std::fprintf(stderr,
                     "usage: av1_lr_probe level sharpness v0 v1 v2 h0 h1 h2 ivf yuv\n");
        return 2;
    }
    const int level = std::atoi(argv[1]) & 63;
    const int sharpness = std::atoi(argv[2]) & 7;
    // argv[3] == "none"：帧头 lr_type=NONE、tile 不写 LR 单元。
    // 用于对照验证：此时 dav1d 输出就是 LR 的输入（去块后重建帧）。
    const bool lr_none = std::strcmp(argv[3], "none") == 0;
    Av1WienerParams wiener;
    wiener.v[0] = static_cast<std::int16_t>(lr_none ? 0 : std::atoi(argv[3]));
    wiener.v[1] = static_cast<std::int16_t>(std::atoi(argv[4]));
    wiener.v[2] = static_cast<std::int16_t>(std::atoi(argv[5]));
    wiener.h[0] = static_cast<std::int16_t>(std::atoi(argv[6]));
    wiener.h[1] = static_cast<std::int16_t>(std::atoi(argv[7]));
    wiener.h[2] = static_cast<std::int16_t>(std::atoi(argv[8]));
    // spec 的 subexp 值域：filter_v[0]+5∈[0,15]、[1]+23∈[0,31]、[2]+17∈[0,63]。
    const int t[6] = {wiener.v[0] + 5, wiener.v[1] + 23, wiener.v[2] + 17,
                      wiener.h[0] + 5, wiener.h[1] + 23, wiener.h[2] + 17};
    const int n[6] = {16, 32, 64, 16, 32, 64};
    for (int i = 0; i < 6; ++i) {
        if (t[i] < 0 || t[i] >= n[i]) {
            std::fprintf(stderr, "tap %d out of spec range: %d not in [0,%d)\n",
                         i, t[i], n[i]);
            return 2;
        }
    }

    SequenceHeaderConfig seq;
    seq.width = 8;
    seq.height = 16;
    seq.enable_restoration = !lr_none;
    FrameHeaderConfig key;
    key.frame_type = 0;
    key.base_q_idx = 100;
    key.loop_filter_level_y = level;
    key.loop_filter_level_uv = 0;
    key.loop_filter_sharpness = sharpness;
    key.write_lr_params = !lr_none;
    key.lr_type_y = 2;  // WIENER（spec 枚举：1 是 SWITCHABLE）
    key.lr_unit_shift = 0;  // 64px 单元

    Residual8x8 residual;
    residual.coeff[0] = 9;
    residual.coeff[kScan8x8[1]] = 21;
    residual.coeff[kScan8x8[2]] = -14;
    residual.coeff[kScan8x8[6]] = 11;
    BlockMode8x8 mode_b;
    mode_b.y_mode = VERT_PRED;

    std::string stream = make_temporal_delimiter();
    stream += make_obu(ObuType::SequenceHeader, write_sequence_header_inter(seq));
    stream += make_temporal_delimiter();
    stream += make_obu(ObuType::FrameHeader, write_frame_header_inter(key));
    stream += make_obu(ObuType::TileGroup,
                       write_tile_group_8x16_lr(residual, mode_b, 0, 0, wiener,
                                                !lr_none));

    const std::string ivf = write_ivf_header(8, 16, 30, 1) +
                            write_ivf_frame(stream, 0);
    FILE* f = std::fopen(argv[9], "wb");
    if (!f) return 1;
    std::fwrite(ivf.data(), 1, ivf.size(), f);
    std::fclose(f);

    auto frame = reconstruct_8x16(residual, mode_b);
    av1_deblock_luma_grid(frame.y.data(), 8, 8, 16,
                          Av1DeblockParams{level, sharpness});
    // argv[11]（可选）：先落盘 LR 输入（去块后、滤波前）的亮度平面。
    if (argc >= 12) {
        f = std::fopen(argv[11], "wb");
        if (!f) return 1;
        std::fwrite(frame.y.data(), 1, 128, f);
        std::fclose(f);
    }
    // LR 单元 = 整帧亮度平面（64x64 单元被 8x16 帧裁剪）。
    av1_lr_wiener_unit(frame.y.data(), 8, frame.y.data(), 8, 8, 16, wiener);

    unsigned char buf[192];
    std::memcpy(buf, frame.y.data(), 128);
    std::memcpy(buf + 128, frame.u.data(), 32);
    std::memcpy(buf + 160, frame.v.data(), 32);
    f = std::fopen(argv[10], "wb");
    if (!f) return 1;
    std::fwrite(buf, 1, sizeof(buf), f);
    std::fclose(f);
    return 0;
}
