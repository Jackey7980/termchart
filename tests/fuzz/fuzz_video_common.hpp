// 三大编码器的 fuzz 目标共享输入模型：把任意字节映射成极端尺寸/像素/选项，
// 只断言“不崩、不抛异常、输出自洽”，所有异常路径交给 sanitizer 与调用方错误码。
#pragma once

#include <cstdint>
#include <cstddef>
#include <span>
#include <string>
#include <vector>

#include "termchart/media/image/bitmap.hpp"
#include "termchart/media/image/encode.hpp"
#include "termchart/media/image/h264_encode.hpp"
#include "termchart/media/image/hevc_encode.hpp"
#include "../../src/media/image/av1_encode.hpp"

namespace video_fuzz {

using termchart::media::image::Bitmap;
using termchart::media::image::EncodeOptions;
using termchart::media::image::VideoEncodeMode;

struct Input {
    std::vector<Bitmap> frames;
    EncodeOptions options;
};

inline Input make_input(const std::uint8_t* data, std::size_t size) {
    Input in;
    if (!data || size < 4) return in;
    const int w = 1 + (data[0] % 65);          // 1..65，覆盖非 16/64 倍数的奇数尺寸
    const int h = 1 + (data[1] % 65);
    const std::uint8_t channels = (data[2] & 1) ? 4 : 3;
    const int frame_count = 1 + (data[3] % 4); // 1..4 帧，覆盖多帧滚动
    for (int f = 0; f < frame_count; ++f) {
        Bitmap bm(static_cast<std::uint32_t>(w), static_cast<std::uint32_t>(h), channels);
        for (std::uint32_t y = 0; y < bm.height(); ++y)
            for (std::uint32_t x = 0; x < bm.width(); ++x)
                for (std::uint8_t c = 0; c < channels; ++c) {
                    const std::size_t k = (static_cast<std::size_t>(f) * 7919 + y * 131 + x * 7 + c) %
                                          (size > 4 ? size - 4 : 1);
                    bm.set(x, y, c, data[4 + k]);
                }
        in.frames.push_back(std::move(bm));
    }
    in.options.quality = 1 + (data[0] % 100);
    in.options.fps = 1 + (data[1] % 120);
    in.options.gop = data[2] % 8;
    in.options.video_qp = data[3] % 52;
    in.options.video_mode = (data[2] & 2) ? VideoEncodeMode::Intra : VideoEncodeMode::Pcm;
    return in;
}

inline void require_stream(const std::string& stream, const char* magic, std::size_t n) {
    if (stream.empty()) return;  // 非法参数允许显式失败
    if (stream.size() >= n && stream.compare(0, n, magic, n) != 0) std::abort();
}

inline void target_h264(const std::uint8_t* data, std::size_t size) {
    const Input in = make_input(data, size);
    if (in.frames.empty()) return;
    const std::string out = termchart::media::image::encode_h264_annexb(in.frames, in.options);
    require_stream(out, "\x00\x00\x00\x01", 4);
}

inline void target_h265(const std::uint8_t* data, std::size_t size) {
    const Input in = make_input(data, size);
    if (in.frames.empty()) return;
    const std::string out = termchart::media::image::encode_hevc_annexb(in.frames, in.options);
    require_stream(out, "\x00\x00\x00\x01", 4);
}

inline void target_av1(const std::uint8_t* data, std::size_t size) {
    const Input in = make_input(data, size);
    if (in.frames.empty()) return;
    termchart::media::image::Av1FrameEncodeOptions opt;
    opt.base_q_idx = 20 + (data[0] % 200);
    opt.prediction_only = (data[1] & 1) != 0;
    termchart::media::image::Av1FrameYuv expected;
    const std::string out =
        termchart::media::image::encode_av1_ivf(in.frames.front(), opt, &expected);
    require_stream(out, "DKIF", 4);
    if (!out.empty() && (expected.y.size() % 64 != 0 || expected.u.size() % 16 != 0)) std::abort();
}

}  // namespace video_fuzz
