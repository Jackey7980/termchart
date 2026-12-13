// 38_image_sixel.cpp —— 终端内显示图片（按能力选择 kitty / iterm2 / sixel / 半块）
//
// 演示 api::print_image：一行把 Bitmap 画到终端。探测协议、选保真度、编码、写 stdout
// 都在这一层完成；需要自定义格尺寸或强制某协议时传 ImageDisplayOptions。
#include <cstdint>

#include "termchart/api/print.hpp"
#include "termchart/api/print_image.hpp"
#include "termchart/core/bitmap.hpp"

namespace {

using namespace termchart;

// 32×24 的彩色渐变测试图。
core::Bitmap gradient() {
    core::Bitmap bmp(32, 24, 4);
    for (std::uint32_t y = 0; y < bmp.height(); ++y) {
        for (std::uint32_t x = 0; x < bmp.width(); ++x) {
            bmp.set(x, y, 0, static_cast<std::uint8_t>(x * 8));
            bmp.set(x, y, 1, static_cast<std::uint8_t>(y * 10));
            bmp.set(x, y, 2, 200);
            bmp.set(x, y, 3, 255);
        }
    }
    return bmp;
}

}  // namespace

int main() {
    const core::Bitmap bmp = gradient();

    // 自动探测；探测不到任何图像协议时 Unsupported（半块也不会，因为没有真彩色）。
    const Status st = api::print_image(bmp);
    api::flush_stdout();
    if (st == ErrorCode::Unsupported) {
        api::write_stdout("[no image protocol detected]\n");
        api::flush_stdout();
        return 0;
    }
    return st == ErrorCode::Ok ? 0 : 1;
}
