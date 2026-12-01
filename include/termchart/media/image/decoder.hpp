// decoder.hpp —— 图像解码入口（按魔数识别格式后分发）
//
// 为什么先"识别再分发"：调用方拿到的常常是一段来路不明的字节（剪贴板、文件、
// 网络），先嗅探格式再交给对应解码器，比让每个解码器各自试一遍要清楚。
//
// 目前 **PNG（自带 inflate）与 BMP（自带解析）是原生零依赖解码器**；JPEG / GIF /
// WebP 走 vendored `stb_image`（可选依赖 `TERMCHART_ENABLE_STB_IMAGE`，默认关，
// 关时如实 `Unsupported`）。所有"识别得出但无解码器"的情况都返回
// `ErrorCode::Unsupported`，不做"猜着解"。解码器注册表等到第四种格式落地再引入
// （与 raster/chart 同构），现在引入只会是空壳。
#ifndef TERMCHART_IMAGE_DECODER_HPP
#define TERMCHART_IMAGE_DECODER_HPP

#include <cstddef>
#include <cstdint>
#include <string_view>

#include "termchart/core/expected.hpp"
#include "termchart/export.hpp"
#include "termchart/media/image/bitmap.hpp"

namespace termchart::media::image {

enum class DetectedFormat : std::uint8_t {
    Unknown = 0,
    Png,
    Jpeg,
    Gif,
    Bmp,
    WebP,
};

// 只看魔数（不看扩展名）。数据不足或对不上任何魔数返回 Unknown。
[[nodiscard]] TERMCHART_API DetectedFormat sniff_image_format(const std::uint8_t* data,
                                                           std::size_t size) noexcept;

[[nodiscard]] TERMCHART_API const char* image_format_name(DetectedFormat format) noexcept;

// 识别 + 解码。识别不出返回 `ErrorCode::ParseError`；识别出但无解码器返回
// `ErrorCode::Unsupported`。
[[nodiscard]] TERMCHART_API Result<Bitmap> decode_image(const std::uint8_t* data,
                                                        std::size_t size);

[[nodiscard]] inline Result<Bitmap> decode_image(std::string_view bytes) {
    return decode_image(reinterpret_cast<const std::uint8_t*>(bytes.data()), bytes.size());
}

}  // namespace termchart::media::image

#endif  // TERMCHART_IMAGE_DECODER_HPP
