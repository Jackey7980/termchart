# 主题与配色

## 颜色基础类型

`core/style.hpp` 的 `Style`（前景/背景/属性位）与 `core/rgb.hpp` 的 `Rgb`；
`core/color_depth.hpp` 的 `ColorDepth` 决定量级（真彩/256/16）。

## 离散调色板：color/palette.hpp

```cpp
namespace termchart::color {
enum class PaletteKind { Default, Ocean, Forest, Sunset, Mono, HighContrast };

std::span<const Rgb> palette(PaletteKind);          // 整块色板
Rgb series_color(PaletteKind, std::size_t index);   // 第 i 个系列，循环取模
std::size_t palette_size(PaletteKind);
std::span<const Rgb> palette_by_name(std::string_view); // 未知名返回 Default
}
```

- 系列取色用 `series_color`，系列数超过色数自动循环，不越界；
- 单色/打印/降级场景用 `Mono`；
- 未知名字返回 Default 而不是失败——配色不该让图表画不出来。

## 连续色表：color/colormap.hpp

```cpp
enum class ColormapKind { Viridis, Inferno, Magma, Plasma, Turbo };
Rgb sample(ColormapKind, double t);                 // t 钳到 [0,1]
std::span<const Rgb> stops(ColormapKind, std::size_t count = 256); // 预采样缓存
```

- 热力图/色标每秒查几万次：用 `stops()` 预采样（首次构建、之后只读、无锁——
  单线程主循环前提）；
- **Turbo 不许近似**：用官方 256 级查找表（`detail/turbo_table.hpp` 生成物）。

## 降级链

`color::resolve_*` 先按 `ColorDepth` 量化再取色：真彩颜色在 16 色深度下返回
16 色表里最接近的那项。能力探测来自 `term::detect(CapEnvironment, tty)`
（显式环境变量 > TERM 名 > 保守默认；`WT_SESSION` 识别 Windows Terminal 真彩）。

## 语义主题：color/theme.hpp

`palette.hpp` 是"系列色表"，`theme.hpp` 是**语义槽位**——同一个名字在控件与图表两侧含义一致：

```cpp
namespace termchart::color {
struct ThemePalette {           // 纯值聚合，不可变，无全局状态
    Rgb background, foreground, border, accent, text_dim;   // 控件外观 8 槽（+ success/danger/highlight_bg）
    Rgb series, neutral, info, caution;                     // 图表侧 4 槽
};

struct Theme { std::string name; ThemePalette palette; };

Theme theme_by_name(std::string_view name);   // "light" / "mono" / 其余（含未知名）→ dark
}
```

语义色板常量：`kLightTheme` / `kDarkTheme` / `kMonoTheme`（`theme_light.hpp` 等三头，`constexpr`）。

- 住在 `color/`(L2) 而不是 `widget/`(L18)：`chart`(L12) 引用不到 L18，否则"全局主题"会分裂成两套互不相通的配色；下沉后**一份色板同时驱动图表与控件**。
- 单色主题下 `success/danger` 与前景同色、图表四槽取灰阶——语义靠字符形态承担（`x`/` `、按压反白），不靠颜色。
- 仍是**按值取用**：没有全局 `set_theme()`，也不建议加（多图表/多窗口下全局态是 bug 温床）。

## 图表层的样式钩子

- `chart::DrawContext` 的 `grid_style / axis_style`：空 Style 用库默认
  （网格暗灰、轴默认前景）；
- `Chart::set_margins(top, right, bottom, left)`（默认 1/1/3/8）；
- 每个图表类的 `set_color()` / Options 里的色字段控制系列主色。

## 字符即主题的一部分

单色终端可读性不靠颜色：扇区/系列取专属填充字符（█▓▒░■●▲◆○ 循环）。
设计深色主题时同样要保证字符策略仍然成立（不要把"靠颜色区分"当成唯一通道）。

## 命名色

`color/named_colors.hpp` 提供 HTML 式命名色（header-only 纯头）。

## 未做

规格中的全局主题对象（一次设置、全图表生效）未落地，且按上文设计**有意不做**：现状是
`color::ThemePalette`（语义槽）+ `color::PaletteKind`（系列色表）+ 逐图表传 Style/Options。
