// print_image.hpp —— 把位图输出到终端的统一出口
//
// 协议层（sixel / kitty / iterm2 / halfblock）本身只负责"编码"，不知道往哪写。
// 这里是唯一的出口：自动探测终端能力 → 挑最保真的协议 → 编码 → 落流。
// 上层（示例、GUI 缩略、截图命令）不用再自己 detect + 逐个 encode 后判断空串。
//
// 与 image 导出（png/webp/mp4）的分工：那些是"存成文件"，这里是"画到终端上"。
#ifndef TERMCHART_API_PRINT_IMAGE_HPP
#define TERMCHART_API_PRINT_IMAGE_HPP

#include <cstdio>
#include <optional>
#include <string>

#include "termchart/core/bitmap.hpp"
#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/export.hpp"
#include "termchart/protocol/protocol.hpp"

namespace termchart::api {

struct ImageDisplayOptions {
    // 空 = 自动：按 TERM / TERM_PROGRAM / COLORTERM / KITTY_WINDOW_ID 探测后择最保真者。
    // 显式填 = 强制该协议（测试与"想看半块效果"时用）。
    std::optional<protocol::ProtocolKind> protocol{};
    // 编码参数：格尺寸（sixel/kitty 换算像素宽度）、RLE 开关等，沿用协议层的默认值。
    protocol::ProtocolOptions encode{};
};

// 只编码不写流：返回可直接写终端的字节串（已带结尾换行，避免和 shell 提示符粘连）。
// 位图为空或终端无任何图像能力时返回空串。
[[nodiscard]] TERMCHART_API std::string render_image(const core::Bitmap& bitmap,
                                                    const ImageDisplayOptions& opts = {});

// 编码并写入 stream（nullptr = stdout）。
// 位图为空 → InvalidArgument；探测不到任何图像协议 → Unsupported；写失败 → IoError。
TERMCHART_API Status print_image(const core::Bitmap& bitmap,
                                 const ImageDisplayOptions& opts = {},
                                 std::FILE* stream = nullptr);

}  // namespace termchart::api

#endif  // TERMCHART_API_PRINT_IMAGE_HPP
