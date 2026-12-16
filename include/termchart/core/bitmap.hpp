// bitmap.hpp —— 彩色像素缓冲（宽 / 高 / 通道 / 像素数组 / 行对齐）
//
// 这是"图片"在库里的通用表示：protocol/（sixel/kitty/iterm2）、media/image 的编解码器、
// chart 的高分辨率输出（render_bitmap）都面向它。通道数为 3（RGB）或 4（RGBA）；
// 行按通道紧致对齐，row_bytes() 即步长。
//
// 为什么放在 core 而不是 media：它是**值类型**，和 CellBuffer 同一性质——谁都能拿它当
// 数据容器，不该因为"图片"两个字被锁在媒体层后面。放在 core(L0) 后，chart(L12)、
// protocol(L9)、media(L5)、gui(L22) 都能直接引用，且 media 改动编解码器不会再牵动
// chart 的重编。media/image/bitmap.hpp 保留为转发头 + 旧名别名，既有调用方不用改。
//
// 标量强度场是另一种东西，见 media/image/field.hpp（raster 的输入）。
// 纯值类型，列入 header_only。
#ifndef TERMCHART_CORE_BITMAP_HPP
#define TERMCHART_CORE_BITMAP_HPP

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace termchart::core {

class Bitmap {
public:
    Bitmap() = default;
    Bitmap(std::uint32_t width, std::uint32_t height, std::uint8_t channels = 4) {
        resize(width, height, channels);
    }

    void resize(std::uint32_t width, std::uint32_t height, std::uint8_t channels = 4) {
        w_ = width;
        h_ = height;
        channels_ = (channels == 3 || channels == 4) ? channels : 4;
        pixels_.assign(static_cast<std::size_t>(row_bytes()) * static_cast<std::size_t>(h_), 0);
    }

    [[nodiscard]] constexpr std::uint32_t width() const noexcept { return w_; }
    [[nodiscard]] constexpr std::uint32_t height() const noexcept { return h_; }
    [[nodiscard]] constexpr std::uint8_t channels() const noexcept { return channels_; }
    // 行步长（字节）：行对齐后的每行字节数。
    [[nodiscard]] constexpr std::uint32_t row_bytes() const noexcept {
        return w_ * static_cast<std::uint32_t>(channels_);
    }
    // 注意：不标 constexpr——std::vector::size()/empty() 的 constexpr 支持晚于
    // GCC 11（libstdc++ P1004R2），标了会让 Ubuntu 22.04 默认工具链编不过。
    [[nodiscard]] std::size_t size() const noexcept { return pixels_.size(); }
    [[nodiscard]] bool empty() const noexcept { return pixels_.empty(); }

    [[nodiscard]] std::uint8_t* data() noexcept { return pixels_.data(); }
    [[nodiscard]] const std::uint8_t* data() const noexcept { return pixels_.data(); }

    // 越界返回 0；写越界静默忽略。
    [[nodiscard]] std::uint8_t at(std::uint32_t x, std::uint32_t y,
                                  std::uint8_t channel = 0) const noexcept {
        if (x >= w_ || y >= h_ || channel >= channels_) {
            return 0;
        }
        return pixels_[static_cast<std::size_t>(y) * row_bytes() +
                       static_cast<std::size_t>(x) * channels_ + channel];
    }

    void set(std::uint32_t x, std::uint32_t y, std::uint8_t channel, std::uint8_t value) noexcept {
        if (x >= w_ || y >= h_ || channel >= channels_) {
            return;
        }
        pixels_[static_cast<std::size_t>(y) * row_bytes() +
                static_cast<std::size_t>(x) * channels_ + channel] = value;
    }

    // 整图填充。走裸指针而不是逐格 set()：上层（GUI 超采样缓冲、拼版底色）
    // 一次就是数百万像素，逐格调用会把边界检查与乘法索引放大百万倍。
    void fill(std::uint8_t r, std::uint8_t g, std::uint8_t b, std::uint8_t a = 255) noexcept {
        std::uint8_t* p = pixels_.data();
        const std::size_t n = pixels_.size();
        if (channels_ == 4) {
            for (std::size_t i = 0; i + 3 < n; i += 4) {
                p[i + 0] = r;
                p[i + 1] = g;
                p[i + 2] = b;
                p[i + 3] = a;
            }
        } else {
            for (std::size_t i = 0; i + 2 < n; i += 3) {
                p[i + 0] = r;
                p[i + 1] = g;
                p[i + 2] = b;
            }
        }
    }

    [[nodiscard]] bool contains(std::uint32_t x, std::uint32_t y) const noexcept {
        return x < w_ && y < h_;
    }

    // ---- GUI / 合成侧常用的原语（终端侧也用得上：sixel 缩略、PNG 截图拼版）----

    // 局部填充，越界部分裁剪。同样逐行裸写（矩形填充是柱状图/背景板的热路径）。
    void fill_rect(std::uint32_t x, std::uint32_t y, std::uint32_t w, std::uint32_t h,
                   std::uint8_t r, std::uint8_t g, std::uint8_t b,
                   std::uint8_t a = 255) noexcept {
        if (x >= w_ || y >= h_ || empty()) {
            return;
        }
        // 先钳到图内，避免 x + w 在 uint32 上回绕。
        const std::uint32_t x_end = (w >= w_ - x) ? w_ : x + w;
        const std::uint32_t y_end = (h >= h_ - y) ? h_ : y + h;
        for (std::uint32_t row = y; row < y_end; ++row) {
            std::uint8_t* p = pixels_.data() + static_cast<std::size_t>(row) * row_bytes() +
                              static_cast<std::size_t>(x) * channels_;
            for (std::uint32_t col = x; col < x_end; ++col) {
                p[0] = r;
                p[1] = g;
                p[2] = b;
                if (channels_ == 4) {
                    p[3] = a;
                }
                p += channels_;
            }
        }
    }

    // 把 src 以左上角 (dx, dy) 叠加到本图，源 alpha 做 source-over 混合。
    // 偏移用**带符号**类型：GUI 里"有一部分在窗口外"是常态，越界裁剪即可。
    void blit_over(const Bitmap& src, int dx, int dy) noexcept {
        if (src.empty() || empty() || src.channels() < 4) {
            return;  // 无 alpha 的源无法混合，请先 with_alpha()
        }
        for (std::uint32_t sy = 0; sy < src.height(); ++sy) {
            const int ty = dy + static_cast<int>(sy);
            if (ty < 0 || ty >= static_cast<int>(h_)) {
                continue;
            }
            for (std::uint32_t sx = 0; sx < src.width(); ++sx) {
                const int tx = dx + static_cast<int>(sx);
                if (tx < 0 || tx >= static_cast<int>(w_)) {
                    continue;
                }
                const double sa = src.at(sx, sy, 3) / 255.0;
                if (sa <= 0.0) {
                    continue;
                }
                const double da = channels_ == 4 ? at(static_cast<std::uint32_t>(tx),
                                                     static_cast<std::uint32_t>(ty), 3) /
                                                      255.0
                                                : 1.0;
                const double out_a = sa + da * (1.0 - sa);
                for (std::uint32_t ch = 0; ch < 3; ++ch) {
                    const double sc = src.at(sx, sy, static_cast<std::uint8_t>(ch)) / 255.0;
                    const double dc = at(static_cast<std::uint32_t>(tx),
                                         static_cast<std::uint32_t>(ty),
                                         static_cast<std::uint8_t>(ch)) /
                                      255.0;
                    const double blended =
                        out_a > 0.0 ? (sc * sa + dc * da * (1.0 - sa)) / out_a : 0.0;
                    set(static_cast<std::uint32_t>(tx), static_cast<std::uint32_t>(ty),
                        static_cast<std::uint8_t>(ch),
                        static_cast<std::uint8_t>(blended * 255.0 + 0.5));
                }
                if (channels_ == 4) {
                    set(static_cast<std::uint32_t>(tx), static_cast<std::uint32_t>(ty), 3,
                        static_cast<std::uint8_t>(out_a * 255.0 + 0.5));
                }
            }
        }
    }

    // 最近邻缩放：**不做插值**，避免引入原图没有的颜色（调色板/像素画场景需要）。
    [[nodiscard]] Bitmap scaled_to(std::uint32_t width, std::uint32_t height) const {
        Bitmap out(width, height, channels_);
        if (out.empty() || empty() || w_ == 0 || h_ == 0) {
            return out;
        }
        for (std::uint32_t y = 0; y < height; ++y) {
            const std::uint32_t sy =
                std::min(h_ - 1, static_cast<std::uint32_t>(static_cast<std::uint64_t>(y) * h_ /
                                                             height));
            for (std::uint32_t x = 0; x < width; ++x) {
                const std::uint32_t sx =
                    std::min(w_ - 1, static_cast<std::uint32_t>(static_cast<std::uint64_t>(x) * w_ /
                                                                 width));
                for (std::uint8_t ch = 0; ch < channels_; ++ch) {
                    out.set(x, y, ch, at(sx, sy, ch));
                }
            }
        }
        return out;
    }

    // 通道转换：3 → 4（补 alpha），4 → 3（丢 alpha）。已是目标通道数时原样返回。
    [[nodiscard]] Bitmap with_alpha(std::uint8_t alpha = 255) const {
        if (channels_ == 4) {
            return *this;
        }
        Bitmap out(w_, h_, 4);
        for (std::uint32_t y = 0; y < h_; ++y) {
            for (std::uint32_t x = 0; x < w_; ++x) {
                out.set(x, y, 0, at(x, y, 0));
                out.set(x, y, 1, at(x, y, 1));
                out.set(x, y, 2, at(x, y, 2));
                out.set(x, y, 3, alpha);
            }
        }
        return out;
    }

    [[nodiscard]] Bitmap without_alpha() const {
        if (channels_ == 3) {
            return *this;
        }
        Bitmap out(w_, h_, 3);
        for (std::uint32_t y = 0; y < h_; ++y) {
            for (std::uint32_t x = 0; x < w_; ++x) {
                out.set(x, y, 0, at(x, y, 0));
                out.set(x, y, 1, at(x, y, 1));
                out.set(x, y, 2, at(x, y, 2));
            }
        }
        return out;
    }

    [[nodiscard]] bool operator==(const Bitmap& other) const noexcept {
        return w_ == other.w_ && h_ == other.h_ && channels_ == other.channels_ &&
               pixels_ == other.pixels_;
    }
    [[nodiscard]] bool operator!=(const Bitmap& other) const noexcept {
        return !(*this == other);
    }

private:
    std::uint32_t w_ = 0;
    std::uint32_t h_ = 0;
    std::uint8_t channels_ = 4;
    std::vector<std::uint8_t> pixels_;
};

}  // namespace termchart::core

#endif  // TERMCHART_CORE_BITMAP_HPP
