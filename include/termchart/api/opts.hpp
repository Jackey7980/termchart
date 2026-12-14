// opts.hpp —— ApiOptions 链式配置
//
// 面向"一行出图"的入口：所有可选参数都在这一处，且**每个都有默认值**，
// 于是 api::hello() 之类的调用可以完全零配置。
// 语义：未设置的项（std::optional 为空）表示"由库自行决定"。
//
// 命名与全库一致：`XxxOptions`（MetroOptions / SankeyOptions / …）。
#ifndef TERMCHART_API_OPTS_HPP
#define TERMCHART_API_OPTS_HPP

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "termchart/core/color_depth.hpp"
#include "termchart/export.hpp"

namespace termchart::api {

/// \brief "一行出图"的链式配置：尺寸、颜色深度、文本模式、输出收尾。
///
/// 所有项都有默认值；未设置的项由库自行决定（std::optional 为空）。
/// 每个 setter 返回 *this 以便链式调用。
class ApiOptions {
public:
    // ── 尺寸 ──────────────────────────────────────────────────────────
    /// \brief 设置输出宽度（字符列数）。
    /// \param value 宽度；0 视为非法渲染参数。
    TERMCHART_API ApiOptions& width(std::uint16_t value) noexcept;
    /// \brief 设置输出高度（字符行数）。
    /// \param value 高度；0 视为非法渲染参数。
    TERMCHART_API ApiOptions& height(std::uint16_t value) noexcept;
    /// \brief 读取已设置的宽度；未设置返回 std::nullopt。
    [[nodiscard]] TERMCHART_API std::optional<std::uint16_t> width() const noexcept;
    /// \brief 读取已设置的高度；未设置返回 std::nullopt。
    [[nodiscard]] TERMCHART_API std::optional<std::uint16_t> height() const noexcept;

    // ── 颜色 ──────────────────────────────────────────────────────────
    /// \brief 设置颜色深度（TrueColor / 256 / 16 / 单色）。
    /// \param value 目标颜色深度。
    TERMCHART_API ApiOptions& color_depth(ColorDepth value) noexcept;
    /// \brief 读取已设置的颜色深度；未设置返回 std::nullopt。
    [[nodiscard]] TERMCHART_API std::optional<ColorDepth> color_depth() const noexcept;

    // ── 文本模式 ──────────────────────────────────────────────────────
    // unicode == false 时一切绘制退化到 ASCII（制表符 → '+'、块字符 → '#'）。
    /// \brief 开关 Unicode 绘制字符。
    /// \param value false 时退化到 ASCII（制表符 → '+'、块字符 → '#'）。
    TERMCHART_API ApiOptions& unicode(bool value) noexcept;
    /// \brief 等价于 unicode(false) 的便捷写法。
    TERMCHART_API ApiOptions& ascii_only() noexcept;
    /// \brief 当前是否启用 Unicode 绘制字符（默认为 true）。
    [[nodiscard]] TERMCHART_API bool unicode() const noexcept;

    // ── 输出 ──────────────────────────────────────────────────────────
    // newline：是否在输出末尾补一个换行（默认补）。
    /// \brief 是否在输出末尾补一个换行（默认补）。
    /// \param value true 补换行，false 不补。
    TERMCHART_API ApiOptions& newline(bool value) noexcept;
    /// \brief 当前是否在输出末尾补换行（默认为 true）。
    [[nodiscard]] TERMCHART_API bool newline() const noexcept;

    // reset：帧尾是否复位 SGR（默认复位，避免污染后续输出）。
    /// \brief 帧尾是否复位 SGR（默认复位，避免污染后续输出）。
    /// \param value true 复位，false 保持样式。
    TERMCHART_API ApiOptions& reset_at_end(bool value) noexcept;
    /// \brief 当前是否在帧尾复位 SGR（默认为 true）。
    [[nodiscard]] TERMCHART_API bool reset_at_end() const noexcept;

private:
    std::optional<std::uint16_t> width_;
    std::optional<std::uint16_t> height_;
    std::optional<ColorDepth> depth_;
    bool unicode_ = true;
    bool newline_ = true;
    bool reset_ = true;
};

}  // namespace termchart::api

#endif  // TERMCHART_API_OPTS_HPP
