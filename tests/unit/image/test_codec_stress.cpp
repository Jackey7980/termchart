// 三大编码器的极端输入压力测试：确保非 16/64 倍数尺寸、极小/极大 QP、
// 多帧与异常像素分布下不崩、不抛异常、输出头自洽。
#include <doctest.h>

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "src/media/image/av1_encode.hpp"
#include "termchart/media/image/bitmap.hpp"
#include "termchart/media/image/encode.hpp"
#include "termchart/media/image/h264_encode.hpp"
#include "termchart/media/image/hevc_encode.hpp"

namespace image = termchart::media::image;
namespace av1 = termchart::media::image;

namespace {

std::vector<image::Bitmap> stress_frames() {
    std::vector<image::Bitmap> frames;
    const std::array<std::pair<int, int>, 6> sizes{{
        {1, 1}, {1, 17}, {17, 1}, {16, 16}, {64, 64}, {65, 17},
    }};
    for (std::size_t k = 0; k < sizes.size(); ++k) {
        image::Bitmap bm(static_cast<std::uint32_t>(sizes[k].first),
                         static_cast<std::uint32_t>(sizes[k].second), 3);
        for (std::uint32_t y = 0; y < bm.height(); ++y)
            for (std::uint32_t x = 0; x < bm.width(); ++x) {
                const int pattern = (k % 3 == 0) ? 0
                                    : (k % 3 == 1) ? 255
                                                   : static_cast<int>((x * 37 + y * 91) & 255);
                bm.set(x, y, 0, static_cast<std::uint8_t>(pattern));
                bm.set(x, y, 1, static_cast<std::uint8_t>(255 - pattern));
                bm.set(x, y, 2, static_cast<std::uint8_t>((x ^ y) & 255));
            }
        frames.push_back(std::move(bm));
    }
    return frames;
}

void check_prefix(const std::string& stream, const char* prefix, std::size_t n) {
    if (!stream.empty()) CHECK(stream.size() >= n);
    if (!stream.empty() && stream.size() >= n)
        CHECK(stream.compare(0, n, prefix, n) == 0);
}

}  // namespace

TEST_CASE("codec stress: H264 极端尺寸与多帧不崩") {
    const auto frames = stress_frames();
    for (const int qp : {0, 26, 51}) {
        for (const int gop : {0, 7}) {
            image::EncodeOptions opt;
            opt.video_qp = qp;
            opt.gop = gop;
            opt.video_mode = image::VideoEncodeMode::Intra;
            CHECK_NOTHROW(check_prefix(image::encode_h264_annexb(frames, opt),
                                       "\x00\x00\x00\x01", 4));
        }
    }
}

TEST_CASE("codec stress: H265 极端尺寸与多帧不崩") {
    const auto frames = stress_frames();
    for (const int qp : {0, 26, 51}) {
        for (const auto mode : {image::VideoEncodeMode::Pcm,
                                image::VideoEncodeMode::Intra}) {
            image::EncodeOptions opt;
            opt.video_qp = qp;
            opt.video_mode = mode;
            CHECK_NOTHROW(check_prefix(image::encode_hevc_annexb(frames, opt),
                                       "\x00\x00\x00\x01", 4));
        }
    }
}

TEST_CASE("codec stress: AV1 极端尺寸显式拒绝而非崩溃") {
    const auto frames = stress_frames();
    for (av1::Av1FrameEncodeOptions opt : {av1::Av1FrameEncodeOptions{},
                                           av1::Av1FrameEncodeOptions{100, 4, true, true, false}}) {
        for (const auto& bm : frames) {
            av1::Av1FrameYuv expected;
            std::string out;
            CHECK_NOTHROW(out = av1::encode_av1_ivf(bm, opt, &expected));
            check_prefix(out, "DKIF", 4);
        }
    }
}
