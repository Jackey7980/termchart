# 常见问题（FAQ）

## 显示类

**Q：Windows 下乱码 + ANSI 裸露（看得见 `ESC[38;2;…`）？**
不是库的 bug——程序已输出正确 UTF-8 与真彩 SGR。两端分别处理：
- 库层：`Terminal::enter()` 会调 `platform::enable_vt()` 让控制台解释转义；
- PowerShell 侧：`[Console]::OutputEncoding=[Text.Encoding]::UTF8`
  （`chcp 65001` 只改代码页，管不到解码层）。
最省事：用 Windows Terminal / VS Code 终端。

**Q：图像错位，像"颜色溢出"、顶部被截断？**
画布尺寸大于终端可视区：超宽折行 × 超高滚动叠加。绘图前用
`terminal.size()` 自适应：宽取 `cols`、高取 `rows - 1`（留一行给提示符），
按字符格约 1:2 宽高比取景。

**Q：宽字符右半边出现空格把字形盖掉？**
生产者没填续接格：宽字符右半格要写 `Cell(kContinuationCp, style)`，
渲染器只负责跳过它（design/utf8_handling.md）。

**Q：盲文图把已有内容擦掉了？**
判空时只排了空格——盲文空白是 `U+2800` 不是空格，两者都要跳。

**Q：TUI 折线 90° 拐弯怎么画出直角/交叉，而不是断角？**
用 `Canvas::draw_polyline()`（C：`tc_canvas_polyline`，Python：`Canvas.polyline()`）：
它按每格的上/下/左/右连通性合成 `┌┐└┘├┤┬┴┼`，多次调用在同一格累积方向，交点自动升级成 `┼`；
非轴对齐段用 `diagonal_cp` 回退。`draw_line()` 仍是单段字符，不会自动合成。

**Q：网格线中间怎么有空格？某一列/某一行全是空格？**
先分清两种：竖线 `┆` 只画在刻度列，刻度之间本来就是空格；但**某一整列在所有行都是空格**
（例如 x=8 与 x=10 之间）是真 bug——轴对齐线段曾按 `t=i/(steps-1)` 插值再乘回，
浮点往返让 71 列跨度的第 56 步变成 63.99999999999999，下取整漏掉整列。
`line_points()` 现在对水平/竖直线直接逐格步进，坐标轴/网格/矩形边框不会再断列。
标题则统一画在 `Margin.top` 预留的首行（`chart::draw_title_for`），不占 inner 首行。

**Q：标题加一行后 y 轴名跑到数据列里了？右轴的角为什么是 `┘`？**
标题要画在 `Margin.top` 预留的那一行（`examples/02`、`03`、`06`、`40` 的写法），
不要传给 `inner`——否则标题会盖掉第一行曲线。左右轴名一律**逐字符竖排**在刻度标签
带之外并留 1 列空隙（`x-3-tick_width` / `right+3+tick_width`），按**显示宽度**（不是 UTF-8 字节数）
定位；横排在 `x-1` 会和 `y=0` 的 "0" 抢同一格。中/日/韩字符照样一字一行，`draw_axis_y`
自己知道刻度宽度，调用方不要再补画一次轴名。用 `compute_margins_for()` 时把轴名一起
传进去，左/右边距会把轴名宽度算进去。右轴 `draw_axis_y_right()` 的底端连接角是
`┘`（朝左连），左轴才是 `└`，两者分别对应 `layout::kAxisCornerRight/Left`。

**Q：输出重定向到文件后，怎么变成「一行空格 + 一行空行」交替？**
渲染字节流行尾是 CRLF；Windows 文本模式又把 `\n` 翻成 CRLF，落盘变成 CR CR LF，
按行解析就拆成两份。用 `api::write_stdout()` 写（它在 Windows 切二进制模式），
Python 侧把 `sys.stdout` 设成 `reconfigure(encoding="utf-8", newline="")` 并用
`sys.stdout.write()` 而不是 `print()` 写渲染串。另：`render_plot` 等一行出图结果
末尾自带 CRLF，连续调用会正确换行（早期版本末行无行尾，两张图会拼成 176 列）。

**Q：连续 `plot()` / `bar()` 为什么会拼在同一行？**
旧版 `Renderer` 只在行与行之间写 CRLF、最后一行不带行尾。现在 `render_*` 与 CAPI
的 ANSI 出口都在末尾补了 CRLF；若你自己直接调 `Renderer::render_full()`，需要按帧
约定自行补行尾。

**Q：颜色不对/发灰？**
`color::resolve_*` 先按 `ColorDepth` 量化再取色；检查能力探测结果
（`term::detect`）与 `Opts::color_depth` 是否被意外压到 16 色。

## API 类

**Q：`style_sequence()` 输出太多字节？**
它是完整序列（未设的前/背景发 39/49）。帧内用 `append_style_delta()`。

**Q：图表颜色在单色终端分不清？**
设计如此：系列靠专属字符区分（█▓▒░■●▲◆○），颜色是叠加信息；
若仍不可读，换柱状等形状区分更强的图。

**Q：运行期注册图表/插件不生效？**
注册唯一安全时机是 App 构造前（注册表构造期冻结快照）。
见 design/registry.md。

**Q：Mermaid 序列图解析返回 Unsupported？**
刻意的：序列图是时间轴模型，不进 `AstGraph`；
用 `dsl/mermaid_sequence.hpp` 的 `parse_sequence()`。

## 构建类

**Q：MinGW 构建连编译器自检都过不了？**
路径含非 ASCII 时 GNU make 按 ANSI 破坏参数。改用 `ninja` 预设。

**Q：全量构建随机失败，报的是别人文件的错？**
并行会话的半截新文件（src/** 是 GLOB_RECURSE）。等对方报完成再复核；
构建产物异常（如 exe 拒绝访问）先强制重链一次再排查。

**Q：`check_generated` 失败？**
生成物与生成器不一致：重跑 `generate_all`。只改清单不改生成物 = 失败，
手改生成物 = 更失败。

## 测试类

**Q：`CHECK(a || b)` 编译不过/断言信息错误？**
doctest 表达式分解不接受 `||`：写 `CHECK((a || b))`。

**Q：golden 怎么更新？**
`python tools/gen_golden.py` 或构建目标 `generate_golden`；禁手改快照。
