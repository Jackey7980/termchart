#include "av1_encode.hpp"

#include "../encoder/av1/bitstream/headers.hpp"
#include "../encoder/av1/bitstream/ivf_muxer.hpp"
#include "../encoder/av1/bitstream/obu_header.hpp"
#include "../encoder/av1/bitstream/tile_group.hpp"
#include "../encoder/av1/encoder/intra_encoder.hpp"

namespace termchart::media::image {

std::string encode_av1_minimal_ivf(const Bitmap& frame, Av1MinimalYuv* expected) {
    if (frame.width() != 8 || frame.height() != 8) return {};
    media::encoder::av1::SequenceHeaderConfig seq;
    seq.width = 8;
    seq.height = 8;
    media::encoder::av1::FrameHeaderConfig fh;
    fh.base_q_idx = 100;

    std::string stream = media::encoder::av1::make_temporal_delimiter();
    stream += media::encoder::av1::make_obu(media::encoder::av1::ObuType::SequenceHeader,
                                   media::encoder::av1::write_sequence_header(seq));
    stream += media::encoder::av1::make_temporal_delimiter();
    stream += media::encoder::av1::make_obu(media::encoder::av1::ObuType::FrameHeader,
                                   media::encoder::av1::write_frame_header(fh));
    stream += media::encoder::av1::make_obu(media::encoder::av1::ObuType::TileGroup,
                                   media::encoder::av1::write_tile_group_8x8(false));

    if (expected) {
        // 亮度走与编码器相同的 SMOOTH 预测路径（无邻居时边界填 above=127 /
        // left=129，因此块内是 127/128/129 的渐变，不是纯 128）；色度走 DC，
        // 无邻居时恒为 128。
        expected->y = media::encoder::av1::reconstruct_luma_8x8(media::encoder::av1::Residual8x8{});
        expected->u.fill(128);
        expected->v.fill(128);
    }

    std::string out = media::encoder::av1::write_ivf_header(8, 8, 30, 1);
    out += media::encoder::av1::write_ivf_frame(stream, 0);
    return out;
}

std::string encode_av1_residual_ivf(const media::encoder::av1::Residual8x8& residual,
                                    Av1MinimalYuv* expected, int base_q_idx) {
    media::encoder::av1::SequenceHeaderConfig seq;
    seq.width = 8;
    seq.height = 8;
    media::encoder::av1::FrameHeaderConfig fh;
    fh.base_q_idx = base_q_idx;

    std::string stream = media::encoder::av1::make_temporal_delimiter();
    stream += media::encoder::av1::make_obu(media::encoder::av1::ObuType::SequenceHeader,
                                            media::encoder::av1::write_sequence_header(seq));
    stream += media::encoder::av1::make_temporal_delimiter();
    stream += media::encoder::av1::make_obu(media::encoder::av1::ObuType::FrameHeader,
                                            media::encoder::av1::write_frame_header(fh));
    stream += media::encoder::av1::make_obu(media::encoder::av1::ObuType::TileGroup,
                                            media::encoder::av1::write_tile_group_8x8(residual, false));

    if (expected) {
        expected->y = media::encoder::av1::reconstruct_luma_8x8(residual);
        expected->u.fill(128);
        expected->v.fill(128);
    }

    std::string out = media::encoder::av1::write_ivf_header(8, 8, 30, 1);
    out += media::encoder::av1::write_ivf_frame(stream, 0);
    return out;
}

namespace {

bool av1_frame_size_ok(int w, int h) noexcept {
    // 整帧编码按 64x64 超块遍历、有效网格到 8 像素对齐；任意分辨率都走这条路径
    // （8x8 极小帧由 encode_av1_minimal_ivf 单独处理，这里保留下限一个超块）。
    return w >= 64 && h >= 64;
}

bool av1_qidx_ok(int qidx) noexcept {
    // qindex=0 在 AV1 里不是"量化最细"，而是触发 CodedLossless 切换：
    // 解码端此时的 TxMode 被强制成 ONLY_4X4，且框头里 loop_filter_params /
    // cdef_params / lr_params / read_tx_mode / frame_reference_mode /
    // skip_mode_params 这六段一概不再读取。本编码器只实现了有损帧内路径，
    // 帧头仍按有损写满这六段、变换也仍是自适应尺寸，一旦 qidx=0 整条位流就位移，
    // dav1d 直接报 "Error parsing OBU data"。这里显式拒绝，不做静默降级：
    // 近无损请用 qidx=1（实测 Y 62dB、max 差 2，肉眼等价无损）。
    return qidx >= 1 && qidx <= 255;
}

// 一帧的 OBU 序列（TD + [seq] + TD + frame header + tile group）。
// with_sequence_header 仅首帧为真：AV1 的序列头只需出现一次。
std::string make_av1_frame_stream(const Bitmap& frame,
                                  const Av1FrameEncodeOptions& options,
                                  bool with_sequence_header,
                                  Av1FrameYuv* expected) {
    const int w = static_cast<int>(frame.width());
    const int h = static_cast<int>(frame.height());
    if (!av1_frame_size_ok(w, h)) return {};
    if (!av1_qidx_ok(options.base_q_idx)) return {};

    media::encoder::av1::IntraEncodeOptions intra;
    intra.base_q_idx = options.base_q_idx;
    intra.lambda_div = options.lambda_div;
    intra.rdo_mode = options.rdo_mode;
    intra.rdo_partition = options.rdo_partition;
    intra.prediction_only = options.prediction_only;
    const media::encoder::av1::IntraEncodeResult encoded =
        media::encoder::av1::encode_intra_frame(media::encoder::av1::bitmap_to_yuv420(frame), intra);
    if (encoded.tile_data.empty()) return {};

    media::encoder::av1::SequenceHeaderConfig seq;
    seq.width = w;
    seq.height = h;
    seq.inter_frames = true;
    media::encoder::av1::FrameHeaderConfig fh;
    fh.base_q_idx = options.base_q_idx;
    fh.width = w;
    fh.height = h;
    // 显示尺寸只在与编码尺寸不同时才写进帧头（headers.cpp 内部再判一次）。
    fh.render_width = options.render_width;
    fh.render_height = options.render_height;

    std::string stream = media::encoder::av1::make_temporal_delimiter();
    if (with_sequence_header) {
        stream += media::encoder::av1::make_obu(media::encoder::av1::ObuType::SequenceHeader,
                                       media::encoder::av1::write_sequence_header_inter(seq));
        stream += media::encoder::av1::make_temporal_delimiter();
    }
    stream += media::encoder::av1::make_obu(media::encoder::av1::ObuType::FrameHeader,
                                   media::encoder::av1::write_frame_header_inter(fh));
    stream += media::encoder::av1::make_obu(media::encoder::av1::ObuType::TileGroup,
                                   encoded.tile_data);

    if (expected) {
        const int cw = (w + 1) >> 1, ch = (h + 1) >> 1;
        // recon 是 64 对齐的缓冲区（行跨距 rec.width），期望图要按真实帧尺寸裁剪，
        // 不能把带填充的行跨距当紧排——非 64 倍数宽度下会整行错位。
        const int ys = encoded.recon.width, cs = encoded.recon.width >> 1;
        expected->y.resize(static_cast<std::size_t>(w) * static_cast<std::size_t>(h));
        expected->u.resize(static_cast<std::size_t>(cw) * static_cast<std::size_t>(ch));
        expected->v.resize(expected->u.size());
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                (*expected).y[static_cast<std::size_t>(y) * static_cast<std::size_t>(w) +
                              static_cast<std::size_t>(x)] =
                    encoded.recon.y[static_cast<std::size_t>(y) * static_cast<std::size_t>(ys) +
                                    static_cast<std::size_t>(x)];
            }
        }
        for (int y = 0; y < ch; ++y) {
            for (int x = 0; x < cw; ++x) {
                const std::size_t i = static_cast<std::size_t>(y) * static_cast<std::size_t>(cw) +
                                      static_cast<std::size_t>(x);
                (*expected).u[i] =
                    encoded.recon.u[static_cast<std::size_t>(y) * static_cast<std::size_t>(cs) +
                                    static_cast<std::size_t>(x)];
                (*expected).v[i] =
                    encoded.recon.v[static_cast<std::size_t>(y) * static_cast<std::size_t>(cs) +
                                    static_cast<std::size_t>(x)];
            }
        }
    }

    return stream;
}

}  // namespace

std::string encode_av1_ivf(const Bitmap& frame,
                           const Av1FrameEncodeOptions& options,
                           Av1FrameYuv* expected) {
    const int w = static_cast<int>(frame.width());
    const int h = static_cast<int>(frame.height());
    if (!av1_frame_size_ok(w, h)) return {};
    const std::string stream = make_av1_frame_stream(frame, options, true, expected);
    if (stream.empty()) return {};
    std::string out = media::encoder::av1::write_ivf_header(
        w, h, options.fps_num, 1, options.fps_den);
    out += media::encoder::av1::write_ivf_frame(stream, 0);
    return out;
}

std::string encode_av1_ivf(std::span<const Bitmap> frames,
                           const Av1FrameEncodeOptions& options) {
    if (frames.empty()) return {};
    const int w = static_cast<int>(frames[0].width());
    const int h = static_cast<int>(frames[0].height());
    if (!av1_frame_size_ok(w, h)) return {};

    std::string out = media::encoder::av1::write_ivf_header(w, h, options.fps_num,
                                                    static_cast<std::uint32_t>(frames.size()),
                                                    options.fps_den);
    for (std::size_t i = 0; i < frames.size(); ++i) {
        const Bitmap& frame = frames[i];
        if (static_cast<int>(frame.width()) != w || static_cast<int>(frame.height()) != h)
            return {};
        const std::string stream = make_av1_frame_stream(frame, options, i == 0, nullptr);
        if (stream.empty()) return {};
        out += media::encoder::av1::write_ivf_frame(stream, static_cast<std::uint64_t>(i));
    }
    return out;
}

}  // namespace termchart::media::image
