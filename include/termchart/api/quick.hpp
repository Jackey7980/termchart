// quick.hpp —— 总入口
//
// 两件事：
//   1. init_core()：进程内一次性初始化（**std::call_once 守卫**，可重复调用）。
//      初始化内容是"全局副作用"的最后容身处：日志级别、默认能力快照。
//      注意：**注册表不在这里** —— 注册时机另有协议（见 docs/design/registry.md）。
//   2. 一行出图的便捷接口：给定文本与样式，走完整的
//      CellBuffer → Renderer → stdout 链路。
#ifndef TERMCHART_API_QUICK_HPP
#define TERMCHART_API_QUICK_HPP

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "termchart/api/opts.hpp"
#include "termchart/api/print.hpp"
#include "termchart/core/color_depth.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/core/style.hpp"
#include "termchart/export.hpp"

namespace termchart::api {

/// \brief 进程内一次性初始化核心副作用（幂等，可重复调用）。
/// \threadsafety{首次调用内部用 std::call_once 串行化，后续调用无锁读。}
TERMCHART_API void init_core() noexcept;
/// \brief 核心是否已完成一次性初始化。
[[nodiscard]] TERMCHART_API bool core_initialized() noexcept;

/// \brief 把文本渲染成字节流，不写 stdout（headless / golden / 单测用）。
/// \param text UTF-8 文本内容。
/// \param style 应用到整段文本的样式。
/// \param opts 尺寸/颜色深度/换行等选项。
TERMCHART_API Result<std::string> render_line(std::string_view text, const Style& style,
                                              const ApiOptions& opts = {}) noexcept;

/// \brief 渲染文本并写出到 stdout，返回写状态；渲染错误直接透传。
/// \param text UTF-8 文本内容。
/// \param style 应用到整段文本的样式。
/// \param opts 尺寸/颜色深度/换行等选项。
TERMCHART_API Status print_line(std::string_view text, const Style& style,
                                const ApiOptions& opts = {}) noexcept;

/// \brief 零配置演示：一行调用即看到彩色输出（examples/32_quick_one_liner.cpp）。
/// \param opts 尺寸/颜色深度/换行等选项。
TERMCHART_API Status hello(const ApiOptions& opts = {}) noexcept;

// ── 一行出图（matplotlib 式零配置）────────────────────────────────────────────
//
// 目标：新手 `api::plot(x, y)` 一行即见图，**无需注册 backend、无需选字体、无需懂
// Scene/Chart/Backend 分层**。内部固定走 CellBuffer → Canvas → chart → Renderer →
// stdout（ANSI），把 backend 选择/颜色降级全藏在壳里。headless / 测试用 render_*。
// render_* 返回完整一帧：Renderer 只在行与行之间写 CRLF，这里在末尾再补一个 CRLF，
// 连续 plot()/bar() 才不会把两张图拼到同一物理行上。

/// \brief 一行出图（plot/scatter/bar）的显示选项，全部有默认值。
struct PlotOpts {
    std::uint32_t width = 80;                      ///< 画布宽度（字符列数）。
    std::uint32_t height = 24;                     ///< 画布高度（字符行数）。
    std::string title;                             ///< 图标题；空表示不画标题。
    ColorDepth depth = ColorDepth::TrueColor;      ///< 输出颜色深度。
    bool show_legend = false;  ///< 单系列默认不画图例（新手向）。
};

// 折线图：(x[i], y[i]) 逐点连线 + 数据点标记。
// render_* 返回完整一帧（行尾 CRLF、末尾也带 CRLF），连续调用可直接拼接。
/// \brief 折线图渲染成完整一帧字节流（不写 stdout）。
/// \param x 横坐标序列。
/// \param y 纵坐标序列，长度需与 x 一致。
/// \param opts 画布尺寸、标题、颜色深度、图例选项。
TERMCHART_API Result<std::string> render_plot(const std::vector<double>& x,
                                              const std::vector<double>& y,
                                              const PlotOpts& opts = {}) noexcept;
/// \brief 折线图渲染并写出到 stdout。
/// \param x 横坐标序列。
/// \param y 纵坐标序列，长度需与 x 一致。
/// \param opts 画布尺寸、标题、颜色深度、图例选项。
TERMCHART_API Status plot(const std::vector<double>& x, const std::vector<double>& y,
                          const PlotOpts& opts = {}) noexcept;

// 散点图：不连线，仅标记每个点。
/// \brief 散点图渲染成完整一帧字节流（不写 stdout）。
/// \param x 横坐标序列。
/// \param y 纵坐标序列，长度需与 x 一致。
/// \param opts 画布尺寸、标题、颜色深度、图例选项。
TERMCHART_API Result<std::string> render_scatter(const std::vector<double>& x,
                                                 const std::vector<double>& y,
                                                 const PlotOpts& opts = {}) noexcept;
/// \brief 散点图渲染并写出到 stdout。
/// \param x 横坐标序列。
/// \param y 纵坐标序列，长度需与 x 一致。
/// \param opts 画布尺寸、标题、颜色深度、图例选项。
TERMCHART_API Status scatter(const std::vector<double>& x, const std::vector<double>& y,
                             const PlotOpts& opts = {}) noexcept;

// 柱状图：values[i] 配 labels[i]（labels 缺省按序号）。
/// \brief 柱状图渲染成完整一帧字节流（不写 stdout）。
/// \param values 各柱数值。
/// \param labels 各柱标签，长度不足时按序号补齐。
/// \param opts 画布尺寸、标题、颜色深度、图例选项。
TERMCHART_API Result<std::string> render_bar(const std::vector<double>& values,
                                             const std::vector<std::string>& labels,
                                             const PlotOpts& opts = {}) noexcept;
/// \brief 柱状图渲染并写出到 stdout。
/// \param values 各柱数值。
/// \param labels 各柱标签，长度不足时按序号补齐。
/// \param opts 画布尺寸、标题、颜色深度、图例选项。
TERMCHART_API Status bar(const std::vector<double>& values,
                         const std::vector<std::string>& labels,
                         const PlotOpts& opts = {}) noexcept;

}  // namespace termchart::api

#endif  // TERMCHART_API_QUICK_HPP
