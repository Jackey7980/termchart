# 栅格降级演示

termchart 把标量场（`media::image::FloatField`）压进字符格的子像素网格，再变成 `CellBuffer`。
**分辨率最高的盲文不是硬前提**：终端缺哪档字形，就自动退到下一档，最终永远能出图。

## 档位与字形

| 档位 | `RasterKind` | 子像素 | 字符/形状 | 保真度排序 |
| --- | --- | --- | --- | --- |
| 盲文 | `Braille` | 2×4（8 点） | `U+2800` 区点阵 | 1（最高，单色） |
| 六分仪 | `Sextant` | 2×3（6 块） | Unicode 1FB00 区符号（默认关闭，需调用方开启） | 可选 |
| 象限块 | `Quadrant` | 2×2（4 块） | `▘▝▖▗▚▞…` | 2（单色） |
| 半块 | `HalfBlock` | 1×2（上下双色） | `▀▄` | 3（双色） |
| 八级竖条 | `Block` | 1×1 | `▁▂▃▄▅▆▇█` | 4（单色） |
| ASCII | `Ascii` | 1×1 | 密度字符 | 5（兜底，任何终端都认） |

也就是说每个字符格：盲文装 8 个采样点、象限块装 4 个、半块装 2 个，而同尺寸的普通字符只装 1 个。
全屏 80×24 盲文就是 160×96 ≈ 1.5 万个可寻址子像素——这正是曲线看起来细密的原因。

## 自动选择

能力由调用方折算成扁平布尔 `raster::RasterCaps` 传入（raster 层不依赖 `term/`）：

```cpp
#include "termchart/raster/auto_select.hpp"

termchart::raster::RasterCaps caps;
caps.braille  = true;
caps.halfblock = true;
caps.quadrant = true;
caps.block    = true;
caps.ascii    = true;

// 首选支持则用之；否则按保真度 braille > quadrant > halfblock > block > ascii 降级；
// 全不支持时兜底 ascii（任何终端都认）。
auto kind = termchart::raster::pick_raster(caps);          // 默认首选 Braille
auto forced = termchart::raster::pick_raster(caps, termchart::raster::RasterKind::HalfBlock);
```

`RasterCaps::sixel` 是预留字段：sixel 是真彩色图像协议，由 `protocol/` 处理，不走子像素栅格器。

## 手动强制某一档

想固定档位或做对比演示，直接按 `RasterKind` 一次性光栅化：

```cpp
#include "termchart/raster/rasterizer.hpp"

termchart::media::image::FloatField field = /* 你的标量场，值域按 [0,1] 归一 */;
termchart::raster::RasterOptions ro;
ro.fg = termchart::Color::ansi16(7);
ro.bg = termchart::Color::ansi16(0);
ro.threshold = 0.5;

auto cells_braille = termchart::raster::rasterize(field, termchart::raster::RasterKind::Braille, ro);
auto cells_ascii   = termchart::raster::rasterize(field, termchart::raster::RasterKind::Ascii, ro);
```

注：

- `rasterize` 无副作用、不抛异常、不写 stdout；输出 `CellBuffer` 尺寸 = `field` 尺寸 ÷ 该档子像素尺寸。
- 单色档位：点亮处用 `opts.fg`、熄灭处用 `opts.bg`；`invert = true` 交换二者并反相。
- `opts.bridge_horizontal`（默认 `true`）只对盲文生效：横贯细线一格只覆盖左半时补右点，避免长直线呈虚线。
- 盲文位序（哪个 bit 对应哪个 2×4 子像素）见 [reference/braille_table.md](../reference/braille_table.md) 与
  生成源码 `detail/braille_table.hpp`；盲文点阵是唯一真源，上层不要再自建映射表。
- 半块/象限/竖条的字符表与算法同样只有一处真身，见 `include/termchart/raster/` 下对应头。

## 注册自定义栅格器

降级档位本身是可扩展集合：实现 `raster::Rasterizer` 后登记即可，核心零改动
（契约测试 `tests/integration/replace_raster_custom.cpp` 守住这条）：

```cpp
#include "termchart/raster/registry.hpp"

class MyRaster final : public termchart::raster::Rasterizer {
public:
    termchart::CellBuffer rasterize(const termchart::media::image::FloatField& f,
                                    const termchart::raster::RasterOptions& o) const override;
    std::uint32_t subpixel_width() const noexcept override { return 2; }
    std::uint32_t subpixel_height() const noexcept override { return 3; }
    termchart::raster::RasterKind kind() const noexcept override { return termchart::raster::RasterKind::Sextant; }
    const char* name() const noexcept override { return "my-raster"; }
};

// 构造/注册必须在渲染器/App 构造前完成：注册表首次 instance() 时冻结。
termchart::raster::RasterRegistry::instance().register_raster(
    "my-raster", [] { return std::make_unique<MyRaster>(); });

auto r = termchart::raster::RasterRegistry::instance().create("my-raster");
```

注册表契约：内置种类硬编码、`create(kind)` 直接给；自定义种类按名字登记、`create(name)` 查表。
`RasterRegistry` 同样提供 `names()/size()/empty()` 枚举三件套（全仓六个注册表统一约定）。
请求未知名称返回 `nullptr`，不会悄悄换成别的栅格器。

## 终端兼容性探测

终端「支持什么字形」由 `term` / `protocol` 层探测得到，再折算成 `RasterCaps` 交给上面的选择器。
探测项、各终端（xterm / kitty / iTerm2 / Windows Terminal / Linux 控制台等）支持矩阵与说明见
[reference/terminal_matrix.md](../reference/terminal_matrix.md)。最保险的自适应路径：
探测能力 → `pick_raster` → 光栅化 → `render/Renderer`（增量字节）；想直接走最低保真度时
也可以用 `api::Opts::ascii_only()` 强制 ASCII。
