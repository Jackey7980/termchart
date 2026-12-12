// av1_stage8_probe.cpp —— 阶段八探针：KEY(prediction-only) + INTER(块级 ME/RDO) 两帧。
// 用法: av1_stage8_probe <dx_q3> <dy_q3> <out.ivf> <out.yuv>
//                       [interp_filter 0..3] [base_q_idx] [me_range]
// INTER 帧合成 = KEY 源纹理按 (dx,dy)（1/8 亮度样点）的亚像素平移，
// ME/RDO 的决策全部来自编码主循环（无任何命令行 MV 注入）。
// 期望 YUV = KEY 重建 + INTER 重建（本地与解码端同构），供 ffmpeg/libdav1d 对拍。
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "media/encoder/av1/bitstream/headers.hpp"
#include "media/encoder/av1/bitstream/ivf_muxer.hpp"
#include "media/encoder/av1/bitstream/obu_header.hpp"
#include "media/encoder/av1/encoder/intra_encoder.hpp"
#include "media/encoder/av1/encoder/inter_encoder.hpp"

using namespace termchart::media::encoder::av1;

namespace {

constexpr int kSize = 64;

// 确定性合成纹理：梯度底 + 伪随机斑块（ME/RDO 需要可辨识的内容）。
PlaneFrame420 synth_key() {
    PlaneFrame420 f;
    f.width = kSize;
    f.height = kSize;
    f.y.assign(static_cast<std::size_t>(kSize) * kSize, 0);
    f.u.assign(static_cast<std::size_t>(kSize / 2) * (kSize / 2), 128);
    f.v.assign(f.u.size(), 128);
    unsigned rng = 0x1234567u;
    const auto next = [&rng]() {
        rng = rng * 1103515245u + 12345u;
        return (rng >> 16) & 0xFF;
    };
    for (int y = 0; y < kSize; ++y) {
        for (int x = 0; x < kSize; ++x) {
            int v = (x * 3 + y * 2) % 256;
            // 8x8 斑块，值域错开，制造可搜索的块结构。
            const int bx = x / 8, by = y / 8;
            if (((bx * 7 + by * 13 + (bx ^ by)) % 3) == 0) {
                v = static_cast<int>(next());
            }
            f.y[static_cast<std::size_t>(y) * kSize +
                static_cast<std::size_t>(x)] = static_cast<std::uint8_t>(v);
        }
    }
    for (int cy = 0; cy < kSize / 2; ++cy) {
        for (int cx = 0; cx < kSize / 2; ++cx) {
            const int v = 96 + ((cx * 5 + cy * 3) % 64);
            f.u[static_cast<std::size_t>(cy) * (kSize / 2) +
                static_cast<std::size_t>(cx)] = static_cast<std::uint8_t>(v);
            f.v[static_cast<std::size_t>(cy) * (kSize / 2) +
                static_cast<std::size_t>(cx)] =
                static_cast<std::uint8_t>(224 - ((cx * 3 + cy * 5) % 64));
        }
    }
    return f;
}

// KEY 源纹理按 (dx,dy) 的 1/8 样点平移（解码端同构 MC；MC 基元限制块宽
// <=8，按 8x8 亮度 / 4x4 色度逐块平移，块级 MV 全同即整帧平移）。
PlaneFrame420 shift_frame(const PlaneFrame420& key, int dx, int dy,
                          InterpFilter filter) {
    PlaneFrame420 f;
    f.width = key.width;
    f.height = key.height;
    f.y.assign(key.y.size(), 0);
    f.u.assign(key.u.size(), 0);
    f.v.assign(key.v.size(), 0);
    const int w = key.width, h = key.height;
    const int cw = key.chroma_width(), ch = key.chroma_height();
    for (int by = 0; by < h; by += 8) {
        for (int bx = 0; bx < w; bx += 8) {
            inter_predict_block(
                key.y.data(), w, w, h,
                f.y.data() + static_cast<std::size_t>(by) *
                        static_cast<std::size_t>(w) +
                    static_cast<std::size_t>(bx),
                w, 8, 8, dx, dy, filter);
        }
    }
    for (int by = 0; by < ch; by += 4) {
        for (int bx = 0; bx < cw; bx += 4) {
            inter_predict_chroma(
                key.u.data(), key.v.data(), cw, cw, ch,
                f.u.data() + static_cast<std::size_t>(by) *
                        static_cast<std::size_t>(cw) +
                    static_cast<std::size_t>(bx),
                f.v.data() + static_cast<std::size_t>(by) *
                        static_cast<std::size_t>(cw) +
                    static_cast<std::size_t>(bx),
                cw, 4, 4, dx, dy, filter);
        }
    }
    return f;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 5) {
        std::fprintf(stderr,
                     "usage: av1_stage8_probe dx_q3 dy_q3 ivf yuv "
                     "[filter] [base_q_idx] [me_range]\n");
        return 2;
    }
    const int dx = std::atoi(argv[1]);
    const int dy = std::atoi(argv[2]);
    const int filter_idx = argc > 5 ? std::atoi(argv[5]) & 3 : 0;
    const InterpFilter filter = filter_idx == 1   ? InterpFilter::Smooth
                                : filter_idx == 2 ? InterpFilter::Sharp
                                : filter_idx == 3 ? InterpFilter::Bilinear
                                                  : InterpFilter::Regular;
    const int base_q_idx = argc > 6 ? std::atoi(argv[6]) : 100;
    const int me_range = argc > 7 ? std::atoi(argv[7]) : 12;

    const PlaneFrame420 key_src = synth_key();
    IntraEncodeOptions key_opts;
    key_opts.base_q_idx = base_q_idx;
    // 第 9 个参数：1=只写预测（默认，历史逐像素基线），0=带残差。
    key_opts.prediction_only = argc > 8 ? std::atoi(argv[8]) != 0 : true;
    const IntraEncodeResult key = encode_intra_frame(key_src, key_opts);
    if (key.tile_data.empty()) return 1;

    const PlaneFrame420 inter_src = shift_frame(key_src, dx, dy, filter);
    InterEncodeOptions inter_opts;
    inter_opts.base_q_idx = base_q_idx;
    inter_opts.filter = filter;
    inter_opts.me_range = me_range;
    const InterEncodeResult inter =
        encode_inter_frame(inter_src, key.recon, inter_opts);
    if (inter.tile_data.empty()) return 1;

    SequenceHeaderConfig seq;
    seq.width = kSize;
    seq.height = kSize;
    seq.inter_frames = true;
    FrameHeaderConfig key_hdr;
    key_hdr.frame_type = 0;
    key_hdr.base_q_idx = base_q_idx;
    key_hdr.width = kSize;
    key_hdr.height = kSize;
    FrameHeaderConfig inter_hdr;
    inter_hdr.frame_type = 1;
    inter_hdr.base_q_idx = base_q_idx;
    inter_hdr.width = kSize;
    inter_hdr.height = kSize;
    inter_hdr.interp_filter = filter_idx;

    std::string stream = make_temporal_delimiter();
    stream += make_obu(ObuType::SequenceHeader, write_sequence_header_inter(seq));
    stream += make_temporal_delimiter();
    stream += make_obu(ObuType::FrameHeader, write_frame_header_inter(key_hdr));
    stream += make_obu(ObuType::TileGroup, key.tile_data);
    std::string second = make_temporal_delimiter();
    second += make_obu(ObuType::FrameHeader, write_frame_header_inter(inter_hdr));
    second += make_obu(ObuType::TileGroup, inter.tile_data);

    std::string ivf = write_ivf_header(kSize, kSize, 30, 2);
    ivf += write_ivf_frame(stream, 0);
    ivf += write_ivf_frame(second, 1);
    FILE* f = std::fopen(argv[3], "wb");
    if (!f) return 1;
    std::fwrite(ivf.data(), 1, ivf.size(), f);
    std::fclose(f);

    // 期望：KEY 重建 + INTER 重建（4:2:0，64x64 → 4096 + 1024 + 1024 每帧）。
    std::string yuv;
    const auto append_frame = [&](const PlaneFrame420& p) {
        yuv.append(reinterpret_cast<const char*>(p.y.data()),
                   static_cast<std::size_t>(p.y.size()));
        yuv.append(reinterpret_cast<const char*>(p.u.data()),
                   static_cast<std::size_t>(p.u.size()));
        yuv.append(reinterpret_cast<const char*>(p.v.data()),
                   static_cast<std::size_t>(p.v.size()));
    };
    append_frame(key.recon);
    append_frame(inter.recon);
    f = std::fopen(argv[4], "wb");
    if (!f) return 1;
    std::fwrite(yuv.data(), 1, yuv.size(), f);
    std::fclose(f);
    return 0;
}
