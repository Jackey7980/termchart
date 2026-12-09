// av1_cdef_probe.cpp —— 阶段七探针：8x16 KEY 帧 + 去块 + CDEF。
// 用法: av1_cdef_probe <level_y> <sharpness> <pri> <sec> <damping_minus_3>
//                      <cdef_bits> <cdef_idx> <out.ivf> <out.yuv>
// 期望 YUV 由本库的「去块 → CDEF」生成，再用 ffmpeg/libdav1d 解码码流逐像素对拍。
// 块 A（上 8x8）skip=0 ⇒ 进 CDEF；块 B（下 8x8）skip=1 ⇒ 不进 noskip 掩码。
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
#include "media/encoder/av1/postproc/cdef.hpp"
#include "media/encoder/av1/postproc/deblock.hpp"

using namespace termchart::media::encoder::av1;

int main(int argc, char** argv) {
    if (argc < 10) {
        std::fprintf(stderr,
                     "usage: av1_cdef_probe level sharpness pri sec damping_m3 "
                     "cdef_bits cdef_idx ivf yuv\n");
        return 2;
    }
    const int level = std::atoi(argv[1]) & 63;
    const int sharpness = std::atoi(argv[2]) & 7;
    const int pri = std::atoi(argv[3]) & 15;
    const int sec = std::atoi(argv[4]) & 3;
    const int damping_m3 = std::atoi(argv[5]) & 3;
    const int cdef_bits = std::atoi(argv[6]) & 3;
    const int cdef_idx = std::atoi(argv[7]) & ((1 << cdef_bits) - 1);

    SequenceHeaderConfig seq;
    seq.width = 8;
    seq.height = 16;
    FrameHeaderConfig key;
    key.frame_type = 0;
    key.base_q_idx = 100;
    key.loop_filter_level_y = level;
    key.loop_filter_level_uv = 0;
    key.loop_filter_sharpness = sharpness;
    key.cdef_damping_minus_3 = damping_m3;
    key.cdef_bits = cdef_bits;
    // 每档给同一组亮度强度：这样 cdef_idx 的比特仍被真实读写，但选哪档都一样，
    // 便于把「索引语法」与「滤波结果」两类错位分开定位。
    for (int i = 0; i < (1 << cdef_bits); ++i) {
        key.cdef_y_pri[i] = pri;
        key.cdef_y_sec[i] = sec;
        // 色度 CDEF 尚未接线（4x4 chroma 滤波），先保持 0 强度。
        key.cdef_uv_pri[i] = 0;
        key.cdef_uv_sec[i] = 0;
    }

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
                       write_tile_group_8x16_cdef(residual, mode_b, cdef_bits, cdef_idx));

    const std::string ivf = write_ivf_header(8, 16, 30, 1) +
                            write_ivf_frame(stream, 0);
    FILE* f = std::fopen(argv[8], "wb");
    if (!f) return 1;
    std::fwrite(ivf.data(), 1, ivf.size(), f);
    std::fclose(f);

    auto frame = reconstruct_8x16(residual, mode_b);
    av1_deblock_luma_grid(frame.y.data(), 8, 8, 16,
                          Av1DeblockParams{level, sharpness});
    // 只有块 A（上 8x8，skip=0）参与 CDEF；块 B 保持重建值不动。
    Av1CdefParams sets[1];
    sets[0].pri_strength = pri;
    sets[0].sec_strength = sec == 3 ? 4 : sec;
    sets[0].damping = damping_m3 + 3;
    std::uint8_t coded[2] = {1, 0};
    av1_cdef_plane_blocks(frame.y.data(), 8, 8, 16, sets, 1, coded, nullptr);

    unsigned char buf[192];
    std::memcpy(buf, frame.y.data(), 128);
    std::memcpy(buf + 128, frame.u.data(), 32);
    std::memcpy(buf + 160, frame.v.data(), 32);
    f = std::fopen(argv[9], "wb");
    if (!f) return 1;
    std::fwrite(buf, 1, sizeof(buf), f);
    std::fclose(f);
    return 0;
}
