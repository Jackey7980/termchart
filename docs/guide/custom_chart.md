# 写自定义图表

## 契约

继承 `chart::Chart`（chart/chart.hpp），只实现一个纯虚函数：

```cpp
#include "termchart/chart/chart.hpp"

class MyChart final : public termchart::chart::Chart {
public:
    bool to_scene(termchart::scene::Scene& out, std::uint32_t width, std::uint32_t height,
                  const termchart::chart::SceneOptions& opts) const override;
};
```

`Chart::draw(DrawContext)` 是**基类的非虚收敛入口**：它建 Scene → 调你的 `to_scene`
→ 跑动画后处理（`apply_animation`）→ `canvas::render_scene` 落格。**不要再 override
`draw`，也不要自己往 `Canvas` 写**——一份几何只能有一个来源，否则终端字符与 SVG
导出两条路必然分叉。

基类已提供：`title_`（`set_title`）、四边 margin（`set_margins`，默认 1/1/3/8）。
共享工具（chart.hpp 内自由函数）：`data_bounds()`（系列范围）、`make_area()`（尺寸版，
由 margin + 范围构造 `layout::PlotArea`）、`draw_legend_for()`、`draw_title_for()`；
字符常量 `kLineChar('•')/kMarkerChar('●')/kBarChar('█')`；
字符落笔 `plot_line(sink, a, b, cp, style)` / `plot_fill(sink, rect, cp, style)`。

## to_scene 里做什么

```cpp
bool MyChart::to_scene(termchart::scene::Scene& out, std::uint32_t w, std::uint32_t h,
                       const termchart::chart::SceneOptions& opts) const {
    termchart::chart::SceneSink sink(out, opts);  // opts 决定画不画轴/网格/图例/标题
    auto area = termchart::chart::make_area(w, h, margin(), /*…*/);
    if (opts.draw_axes) { /* layout::draw_axis_x/y(sink, …) */ }
    if (opts.draw_grid) { /* 网格线 */ }
    // 你的几何：sink.put / sink.text / sink.line / plot_line / plot_fill
    if (opts.draw_legend) termchart::chart::draw_legend_for(sink, series_, area, true);
    return true;
}
```

- `SceneSink` 负责把落笔翻译成 Scene 指令：`put/text` → TextOp；`line()` 的水平/垂直段
  直接发 `─│` 字符（终端原生线，不走盲文），斜段发 StrokeOp；`fill/rect` 发
  FillOp/RectOp（终端侧由 halfblock 光栅）；
- `SceneOptions`（chart/context.hpp）的开关默认全开，尊重它们是图表的共同礼仪；
- 坐标映射用 `scale/`（`LinearScale` / `LogScale` + `nice`/`ticks`），
  不要手写映射；
- 轴/图例/标题用 `layout/`（draw_axis_x/y、draw_legend、draw_title）——不要自拼。

## 字形还是矢量：一条判据

`to_scene` 是唯一真源，所以必须替每个图元选一种表达，判据是**这个视觉信息能不能只靠
颜色和几何说清**：

| 视觉信息 | 落地方式 | 例子 |
| --- | --- | --- |
| 块状色块、面积、柱体 | `fill` + `rect`（FillOp/RectOp） | 柱状、直方图、箱线箱体、树图、冰柱图 |
| 数据折线、曲线 | `stroke` + `move_to/line_to`（StrokeOp） | 折线图、ROC、ECDF、力导向连线 |
| **字形本身是语义 / 用户可配** | `put` / `text` / `plot_line` / `plot_fill`（TextOp） | 面积图的 `fill_char`、bullet 的 `░▒▓`、热力图 `░▒▓█` 五档、violin 密度条、K 线 `█│─`、QQ 参考线 `•` |
| 轴向线、网格、刻度 | `sink.line()`（水平/垂直段自动发 `─│`） | 所有带坐标轴的图种 |

第二列和第三列的差别不在"先进/落后"，而在于**信息会不会丢**：热力图的五档灰度在 16 色
终端里靠颜色分不出来，`░▒▓█` 一丢就只剩一片色块；`fill_char` 是用户 `set_fill_char()`
配的，`to_scene` 私自改成半块等于把配置吃掉。反过来，柱体宽度/位置是纯几何，交给
FillOp 后导出才是真矩形、能缩放打印。

**动画是硬约束**：`apply_animation` 只认几何——`StrokeOp` 的 `LineTo.x` 过截断线就砍掉
（折线揭开），`RectOp` 按基线缩放（柱体生长）。所以凡是要参与动画的图元必须是
`stroke`/`rect`，不能换成逐格字符；终端侧它们会由 `render_scene` 光栅成盲文/半块，
这是"图元可被动画改写"的代价，不是遗漏。柱体因此有一个额外好处：`render_scene` 把
填充矩形按整格对齐，柱宽与旧 `Canvas::fill_rect` 的 floor 取整一致，不会出现半块边。

## 字符化原则

- 格粒度解析落格，不做假精度（参考 polar/pie.hpp 顶部注释：逐格归一化半径 ≤ 1
  才落笔）；
- **系列可辨不靠颜色**：给每个系列/扇区专属填充字符（█▓▒░■●▲◆○ 循环），
  颜色是叠加信息；
- 非有限输入不崩溃：如 Progress 对 fraction 收敛到 [0,1]、非有限按 0 处理。

## 动画组与返回值

同一份 Scene 会被 `canvas/scene_renderer` 收口成盲文/半块/字符图、被 `backend/vector`
（SVG/PDF/TikZ）收口成矢量文件——不再是「先画完字符再转录」。

用 `sink.builder().begin_group(id)` / `end_group()` 把"会被动画改写"的几何包起来：
`Chart::draw` 与 `api::chart_to_scene` 都会在 `to_scene` 之后跑 `apply_animation`
（折线从左向右截断、柱体从基线长高），轴/网格/标题/图例留在组外逐位不动。

```cpp
bool MyChart::to_scene(scene::Scene& out, std::uint32_t w, std::uint32_t h,
                       const chart::SceneOptions& opts) const {
    // 网格/轴/标题走 TextOp（与内置图种同构）；
    // 数据几何用 begin_group(id)/end_group() 包出动画组（id 与 animation_groups() 对齐）。
    return true;   // false = 这个尺寸/数据画不出来，调用方让画布保持原样
}
```

- 渲染入口统一走 `api::print_chart` / `api::chart_to_scene` / `api::render_chart`（`api/chart.hpp`），
  不要再自己拿 `Canvas` 往 stdout 写；
- 返回 `false` 是"画不出来"的显式信号（数据不足、尺寸小于轴标签所需），不是"回退到另一套绘制"。

## 注册进注册表

```cpp
#include "termchart/chart/registry.hpp"
termchart::chart::ChartRegistry::instance().register_chart(
    "my_chart", [] { return std::make_unique<MyChart>(); });
```

时机：**App 构造前**（构造期冻结快照，见 design/registry.md）。
注册工厂而非原型，`create()` 每次给新实例。

## 交互支持（可选）

想被悬停/点击命中：登记 `chart::HitRegion`（rect/circle/polygon + payload id）。
interaction 层只按形状判定，不认识你的图表类型。

## 让图表可动画（可选）

`api::chart_to_scene` 在 `to_scene` 之后会自动跑 `apply_animation`：它按进度改写**组内**几何
（折线从左向右截断、柱状从基线长高），轴/网格/标题/图例在组外，逐位不动。

要让你的图种被动画，只需补一个 override，把「组 id → 当前进度」填出来：

```cpp
void MyChart::animation_groups(std::vector<chart::GroupProgress>& out) const override {
    // 组号必须与 to_scene 里 begin_group(id) 的编号**逐条对齐**：
    // 空系列要跳过（不占号），否则第二个系列会拿到组 0 的进度，串台。
    std::uint32_t g = 0;
    for (const auto& s : series_) {
        if (s.points.empty()) continue;
        out.push_back(chart::GroupProgress{g, progress_of(s.name)});
        ++g;
    }
}
```

- 不 override（默认空实现）→ `apply_animation` 拿到空表，原样返回，**零开销、零差异**；
- 进度来源是基类 `progress_of(name)`（由 `add_animation(name, …)` + `tick(now)` 驱动）；
- 折线/柱状已内置这套映射，自定义图种照此对齐即可复用通用拦截器，不必再抄一遍截断代码。

## 验证

- 新头文件要同步：`src/` 同名 cpp（虚表锚点）、单元测试、（如 header-only）
  `cmake/header_only.txt` 登记 + 重跑 `generate_all`；
- 跑 `check_all`（分层 + 每头独立编译 + 生成物一致）。
