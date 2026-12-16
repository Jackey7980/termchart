// image_roundtrip_probe.cpp —— 图像编码→自家解码的随机像素对拍探针。
//
// argv = <png|webp|bmp> <spec.bin> <input.bin> <output.bin>
// spec.bin = 4B 宽 + 4B 高 + 1B 通道(3/4) + 3B 保留 + w*h*channels 原始像素。
// png/webp：探针编码后写 output.bin；bmp：Python 按 24-bit BMP 写好 input.bin，
// 探针只负责用 decode_image 解回并逐像素比对。任一步失败返回非 0。
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <span>
#include <string>
#include <vector>

#include "termchart/media/image/bitmap.hpp"
#include "termchart/media/image/decoder.hpp"
#include "termchart/media/image/png_encode.hpp"
#include "termchart/media/image/webp_encode.hpp"

namespace {

std::vector<std::uint8_t> read_all(const char* path) {
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

void write_all(const char* path, const std::string& bytes) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 5) {
        std::cerr << "usage: image_roundtrip_probe <png|webp|bmp> <spec> <in> <out>\n";
        return 2;
    }
    const std::string fmt = argv[1];
    const auto spec = read_all(argv[2]);
    if (spec.size() < 12) {
        std::cerr << "short spec\n";
        return 2;
    }
    auto le32 = [&spec](std::size_t off) {
        return static_cast<std::uint32_t>(spec[off]) |
               (static_cast<std::uint32_t>(spec[off + 1]) << 8) |
               (static_cast<std::uint32_t>(spec[off + 2]) << 16) |
               (static_cast<std::uint32_t>(spec[off + 3]) << 24);
    };
    const std::uint32_t w = le32(0);
    const std::uint32_t h = le32(4);
    const std::uint8_t channels = spec[8] == 3 ? 3 : 4;
    const std::size_t pixels = static_cast<std::size_t>(w) * h * channels;
    if (w == 0 || h == 0 || spec.size() != 12 + pixels) {
        std::cerr << "bad spec size\n";
        return 2;
    }

    termchart::media::image::Bitmap src(w, h, channels);
    std::memcpy(src.data(), spec.data() + 12, pixels);

    std::string bytes;
    if (fmt == "png") {
        bytes = termchart::media::image::encode_png(src);
    } else if (fmt == "webp") {
        bytes = termchart::media::image::encode_webp(
            std::span<const termchart::media::image::Bitmap>(&src, 1));
    } else if (fmt == "bmp") {
        const auto bmp = read_all(argv[3]);
        bytes.assign(bmp.begin(), bmp.end());
    } else {
        std::cerr << "unknown format: " << fmt << "\n";
        return 2;
    }
    if (bytes.empty()) {
        std::cerr << "encode failed\n";
        return 1;
    }
    write_all(argv[4], bytes);

    const auto decoded = termchart::media::image::decode_image(bytes);
    if (!decoded.has_value()) {
        std::cerr << "decode failed\n";
        return 1;
    }
    const auto& got = decoded.value();
    if (got.width() != w || got.height() != h) {
        std::cerr << "size mismatch " << got.width() << "x" << got.height() << "\n";
        return 1;
    }
    // 三种解码路径都产出 4 通道：3 通道源与 24-bit BMP 的 alpha 契约是 255。
    constexpr std::uint8_t want_ch = 4;
    if (got.channels() != want_ch) {
        std::cerr << "channel mismatch " << static_cast<int>(got.channels()) << "\n";
        return 1;
    }
    const bool opaque = channels == 3 || fmt == "bmp";
    for (std::uint32_t y = 0; y < h; ++y) {
        for (std::uint32_t x = 0; x < w; ++x) {
            for (std::uint8_t c = 0; c < want_ch; ++c) {
                const std::uint8_t want =
                    (c == 3 && opaque) ? 255 : src.at(x, y, c);
                if (got.at(x, y, c) != want) {
                    std::cerr << "pixel mismatch at " << x << "," << y << " c" << +c
                              << " got=" << +got.at(x, y, c) << " want=" << +want << "\n";
                    return 1;
                }
            }
        }
    }
    std::cout << "ROUNDTRIP OK " << fmt << " " << w << "x" << h
              << " ch=" << static_cast<int>(channels) << "\n";
    return 0;
}
