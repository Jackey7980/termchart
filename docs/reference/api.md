<!-- 由 tools/gen_api_docs.py 生成，禁手改。更新方式：重跑该脚本。 -->
# API 参考

扫描 `include/termchart/**` 的 **1531 个公开头文件**生成，按模块（层号源：
`cmake/TermchartModules.cmake`）分节。每个头列出顶部注释与声明——
class / struct / enum class / 命名空间级函数（含头内 inline 定义，签名原样搬运）。
本文件不含手写说明；各声明语义见对应头文件。

## 模块索引

| 模块 | 层 | 头文件数 |
| --- | --- | --- |
| （顶层头） | — | 8 |
| detail | L-1 | 9 |
| core | L0 | 19 |
| math | L1 | 167 |
| util | L1 | 25 |
| color | L2 | 12 |
| io | L2 | 11 |
| ingest | L3 | 24 |
| scale | L3 | 11 |
| data | L4 | 51 |
| scene | L4 | 6 |
| media | L5 | 23 |
| font | L6 | 16 |
| raster | L6 | 9 |
| network | L7 | 39 |
| term | L7 | 15 |
| document | L8 | 4 |
| text_shaping | L8 | 10 |
| protocol | L9 | 7 |
| canvas | L10 | 9 |
| layout | L11 | 43 |
| animation | L12 | 3 |
| chart | L12 | 171 |
| graph | L13 | 46 |
| render | L14 | 6 |
| interaction | L15 | 27 |
| backend | L16 | 194 |
| dsl | L17 | 15 |
| widget | L18 | 344 |
| plugin | L19 | 23 |
| app | L20 | 163 |
| api | L21 | 7 |
| autoviz | L21 | 10 |
| gui | L22 | 4 |

## （顶层头）

### `data.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `export.hpp`

> export.hpp —— 符号可见性宏
>
> 所有需要跨库边界（或被应用程序直接链接）的符号都标注 TERMCHART_API。
> 静态库构建时为空，避免污染。
>
> 使用纪律（2026-11-13 由 `TERMCHART_BUILD_SHARED=ON` 实测确立）：
> * 只标【定义在 src/*.cpp】的声明。头文件里的内联定义（含 `inline` 自由函数、
> 类内 `{ return ...; }` 访问器）**绝不标** —— MinGW 下 `dllimport` + 函数体
> 会直接报 "definition is marked dllimport"；且 inline 函数在每个 TU 各生成
> 一份，导出本就无意义。
> * 静态构建下本宏为空，标错不会暴露，必须用 shared 构建做回归（CI 已有该 job）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `fwd.hpp`

> fwd.hpp —— 公开类型前向声明
>
> 用途：让只"持有指针/引用"的头不必拉进完整定义（降低编译耦合）。
> 前向声明的类型必须与真实声明保持一致（namespace / 模板参数 / class vs struct），
> 否则会有 ODR 风险——新增前向声明时先看真实定义。

- `struct Rgb`
- `enum class ColorDepth : std::uint8_t`
- `enum class Attr : std::uint16_t`
- `enum class ColorKind : std::uint8_t`
- `class Color`
- `class Style`
- `struct Cell`
- `class GraphemeCluster`
- `class CellBuffer`
- `class Arena`
- `class Rng`
- `enum class ColormapKind : std::uint8_t`
- `enum class PaletteKind : std::uint8_t`
- `class Gradient`
- `enum class ImageProtocolKind : std::uint8_t`
- `struct CapEnvironment`
- `struct TerminalCaps`
- `struct TerminalSize`
- `struct TerminalOptions`
- `class Terminal`
- `class RawMode`
- `class Waker`
- `class DamageTracker`
- `class Renderer`
- `class ApiOptions`

### `math.hpp`

> termchart/math.hpp —— L03 数学库总聚合头
>
> 使用限制（结构文档 5.3）：仅供**外部用户**一行拉齐数学能力，库内部代码禁止
> include 本头——内部一律精确 include 具体子头，否则任何一次编译都要展开整层，
> 编译期成本会退化成"核弹"。同理，spatial3d/spatial4d 在 math 内，聚合只到 math/ 一级；data(4) 不在此聚合，
> 它们层号高于 math(1)，聚合进来会让本头反向依赖上层。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `node_handle.hpp`

> node_handle.hpp —— 组件树的 64 位代际句柄（header-only，P0 自 core/ 迁入顶层：
> 它被 461 个文件 include 且不属于任何 kit 子空间——§17.34.2 第 1 步）
>
> 为什么不是 32 位（20 位槽 + 12 位代）：虚拟化列表每秒几百次槽复用，
> 12 位代际 4096 次就耗尽，"槽退役"会从理论路径变成常见路径，池必漏。
> 32+32 的复用在每秒 1000 次下也要 136 年才耗尽，退役退回理论路径。
>
> 约定：
> * `index == 0` 是**空句柄**（kNullNode），因此槽 0 不分配给真实节点，
> 分配器从 1 起。这样 `if (!h)` 就是唯一的有效性判断，不需要额外标志位。
> * 句柄 8 字节、按值传、constexpr 可比较可哈希——可以直接当 map/键用。
> * **跨帧只许持句柄**：`Widget*` 只在一次调用栈内有效（销毁延迟到帧末，
> 见分块 arena 的三条纪律）；后台线程连句柄都不许持，只持"数据 id + 版本号"。

- `struct NodeHandle`

### `termchart.hpp`

> termchart.hpp —— 伞形头（极简）
>
> 只包含"开箱即用"所需的最小集合：核心数据结构 + 终端 + 渲染 + 一行接口。
> 全量见 termchart_full.hpp（阶段 6）。
>
> 分层豁免：伞形头是聚合入口，天然依赖全模块，check_layers.py 对它不做层号判定。

- `const char* version_string() noexcept`

### `termchart_full.hpp`

> termchart_full.hpp —— 全量伞形头（自动生成，请勿手改；见 tools/gen_full_header.py）
> 包含整个 termchart 公共 API：termchart.hpp 覆盖 core/util/color/term/render/api，
> 这里再补齐 chart/graph/scale/raster/dsl/widget/gui/backend/interaction 等全部子模块。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `version.hpp`

> version.hpp —— 版本宏
>
> 与本轮的库版本同源：CMake 侧通过 target_compile_definitions 注入同值宏，
> 头文件侧的默认值用于"单头文件 / 直接拷 assume 头文件"场景。

- （无命名空间级声明，或为纯宏 / 伞形头）

## detail（L-1，生成的数据表，禁手改）

### `detail/ansi_tables.hpp`

> ansi_tables.hpp —— ANSI / 控制字符查表（层号 -1 横切数据表）
>
> 数据表职责：C0 控制码 ↔ 脱字符记号（^@、^[…）与助记名，以及 ESC 序列前缀。
> **不负责生成着色序列** —— SGR 的唯一生成点是 render/sgr.hpp（见 ROADMAP 阶段 1）。
> 本文件不依赖 termchart 其余文件；任何层都可 include。

- `struct C0Entry`

### `detail/block_chars.hpp`

> block_chars.hpp —— 由 tools/gen_unicode_tables.py 生成，禁手改。
>
> 层号 -1：横切数据表，任何层都可 include；不依赖 termchart 其余文件。
> 块元素（U+2580 系）的唯一来源：raster/block、chart/progress、indicator/* 共用。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `detail/box_chars.hpp`

> box_chars.hpp —— 由 tools/gen_unicode_tables.py 生成，禁手改。
>
> 层号 -1：横切数据表，任何层都可 include；不依赖 termchart 其余文件。
> 制表符（U+2500 系）的唯一来源：graph/wiregrid、layout/box、widget/border 都走这里，
> 不允许在别处硬编码 U+2500 序列。
>
> 邻接掩码约定（bitOR）：Up = 1, Right = 2, Down = 4, Left = 8

- `enum class BoxMask : std::uint8_t`
- `enum class BoxWeight : std::uint8_t`

### `detail/braille_table.hpp`

> braille_table.hpp —— 由 tools/gen_braille_table.py 生成，禁手改。
>
> 层号 -1：横切数据表，任何层都可 include 本文件；本文件不依赖 termchart 其余文件。
> 盲文点阵 vil：**点 i ↔ bit (i-1)**，码点 = U+2800 | dots，这一约定只在本处定义。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `detail/grapheme_tables.hpp`

> grapheme_tables.hpp —— 由 tools/gen_grapheme_tables.py 生成，禁手改。
>
> 层号 -1：横切数据表，任何层都可 include 本文件；本文件不依赖 termchart 其余文件。
> 只提供 Grapheme_Cluster_Break 属性（UAX #29 简化版）的区间数据。
> 分割算法在 util/grapheme.hpp（L1）；core/grapheme.hpp 只定义数据结构。

- `enum class Gb : std::uint8_t`
- `struct GbRange`

### `detail/sixel_table.hpp`

> sixel_table.hpp —— Sixel 编码字符表（层号 -1 横切数据表）
>
> Sixel 每个 6 位数据值 v ∈ [0,63] 用一个可打印字符 0x3F+v 表示：
> v=0  -> '?'（空/透明）      v=1  -> '@'     ...  v=63 -> '~'
> 这张表把"值 ↔ 字符"这件事钉死在一处，protocol/sixel.hpp 与本PROTOCOL 旁的
> 解码测试共用同一份定义。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `detail/sort_network.hpp`

> sort_network.hpp —— 小数组排序网络（层号 -1 横切数据表）
>
> 为什么用排序网络：glibc 的 std::sort 对小 n 也有调用开销，而 layout/label_avoid、
> raster 子像素合成里存在大量"固定长度 2~8 的数组、每帧排序"的热点。
> 排序网络无分支预测失败、无递归，且 constexpr 可在编译期跑完。
>
> 网络本体是"比较器下标对"表：pair {i, j} 表示无条件交换 a[i] 与 a[j]（若逆序）。

- `struct ComparePair`

### `detail/turbo_table.hpp`

> turbo_table.hpp —— 由 tools/gen_turbo_table.py 生成，禁手改。
>
> 数据源：assets/colormaps/turbo.dat（官方 Turbo 色表，Google，Apache-2.0）。
> 生成器只做"数据搬运"，不参与任何数值加工——色值需要改就改 .dat 再重跑。
>
> 层号 -1：横切数据表，任何层都可 include 本文件；它不依赖 termchart 其余文件。

- `struct TurboEntry`

### `detail/unicode_tables.hpp`

> unicode_tables.hpp —— 由 tools/gen_unicode_tables.py 生成，禁手改。
>
> 层号 -1：横切数据表，任何层都可 include；不依赖 termchart 其余文件。
> 只回答"码点级朴素宽度"，不含 emoji 序列规则（见 docs/design/emoji_width.md）；
> cluster 宽度由 util/wcwidth.hpp 结合 core/grapheme 数据结构给出。

- `struct CpRange`

## core（L0）

### `core/arena.hpp`

> arena.hpp —— 帧分配器
>
> 用途：每帧大量的短命小对象（anvas 路径片段、布局候选矩形）。
> 语义：**只能 reset()，不能单独释放**——一帧结束整块回收，无析构开销。
>
> 硬约束（docs/design/memory_model.md）：
> * 持有堆资源的类型**禁止**进 arena：create<T>() 用 static_assert 卡住
> （非 trivially destructible 直接编译失败）。
> * Arena 自身非拷贝非移动：它是"帧"的同义词。

- `class Arena`

### `core/attr.hpp`

> attr.hpp —— 字符属性位（header-only）
>
> 属性只有这五个：Bold / Dim / Italic / Underline / Reverse。
> 位运算全部 constexpr，便于编译期组合常量样式。

- `enum class Attr : std::uint16_t`

### `core/bitmap.hpp`

> bitmap.hpp —— 彩色像素缓冲（宽 / 高 / 通道 / 像素数组 / 行对齐）
>
> 这是"图片"在库里的通用表示：protocol/（sixel/kitty/iterm2）、media/image 的编解码器、
> chart 的高分辨率输出（render_bitmap）都面向它。通道数为 3（RGB）或 4（RGBA）；
> 行按通道紧致对齐，row_bytes() 即步长。
>
> 为什么放在 core 而不是 media：它是**值类型**，和 CellBuffer 同一性质——谁都能拿它当
> 数据容器，不该因为"图片"两个字被锁在媒体层后面。放在 core(L0) 后，chart(L12)、
> protocol(L9)、media(L5)、gui(L22) 都能直接引用，且 media 改动编解码器不会再牵动
> chart 的重编。media/image/bitmap.hpp 保留为转发头 + 旧名别名，既有调用方不用改。
>
> 标量强度场是另一种东西，见 media/image/field.hpp（raster 的输入）。
> 纯值类型，列入 header_only。

- `class Bitmap`

### `core/buffer.hpp`

> buffer.hpp —— CellBuffer：连续网格 + 稀疏侧面表
>
> 全库的**中枢结构**（L0）：
> * 终端实时路径：canvas to_buffer() → CellBuffer → render/renderer → 字节流；
> * snapshot 导出：backend/snapshot/* 直接吃 CellBuffer；
> * 差分开销由 prev/cur 两个 CellBuffer 逐行为单位比较（见 render/diff.hpp）。
>
> 侧面表是**稀疏**的（unordered_map<index, Sides>）：绝大多数单元没有组合记号，
> 逐单元存一个数组会让 CellBuffer 尺寸直接翻倍。
>
> 注意：CellBuffer 持有堆资源，**禁止放进 arena**（见 core/arena.hpp）。

- `class CellBuffer`

### `core/cell.hpp`

> cell.hpp —— 终端字符单元
>
> 关键约定（破坏它等于破坏整个宽度模型）：
> * Cell 只存**单个主码点**；组合记号绝不进 Cell。
> * 组合序列（e.g. 'e' + U+0301）由 CellBuffer 的稀疏侧面表承载（side bearing），
> 数据结构定义在 core/grapheme.hpp，分割在 util/grapheme.hpp。
> * 于是 Cell 是 trivially copyable：差分遍历时可 memcpy/memcmp。

- `struct Cell`
- `TERMCHART_API bool is_blank(const Cell& cell) noexcept`

### `core/color_depth.hpp`

> color_depth.hpp —— 终端颜色能力档位（header-only）
>
> 与具体后端无关：它描述"终端能吃下多少颜色"，由 term/caps.hpp 产出，
> 被 render/sgr.hpp 与 color/quantize.hpp 消费。

- `enum class ColorDepth : std::uint8_t`

### `core/component_identity.hpp`

> @concept C-01 C-02 C-03 C-06 C-07 C-08 C-09 C-10 C-11 C-12
> component_identity.hpp —— 低层组件的纯编译期身份底座：零状态、零虚表、零额外内存
>
> 只声明「我是谁」四个静态身份函数：registered_name / concept_tag / tier / role。
> 身份值只从派生类的静态常量读，不持任何数据成员，不参与运行时对象布局。
> 句柄与瞬态复位不在这里，由 node_handle_holder.hpp 单独管理（两类不混）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `core/error.hpp`

> error.hpp —— 错误枚举与类别
>
> 错误处理边界见 docs/design/error_handling.md：
> * **可恢复的、用户可能遇到的**失败 → Expected / Result<T>（本文件 + expected.hpp）；
> * **契约破坏 / 内部不变量** → util/assert.hpp（Release 下 abort）；
> * 渲染热路径一律不用异常：改为返回 Result 或钳位。

- `enum class ErrorCode : std::int32_t`
- `enum class ErrorCategory : std::uint8_t`
- `const char* to_string(ErrorCode code) noexcept`
- `const char* describe(ErrorCode code) noexcept`

### `core/expected.hpp`

> expected.hpp —— Expected<T, E> 与 Result<T> 别名
>
> 为什么不直接用 std::expected：它是 C++23 库设施，本库要求 C++20；
> 而且我们只需要"值或错误码"这个小子集。语义对齐 std::expected：
> * has_value() / operator bool()；
> * value() 在无值时**抛 std::logic_error**（调用方已是 bug）；
> * error() 在有值时属 UB（与 std::expected 一致，此处以异常兜底）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `core/grapheme.hpp`

> @concept C-11 C-10
> grapheme.hpp —— 组合序列（grapheme cluster）的**数据结构**
>
> 分层约定（见 ROADMAP 阶段 1"一旦定错后续全错"）：
> * 本文件**只定义结构，不做分割**；Splitter 在 util/grapheme.hpp（L1）；
> * 宽度模型是"主码点 + 侧面列表"（side bearing）：Cell 存主码点，
> CellBuffer 用稀疏表保存额外的组合记号。
>
> 为什么定长内联数组而非 vector：CellBuffer 一帧内可能有大量侧面项，
> 逐个堆分配会毁掉帧率与局部性。上限来自 UAX #15 的建议：
> 实用文本极少超过 7 个组合记号，超限则丢弃尾部（并在 add 时返回 false）。

- `class GraphemeCluster`

### `core/node_handle.hpp`

> core/node_handle.hpp —— 兼容转发：真身已迁至 termchart/node_handle.hpp（P0）。
> 461 个既有 include 不动；新增代码请直接 include "termchart/node_handle.hpp"。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `core/node_handle_holder.hpp`

> @concept C-02 C-08
> node_handle_holder.hpp —— 低层组件的句柄/瞬态零开销底座（无虚表、无额外状态）
>
> 只负责运行时生命周期两件事，不做任何身份声明：
> * 句柄：按值持有 64 位代际句柄 NodeHandle（index + version，禁裸指针、不降级为
> 普通整数），handle() 按值返回；跨帧只许持句柄。
> * 瞬态：reset_transient() 默认空操作，给无跨帧可变状态的低层组件用。
> 组件一旦持有跨帧可变状态，必须自己声明同名 reset_transient() 真清理，
> 不允许靠本底座空实现把真重置吞掉（tools/tests/test_identity_components.py 守住）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `core/point.hpp`

> point.hpp —— 浮点坐标点（header-only）
>
> canvas/ 用浮点，"最后一像素/半格"才能对齐；core 层只提供 POD 与必要算子。

- `struct Point`

### `core/rect.hpp`

> rect.hpp —— 浮点矩形（header-only）
>
> 约定：x/y 为左上角，宽高非负；所有关系谓词为闭-开区间（right/bottom 不含在内），
> 与 canvas 的半开像素约定一致。

- `struct Rect`

### `core/rgb.hpp`

> rgb.hpp —— 颜色 POD（header-only，属 cmake/header_only.txt）
>
> 只表达颜色本身，不含"如何输出"：输出编码在 render/sgr.hpp（唯一 SGR 生成点），
> 降级策略在 color/quantize.hpp 与 term/color_fallback.hpp。

- `struct Rgb`

### `core/span_utils.hpp`

> span_utils.hpp —— span 安全切片（header-only）
>
> CellBuffer 对外暴露 std::span<Cell>；所有"取子区间"必须走这里，
> 让越界行为在一处定义：**钳位而非抛异常**（渲染热路径不允许异常）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `core/style.hpp`

> style.hpp —— 语义样式（属性位 + 前景 + 背景）
>
> Style 与后端无关：它不认识 SGR，不知道 A'tuin 终端能否显示斜体。
> 从 Style 到字节流的唯一转换点在 render/sgr.hpp。
>
> Color 用"带判别标识的值"而非 variant：Cell 是逐帧遍历百万次的热结构，
> sizeof(Color) 必须小而固定（8 字节），不能承担 variant 的分支与额外存储。

- `enum class ColorKind : std::uint8_t`
- `class Color`
- `class Style`

### `core/sub_rect.hpp`

> sub_rect.hpp —— 亚格定点矩形（header-only）
>
> 为什么要第二套矩形，而不是直接把 `core::Rect` 改成定点：
> `core::Rect` 是 double 浮点，被图表面板、SVG、命中测试等几十处当"值"用，
> 改它会引发全库连锁。而**布局与命中**真正需要的只是"零误差累加"这一条性质，
> 定点整数能给，double 给不了（3 个 1/3 格的子件累加会漂）。
> 于是分两层：`SubRect` 是布局/命中/脏区的**权威表示**，`Rect` 退化为
> "跨模块传递的浮点投影"。转换只在这一个头里发生，别的文件不许手写 ×64。
>
> 约定（与 core::Rect 对齐，便于互相投影）：
> * 单位：1 格 = 64 亚格（2^6，三条精度档都是 2 的幂，换档无损）。
> * x/y 是左上角，w/h 非负；关系谓词一律闭-开区间（right/bottom 不含在内）。
> * 右/下边界向下取整用于**绘制包围盒**（`cells()` 向上取整，保证覆盖），
> 两者都只在该头里实现一次。
>
> 三条纪律（1.13.5 / 1.14.7）：
> 1. 布局全程用 SubRect 累加，只在最终 arrange 时 snap 一次；
> 2. **绘制 snap、命中不 snap**：命中测试用亚格原值，否则框边半格会穿透；
> 3. 落笔按内容类型分级 snap：文本→整格、边框→1/4 格、位图→最近邻。

- `enum class SnapMode : std::uint8_t`
- `struct SubRect`

### `core/unit.hpp`

> @concept C-09
> unit.hpp —— 长度单位（1/64 定点 + 三精度档 + 单位族标签）
>
> 设计依据 `widget_app层_工业级扩充(3)(1).md` 1.5 节：
>
> 1. **一格是抽象正方形，边长 1**。几何层没有宽高比、没有像素、没有 8×16
> —— 这些只在 adapter 落笔那一瞬出现。所以 `termchart` 画出来的圆是椭圆，
> 这是"格空间里的圆"，不是 bug（必须写在 API 注释里，否则第一个用户就来报）。
>
> 2. **存储用整数定点，进制 2**：1 格 = 64 单位，与 `core::SubRect` 的 1/64 亚格
> 完全对齐（复用同一套换算，不新造一套亚格定义）。三精度档由"能否整除"
> 判定：1/4 格 = 16 单位（盲文一点）、1/2 格 = 32 单位（`▀`/`▄`）、1 格 = 64。
> 换算全部是编译期整数比，因此**零误差**——`5 × (1/5)` 这类累加在 double 里
> 会漂，在这里不会。
>
> 3. **三个单位族，两种进制性质**：格族的进制是常数（编译期），像素族与排版族
> 的进制是运行期数据（字体度量 + 字号 + DPI）。所以本头**零常数**——不存 8、16、
> 也不存"某台机器的 cell_px"，跨族换算一律过 `layout::Metrics`。
>
> 4. **跨单位算术不可见**：`Length<Cell> + Length<Px>` 没有共同运算符，直接编译失败。
> 想相加必须显式写一次换算（`layout/metrics.hpp` 的跨族函数），这是"换单位必须
> 显式"的编译期强制，而不是代码风格约定。
>
> 5. **中间过程一律禁取整**：`Length` 从不自己 snap；`snap` 只在 adapter 末端发生，
> 单值默认 Nearest，一组值用最大余数法分配（保证总和不变）。

- `enum class UnitTag : std::uint8_t`
- `enum class LengthPrecision : std::uint8_t`

## math（L1）

### `math/color_space.hpp`

> color_space.hpp —— 色彩空间换算（header-only，属 cmake/header_only.txt）
>
> 分层铁律：math 层只进标量与 core::Rgb，绝不 include color 层。所以这里的
> "中间态"（HSV 的 h/s/v、Lab 的 L/a/b）一律走引用出参，不在本文件定义结构体；
> 结构体（Rgba / Hsv）属 color 层，那是给用户与渲染管线用的参数包。
>
> 关于 constexpr：hsv_to_rgb / rgb_to_hsv 全常量求值；sRGB 与 Lab 那条链要吃
> std::pow（C++20 非 constexpr），因此只能是普通 inline 函数。别为了"全 constexpr"
> 把它们硬塞进常量求值——那会重犯"近似代替真值"的错。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/geom/aabb.hpp`

> math/geom/aabb.hpp —— 轴对齐包围盒（header-only）

- `struct Aabb2`

### `math/geom/arc.hpp`

> math/geom/arc.hpp —— 圆弧/扇形/弓形（header-only）

- `struct Arc`

### `math/geom/bezier.hpp`

> math/geom/bezier.hpp —— 二次/三次贝塞尔（header-only）

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/geom/circle.hpp`

> math/geom/circle.hpp —— 圆（header-only）

- `struct Circle`

### `math/geom/ellipse.hpp`

> math/geom/ellipse.hpp —— 椭圆（header-only）

- `struct Ellipse`

### `math/geom/plane.hpp`

> math/geom/plane.hpp —— 2D 直线/半平面（header-only）

- `struct Plane2`

### `math/geom/polygon.hpp`

> math/geom/polygon.hpp —— 多边形面积/重心/点包含（header-only）

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/geom/ray.hpp`

> math/geom/ray.hpp —— 射线（header-only）

- `struct Ray2`

### `math/geom/segment.hpp`

> math/geom/segment.hpp —— 线段度量与相交（header-only）

- `struct Segment2`

### `math/geom/spline.hpp`

> math/geom/spline.hpp —— Catmull-Rom 样条（header-only）
>
> 与 math/interpolate.hpp 的自然三次样条互补：这里给的是**途经点**样条（图形/CAD），
> 那边是数据域插值（图表补点）。两者不互相替代。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/interpolate/interp_1d.hpp`

> math/interp_1d.hpp —— 一维插值子命名空间入口（header-only）
>
> 实现真源在 math/interpolate.hpp（linear_at / CubicSpline / PchipSpline 已全量落地），
> 本文件只按结构文档 5.4 暴露 math::interpolate 子命名空间，不复制算法。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/interpolate/interp_2d.hpp`

> math/interp_2d.hpp —— 双线性/双三次插值（header-only）
>
> 网格按行主序：grid[y * cols + x]；越界钳位，不外推。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/interpolate/interp_scattered.hpp`

> interp_scattered.hpp —— 散点插值（IDW / 径向基），header-only

- `struct IdwModel`
- `enum class RbfKernel`
- `struct RbfModel`

### `math/interpolate/interpolate.hpp`

> math/interpolate.hpp —— 数据插值（header-only）
>
> 让生硬的折线瞬间丝滑：线性插值（零参数、保单调段）与自然三次样条（C² 连续）。
> 设计约定：
> * 输入 std::span<const double>，xs 必须**严格升序**（图表 x 轴的常态）。
> * 越界**钳位**到首/末值（不外推：外推出的值没有数据支撑，画成图会骗人）。
> * NaN 传播：查询点或两端任一为 NaN 时返回 NaN。
> * 自然样条的二阶导在两端为 0；数据噪声大时可能轻微过冲，monotone (PCHIP)
> 变体记入 backlog，刻意不塞进本文件。
> * 与 graph/route/spline 的区别：那边是连线路由的 Catmull-Rom（途经点），
> 这边是数据域的插值，互不相干。

- `class CubicSpline`
- `class PchipSpline`

### `math/matrix/linalg.hpp`

> math/linalg.hpp —— 稠密小矩阵线性代数 + 向量距离/相似度（行主序、span、无模板）
>
> 定位：服务 chart/spatial3d、chart/spatial4d 的 3D/4D 矩阵与数据拟合的最小公倍集——乘法、求逆、
> 解方程、行列式，以及高维数据用的欧氏距离/余弦相似度。**刻意不做**通用矩阵类型
> （那属于 Eigen 的生态位）：这里只认 span<const double> + 行主序 n×n，零分配、
> 零模板、调用方自管缓冲。
> * 矩阵运算：尺寸不匹配/奇异的输入返回 false 且不改 out —— fail-loud。
> * 向量运算：长度不等取较短者；空、含 NaN 或零向量返回 NaN。
> * 算法：部分选主元高斯消元（numerical stability 的底线）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/matrix/mat2.hpp`

> math/matrix/mat2.hpp —— 2×2 矩阵（header-only）

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/matrix/mat2x3.hpp`

> math/matrix/affine2x3.hpp —— 2D 仿射变换（header-only）
>
> 用 3×3 齐次矩阵表达平移/缩放/旋转/剪切；行主序，列向量约定。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/matrix/mat3.hpp`

> math/matrix/mat3.hpp —— 3×3 矩阵（header-only）

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/matrix/mat4.hpp`

> math/matrix/mat4.hpp —— 4×4 矩阵（header-only）
>
> 只做纯矩阵代数：Mat4 是通用 `Matrix<4, 4, Scalar>` 的别名，行列式与逆用带
> 部分主元的高斯消元。3D/4D 的变换语义（平移/投影/四元数）在 math/spatial3d、math/spatial4d（L1），
> 本层不能反向依赖它们（math 是 L1），否则 check_layers 直接拦。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/matrix/mat_decompose.hpp`

> math/matrix/decompose.hpp —— 2D 仿射矩阵分解（header-only）
>
> 提取平移 / 缩放 / 旋转 / 剪切：M = T(x,y) · R(θ) · Sh(sx,sy) · Sc。
> 采用 Gram-Schmidt：列向量归一化得到旋转，剩余点积得到剪切，列长得到缩放。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/matrix/mat_eigen.hpp`

> math/matrix/mat_eigen.hpp —— 实对称矩阵特征分解（循环 Jacobi，header-only）
>
> 只做对称情形：图形学里真正需要的只有它（PCA / OBB 轴 / 平面拟合 / 谱分析的低阶版）。
> 非对称特征值需要复特征向量，属于 Eigen 的生态位，本层不做。
>
> 契约：
> * 入参 A 为 n×n 行主序 `span<const double>`，长度必须 >= n*n，否则返回 false；
> * 出参 eigenvalues 长度 >= n，eigenvectors 长度 >= n*n，**第 k 列**是第 k 个特征向量；
> * 特征值不保证有序，需要降序时显式调用 sort_eigen_descending；
> * 失败（尺寸不足 / 收敛不了 / NaN）返回 false，且不写出参（8.4 失败不改入参）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/matrix/matrix.hpp`

> math/matrix/matrix.hpp —— 通用定长矩阵（header-only，L1）
>
> 行主序 Scalar data[Rows][Cols]；只放线性代数原语，不引入投影/相机语义。
> 4x4 已有 math::spatial3d::Mat4，本模板不替代它；2x2/3x3 从这里取别名。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/matrix/matrix_solve.hpp`

> math/matrix/matrix_solve.hpp —— LU / Cholesky / QR / 薄 SVD（header-only）
>
> 与 math/matrix/linalg.hpp 的分工：linalg 是编译进库的**一次性求解**最小集
> （multiply / inverse / solve / determinant）；本头补的是拟合与最小二乘需要的
> **可复用分解**（分解一次、右端项多次）与 SVD。两者不重复实现同一算法：
> 需要一次性解就调 linalg::solve，需要多次解才在这里分解。
>
> 约定（与 linalg 一致）：
> * 行主序 span，n×n；尺寸不足返回 false 且不改出参；
> * 奇异 / 非正定 / 不收敛 → false（fail-loud，不做静默正则化）；
> * 薄 SVD 要求 m >= n（最小二乘的常见形状），否则返回 false。

- `struct LuFactors`

### `math/mesh/mesh_io.hpp`

> mesh_io.hpp —— 网格文件解析（OBJ / PLY / STL）与 OBJ 写出，header-only

- `struct MeshLoad`
- `class TokenReader`

### `math/mesh/mesh_prim.hpp`

> math/mesh_prim.hpp —— 基础网格生成（header-only）

- `struct Mesh`

### `math/mesh/mesh_repair.hpp`

> mesh_repair.hpp —— 网格修复（焊接 / 去退化 / 去重面 / 定向 / 补洞），header-only

- `struct RepairOptions`
- `struct RepairReport`
- `struct CellKey`
- `struct CellKeyHash`

### `math/mesh/mesh_simplify.hpp`

> mesh_simplify.hpp —— 二次误差度量（QEM）边折叠简化，header-only

- `struct SimplifyResult`
- `struct Quadric`
- `struct EdgeCandidate`
- `struct Triangle`

### `math/mesh/mesh_utils.hpp`

> math/mesh_utils.hpp —— 网格法线/切线/包围盒/边折叠辅助（header-only）

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/motion_curve.hpp`

> @concept C-06
> motion_curve.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：motion_curve 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class MotionCurveComponent final : public ::termchart::core::ComponentIdentity<MotionCurveComponent>, public ::termchart::core::NodeHandleHolder<MotionCurveComponent>`

### `math/numeric/ode.hpp`

> math/numeric/ode.hpp —— 显式 Euler / 中点 / RK4 / Dormand-Prince 自适应 / Verlet（header-only）
>
> 派生函数签名统一为 `void f(double t, std::span<const double> y, std::span<double> dydt)`：
> 状态是**扁平 double 缓冲**（与 StridedSpan 的连续视图一致），不做向量泛型——
> 泛型会让每个算子重复实例化，而这里的调用方只有动画与物理积分。
>
> 工作区对象（Rk4Workspace / Rk45Workspace）是刻意的：热循环里每步 new 一次
> std::vector 在小维度上比积分本身还贵。size 变了才重新分配。

- `struct Rk4Workspace`
- `struct OdeReport`

### `math/numeric/optimize.hpp`

> math/numeric/optimize.hpp —— 梯度下降 / 共轭梯度 / Levenberg-Marquardt（header-only）
>
> 只做本库真正用得上的三种：
> * 梯度下降（带回溯线搜索）—— 无约束光滑目标，最简单的一条路；
> * 共轭梯度 —— 对称正定系统的迭代解（矩阵只以 matvec 回调出现，不绑存储格式）；
> * Levenberg-Marquardt —— 非线性最小二乘（曲线拟合、相机标定、参数反解）。
>
> 失败语义：不抛异常。OptResult / LmResult 的 converged 明确区分"收敛"与"跑满轮数"；
> 线搜索找不到下降步、矩阵奇异、残差出现 NaN 都返回 converged=false 并保留最后可行点。

- `struct OptResult`
- `struct LmResult`

### `math/numeric/pca.hpp`

> math/numeric/pca.hpp —— 主成分分析 / 平面拟合 / OBB 轴（header-only）
>
> 为什么放在 math 而不是图表层：AutoViz 散点矩阵降维、点云 OBB、法向估计都要它，
> 但它们的共同前置只有"样本表 + 协方差 + 对称特征分解"。把这份数学留在 L1，
> 图表层就只负责取主成分画图（结构文档 5.7：不许在 chart 里再写一份协方差）。
>
> 口径：
> * 样本为行主序 n×dim（每行一个样本）；
> * 协方差用 n-1 归一（无偏），n < 2 时返回 ok=false；
> * 主方向按特征值降序，符号已规范化（每行首个非零分量为正），保证跨平台一致。

- `struct PcaResult`
- `struct PlaneModel`
- `struct ObbModel`

### `math/numeric/quadrature.hpp`

> math/numeric/quadrature.hpp —— Gauss-Legendre / 自适应 Simpson / 四面体质量属性（header-only）
>
> 为什么节点现场算而不是查表：结构文档 5.8 要求"需要的表必须由生成器产出"。这里
> 用 Legendre 递推 + 牛顿迭代现算节点，结果是确定性的、无表可漂，也就不需要生成器。
> 阶数上限 64（更高阶的舍入误差反而变大，且 64 点已覆盖本库所有需求）。
>
> 面积 / 质心不在这里重复实现：二维多边形走 geom/polygon.hpp 的 area / centroid
> （结构文档 5.7：已有实现只做替换，不新增第二份）。

- `struct MassProperties`

### `math/numeric/ransac.hpp`

> math/numeric/ransac.hpp —— 直线 / 圆 / 平面 / 球的确定性 RANSAC（header-only）
>
> 为什么不用 std::mt19937 + std::uniform_*：标准库的分布实现是"实现定义"的，
> 同一 seed 在 MinGW / libc++ / MSVC 上抽样序列不同 → 拟合结果不逐字节一致，
> golden 与跨平台回归立刻失效。这里用 xorshift32 + 整数取模，自己定义序列（8.5 / 8.6）。
>
> 流程固定为三段：最小样本假设 → 内点计数 → 用全部内点做最小二乘精修。
> 精修比"取最好的假设"重要：RANSAC 只负责挑出内点集合。

- `class Xorshift32`
- `struct Line2Model`
- `struct Circle2Model`
- `struct PlaneModel3`
- `struct SphereModel`

### `math/numeric/root_finding.hpp`

> math/numeric/root_finding.hpp —— 二分 / 牛顿 / 割线 / Brent（header-only）
>
> 统一返回 RootResult 而不是裸 double：调用方必须能区分"收敛到根"和"跑了 100 轮
> 还在乱跳"。失败时 x 里是最后一次迭代点（best effort），converged == false。
>
> 失败长什么样（6 条黄金法则之八）：
> * 区间法（bisect / brent）：两端同号 → 立即返回 converged=false，iterations=0；
> * 导数法（newton）：导数恰为 0 或非有限 → 立即失败；步长把 x 推到 |x|>1e12 视为发散；
> * 割线法：两次函数值相等（斜率 0）→ 失败；
> * 任何一次函数求值返回 NaN/Inf → 失败。

- `struct RootResult`

### `math/numeric/sparse.hpp`

> math/numeric/sparse.hpp —— CSR 稀疏矩阵 + 共轭梯度（header-only）
>
> 定位：图布局（Laplacian / 弹簧系统）、泊松式网格平滑这类"每行只有几个非零"的
> 线性系统。稠密求解在这个规模上是 O(n³)，不可用。
>
> 约定：
> * 下标一律 uint32（4G 行/列远超本库场景，省一半带宽）；
> * from_triplets 会**合并重复项并排序**，结果与输入顺序无关（golden 可复现）；
> * CG 要求对称正定；不收敛返回 false，返回时 x 是最后一次迭代值（best effort）。

- `struct Triplet`
- `struct CsrMatrix`

### `math/random/pcg32.hpp`

> math/random/pcg32.hpp —— M8 内核：确定性 PRNG（PCG32 + hash）（纯函数）
>
> 位置依据（style-motion-linkage 设计 v0.5 §4.2 内核表）：jitter / Stagger
> 的 Random 策略 / 颗粒 / 粒子全部共用这一份确定性随机源。
>
> 确定性契约（§2 不变式 3 / R5）：同一 seed 的调用序列逐位可复现；不读
> 全局熵、不依赖遍历顺序。PCG32 参考公开算法（O'Neill, PCG-Random）的
> 最小核心（DXSM 未启用，走 classic XSH-RR 变体）。

- `class Pcg32`

### `math/random/random.hpp`

> math/random.hpp —— 可复现随机数（header-only）
>
> 不依赖 <random> 的全局状态：xorshift64* 单状态 RNG，同 seed 跨平台可复现。

- `class Rng`

### `math/random/random_distro.hpp`

> math/random_distro.hpp —— 几何分布采样（header-only）

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/random/random_sobol.hpp`

> random_sobol.hpp —— 低差异序列（Halton / Sobol），header-only

- `struct SobolParams`
- `class SobolSequence`

### `math/roots/solve.hpp`

> math/roots/solve.hpp —— M4 内核：单调区间求根（牛顿 + 二分兜底）（纯函数）
>
> 位置依据（style-motion-linkage 设计 v0.5 §4.2 内核表）：CubicBezier 求值、
> Bounce 落点求根、§9.9 的逆缓动 time_at_x 全部共用这一份求根器，收敛口径
> 只有一份。
>
> 口径（§6.3）：牛顿迭代 3 次 + 二分兜底，保证导数退化（非单调段）也收敛；
> f 必须在 [lo,hi] 上连续，且 f(lo) 与 f(hi) 把 target 夹在中间，否则返回
> NaN（调用方先保证区间合法，不在热路径上做防御式展开）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/scalar/approx.hpp`

> math/approx.hpp —— 性能近似函数（header-only）
>
> 只在"渲染热路径 + 误差可接受"时使用；需要精确结果请直接调 std::sqrt/std::atan。
> fast_sqrt 用两次牛顿迭代（初值来自位重解释），相对误差 < 1e-4；
> fast_atan 用有理多项式逼近，绝对误差 < 0.005（足够做角度粗分类/光照方向）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/scalar/bezier.hpp`

> math/scalar/bezier.hpp —— 参数化缓动的纯数学内核（§6.3 / §14.1）
>
> 位置依据（style-motion-linkage 设计 v0.5 §4.1 目录落点）：CubicBezier /
> Steps / Spring / Keyframe 的求值归 math（"不依赖 scene/animation"），
> Power / Damped / Ramp / TableEasing 四个参数化族的数据结构也在此文件，
> 求值同样是纯函数——组合层 animation/easing_dispatch.hpp 只做 variant
> 分发与 [0,1] 钳位，不写任何公式。
>
> 内核依赖（§4.2）：M1 poly（多项式）、M2/M3 exponential（阻尼）、
> M4 roots/solve（单调求根）。
>
> 口径：本文件的 eval 返回**原始曲线值**（可能超出 [0,1]，如 Spring 的
> 过冲段）；钳位契约由 animation::apply_easing 统一执行（§6.2 输出口径）。

- `struct CubicBezier`
- `enum class StepJump : std::uint8_t`
- `struct Steps`
- `struct Spring`
- `struct Keyframe`
- `struct Power`
- `struct Damped`
- `struct Ramp`
- `struct TableEasing`

### `math/scalar/easing.hpp`

> math/scalar/easing.hpp —— 缓动曲线族（纯数学，无状态）
>
> 位置：结构文档 3.2 归入 scalar/。缓动只依赖标量比较与乘法，没有任何时间/IO
> 语义，属于纯数学；消费方 `chart`(L12) / `app`(L20) 都在 L1 之上，正向依赖合法。
> `app::Easing` / `app::ease` 保留同名别名转发，旧调用点不需要改命名空间。
>
> 口径（style-motion-linkage 设计 v0.5 §6.2，替换旧"7 条、刻意不带
> Back/Elastic"的口径）：
> * **63 条内置** = 10 个基函数（Sine/Quad/Cubic/Quart/Quint/Expo/Circ/
> Back/Elastic/Bounce 的 In 版）+ 1 个方向变换（out/inout）+ 1 个钳位。
> Sextic..Decic 与 Power 是幂族（M1 poly 连乘），Smoothstep / Hermite /
> CatmullRom / Logistic / Gaussian 直接写闭式（§6.2 允许）；**不写 63
> 份公式**——方向族全部经同一个变换器生成。
> * Back / Elastic / DoubleBack / Anticipate / Overshoot / Spring 的原始
> 曲线越出 [0,1]（越格手感），输出**钳位到 [0,1]**（§6.2 输出口径 /
> R4）；越格表达改由元素级 amplitude 承担，不由曲线输出越界。
> * 输入 t 与输出都在 [0,1]；ease() 先把 t 钳位到 [0,1] 再过曲线；
> 非有限 t（NaN/Inf）不可比较，一律视为界外 → 0。

- `enum class Easing : std::uint8_t`

### `math/scalar/exponential.hpp`

> math/scalar/exponential.hpp —— M2/M3 内核：指数衰减与阻尼振荡（纯函数）
>
> 位置依据（style-motion-linkage 设计 v0.5 §4.2 内核表）：
> M2 指数衰减  e^{-k t}          —— Expo / Elastic / Inertia 共用；
> M3 阻尼振荡  e^{-ζω t}·trig    —— Elastic / Spring 欠阻尼 / Damped 共用。
>
> 口径：只做纯数学；t 未钳位，[0,1] 输出契约由缓动层保证。ζ=0 退化为
> 等幅振荡（合法），ωd = ω·√(1-ζ²) 在 ζ>1 时无实根——过阻尼走 Spring 的
> 双指数支（见 math/scalar/bezier.hpp），本文件不提供。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/scalar/fixed_point.hpp`

> math/scalar/fixed_point.hpp —— 16.16 定点：子像素坐标与深度键（header-only）
>
> 为什么需要定点：golden 快照要逐字节比，而浮点本身不保证跨平台（结构文档 8.6）。
> 判据是"凡是会进 golden 的量，必须是整数或定点"。于是：
> * 子像素坐标统一 Q16.16（int32，1.0 == 65536），跨平台逐位一致；
> * 深度键归一化到 [0, 65535] 的整数（uint16），深度测试只比整数。
>
> 口径：
> * 全部 constexpr，不调用 std::lround / std::floor（C++20 里它们非 constexpr），
> 用"加 0.5 再截断"实现四舍五入（远离零方向）；
> * 饱和而非回绕：超出 Q16.16 表示范围的值夹到 int32 端点，不产生 UB；
> * NaN 输入按 0 处理（NaN 参与比较全为 false，被 clamp 逻辑自然吞掉）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/scalar/poly.hpp`

> math/scalar/poly.hpp —— M1 内核：Horner 多项式求值（纯函数，无状态）
>
> 位置依据（style-motion-linkage 设计 v0.5 §4.2 内核表）：所有"按幂展开"的
> 曲线（Back / Power 家族 / 矩阵展开）共用这一份 Horner 求值，禁止在各缓动
> 里重复展开公式——改一次口径要改一处，不是 63 处。
>
> 口径：系数按**降幂**排列（coef[0] 是最高次），与教科书写法一致；输入不
> 钳位（钳位是缓动层的契约，见 math/scalar/easing.hpp）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/scalar/power.hpp`

> power.hpp —— 幂与开立方（header-only，属 cmake/header_only.txt）
>
> 为什么不直接用 std::pow / std::cbrt：
> * 两者在 C++20 都不是 constexpr，色相/亮度换算就进不了常量求值；
> * std::pow(x, 1.0/3.0) 的精度天生不如专门的立方根迭代。
>
> 刻意不提供 safe_pow：在色彩里把"定义域外"静默折成 0，等于把错误伪装成纯黑，
> 比 NaN 更难查。需要兜底的调用点自己写清策略，这里只做数学上正确的那部分。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/scalar/safe_math.hpp`

> math/scalar/safe_math.hpp —— 饱和转换、溢出检查、NaN/Inf 扫描、Kahan 求和（header-only）
>
> 结构文档 8.1 / 8.2 的统一入口：库内所有"窄化"与"尺寸乘法"都必须走这里，
> 不许裸 static_cast<double> -> int，也不许 n*m*k 直接相乘。
>
> 失败语义（8.4）：不抛异常、不改入参，返回 false 并（可选）给出首个越界下标。
> 入参扫描一律只读——"失败不改入参"是强异常安全的底线。

- `struct KahanSum`

### `math/scalar/scalar_base.hpp`

> math/scalar_base.hpp —— 标量数值安全与比较（header-only）
>
> 口径：
> * 全部 constexpr / noexcept，热路径直接内联；
> * NaN 不做"聪明"处理：clamp/wrap/remap 遇 NaN 原样返回 NaN，调用方显式判；
> * safe_div 的 0 分母返回 fallback，不产生 inf/NaN 污染图表数据。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/scalar/special.hpp`

> math/special.hpp —— 特殊函数（header-only）
>
> Gamma / lnGamma / erf / erfc：对 C++11 <cmath> 数学特殊函数的薄封装——统一 NaN
> 边界口径（阶乘在 0 与负整数无定义，标准库回 ±Inf 的场合这里显式 NaN），
> 行为跨平台确定（MinGW/libstdc++/libc++ 的 tgamma 边界实现不一）。
> Bessel J 系：标准库没有，自行实现——小/中参数幂级数 + 大参数 Hankel 渐近，
> 分界 |x| = 20（两侧均留一位数余量）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/scalar/special_scalar.hpp`

> math/special_scalar.hpp —— 特殊标量函数（header-only）
>
> 既有 math/special.hpp 的 erf/gamma 仍留在 termchart::math 兼容入口（全仓调用点不改）；
> 本文件按结构文档要求落在 math::special 子命名空间，补 sigmoid/logit/softplus/sinc/阶乘/组合数。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/scalar/trig_ext.hpp`

> math/trig_ext.hpp —— 角度/弧度与周期波形（header-only）

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/shape/bezier_fit.hpp`

> math/shape/bezier_fit.hpp —— 采样点拟合三次贝塞尔（Schneider 算法，header-only）
>
> 与"插值"不同：拟合不要求曲线穿过每个采样点，只要求最大偏差 <= max_error。
> 步骤：弦长参数化 → 最小二乘解两个切线长度 → 牛顿法重新参数化 → 在最大误差处
> 二分 → 递归。递归深度有硬上限，超限时直接接受当前段（宁可误差略大，不无限递归）。
>
> 失败形态：点数 < 2 返回空；max_error <= 0 时按 0 处理（仍会递归到深度上限）。

- `struct CubicBezier`

### `math/shape/boolean2d.hpp`

> math/shape/boolean2d.hpp —— 多边形布尔（并/交/差），Clipper 式区间扫描（header-only）
>
> 输出是**精确梯形带**而不是整行光栅区间：每条 BooleanSpan 覆盖一段 y∈[y0,y1]，左右
> 边界各自带 y0 / y1 处的 x，因此面积是解析值（不是行量化近似），满足
> area(A∪B) + area(A∩B) == area(A) + area(B)     （误差只来自浮点，≤ 1e-12 量级）
>
> 做法（为什么这样做而不是直接逐行采样，见结构文档 5.7 关于半开区的约定）：
> 1. 事件 = 双方所有顶点 y + 所有边对的严格内点交点 y（含同集合自交）；
> 2. 相邻两个事件之间没有任何顶点、也没有任何边相交，所以这一带内每条边的
> x(y) 都是同一条直线，带中点求出的区间在整带上成立；
> 3. 每个带内用**带边号**的区间求交，端点边号决定 y0 / y1 处的 x，面积 = 梯形公式。
>
> 复杂度：事件枚举 O((n+m)²)、每带 O(k log k)，比 Bentley-Ottmann 的
> O((n+m) log(n+m)) 差一档，换取的是"没有 O(n²) 交点枚举就不会漏 A×B 交点"的正确性。
> 折线环量级（几十到几百点）下这是划算的；真要万级点数再上扫描线求交。
>
> 失败形态：任一环点数 < 3 直接忽略；事件为空（无有效环）→ ok=false、area=0。

- `enum class BooleanOp`
- `struct BooleanSpan`
- `struct BooleanResult`

### `math/shape/contour2d.hpp`

> math/shape/contour2d.hpp —— 标量场等值线（marching squares，header-only）
>
> 输入是行主序 w×h 标量场（values[y*w+x]），输出若干条折线。格子编号约定：
> v0=(x,y) 左下、v1=(x+1,y) 右下、v2=(x+1,y+1) 右上、v3=(x,y+1) 左上；
> 边 0=下、1=右、2=上、3=左。鞍点（case 5/10）用四角均值与 level 比较决定连接方式，
> 同一输入永远得到同一连接方式。
>
> 失败形态：w<2 或 h<2 或 values 尺寸不足返回空；level 恰好等于某角值时按 >= 处理。

- `struct ContourLine`
- `struct ContourSegment`

### `math/shape/convex2d.hpp`

> math/shape/convex2d.hpp —— 凸包 / 最小面积矩形 / 最小外接圆（header-only）
>
> 凸包用 Andrew 单调链（先按 (x,y) 字典序排序，天然去重并给出 CCW）。
> 最小面积矩形用旋转卡壳的朴素版：对凸包每条边旋转到水平，取包围盒面积最小者
> （凸包点数通常在几十以内，O(n²) 完全够用，且结果逐位可复现）。
> 最小外接圆用固定种子 xorshift 洗牌后的增量算法（Welzl 的迭代形式）。
>
> 失败形态：点数 < 3 时凸包退化为 1/2 点；最小矩形/外接圆 ok=false 且面积/半径为 0。

- `struct Obb2`
- `struct Circle2`

### `math/shape/curve_measure.hpp`

> math/shape/curve_measure.hpp —— 折线的弧长参数化（header-only）
>
> 折线本身没有解析弧长，因此这里的一切都以"累计弦长表"为准：
> 先 build 一份 cumulative（与顶点一一对应），之后按弧长取点/取切线/等距重采样
> 都只做一次二分查找。调用方持有顶点与累计表，本头不保存任何视图（避免悬垂）。
>
> 失败形态：空折线返回原点、长度 0、切线 (0,0)；弧长超出两端时夹到端点。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/shape/detail/scanline_core.hpp`

> math/shape/detail/scanline_core.hpp —— 扫描线内核（header-only，仅供 shape/ 内部使用）
>
> 填充、阴影线、布尔运算三者共用同一份"求交 + 定区间"逻辑；分开写就会有三套
> 半开区间规则，而这三套迟早会因为某处的 <= / < 不一致而对不上（结构文档 5.7）。
>
> 半开区间规则（决定"顶点上的像素算不算"）：边只在 y ∈ [min(y0,y1), max(y0,y1)) 上
> 参与求交。这样"上下两半共享的顶点"只被算一次，奇偶规则才不会在接缝处裂开。

- `struct ScanEdge`
- `struct Crossing`
- `struct EdgeHit`
- `struct EdgeInterval`

### `math/shape/fill_rule.hpp`

> math/shape/fill_rule.hpp —— 多边形填充规则与扫描线区间（header-only）
>
> 输入是"环集合"：外环逆时针、孔洞顺时针；奇偶规则不看方向，非零规则看。
> 输出是整数行号上的半开区间 [x0, x1)，行采样点固定在 y = row + 0.5，
> 因此同一份环集合的"填充 / 阴影线 / 布尔"三条通路采样行完全一致。
>
> 失败形态：环少于 3 个点不产生边界；空集合返回空；区间永不产生 x1 <= x0。

- `enum class FillRule`
- `struct FillSpan`
- `struct RingBounds`

### `math/shape/hatch.hpp`

> math/shape/hatch.hpp —— 多边形阴影线（header-only）
>
> 做法：把环整体旋转 -angle，使阴影线变成水平线；在旋转坐标系里用扫描线内核
> 求每个间距的行为若干区间；再把端点旋转回来。这样不必为任意角度单独推导直线求交，
> 也保证与非零/奇偶填充规则共用同一份半开区间语义。
>
> 失败形态：spacing <= 0、环为空或无有效面积时返回空。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/shape/polyline_offset.hpp`

> math/shape/polyline_offset.hpp —— 折线等距偏移（header-only）
>
> 顶点偏移取两侧法向的角平分方向，长度按 1/cos(θ/2) 放大（即斜接）。
> 斜接过长（尖角）时按 miter_limit 退化为斜切：在同一点先后放入两条边的偏移点，
> 形成一个小缺口——这是刻意的"宁可缺口，不要长刺"。
>
> 失败形态：distance 为 0、点数 < 2、零长段全部被跳过；输出点数可能与输入不同
> （180° 折返处会插入两点）。不做偏移曲线的自交消解：自交是几何事实，
> 需要的话应由 fill_rule 的非零绕数在填充阶段吸收。

- `enum class OffsetJoin`

### `math/shape/polyline_simplify.hpp`

> math/shape/polyline_simplify.hpp —— 折线简化（header-only）
>
> 两个默认实现并存不是重复：Douglas-Peucker 保"到弦的最大偏差"，适合阈值语义
> （"误差不超过 0.5 像素"）；Visvalingam 保"有效面积"，适合视觉重要性排序
> （先删最不起眼的拐点）。两者都保端点，都不改变首尾。
>
> 失败形态：点数 < 2 原样返回；容差为负按 0 处理（等价于"只删严格共线点"）。
> 全部输入只读，输出为新建 vector。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/shape/polyline_smooth.hpp`

> math/shape/polyline_smooth.hpp —— 折线平滑（header-only）
>
> Chaikin 切角：每段取 1/4、3/4 两点，点数翻倍但曲线被"切角"；
> Catmull-Rom 重采样：曲线穿过所有原始点（插值型），适合先平滑再等距取点。
>
> 失败形态：点数 < 2 原样返回；iterations <= 0 原样返回；closed 环不重复首点。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/shape/rounded_rect.hpp`

> math/shape/rounded_rect.hpp —— 圆角矩形 / 胶囊 / 弧段采样（header-only）
>
> 只出折线环（CCW，标准数学方向 y 向上），交给 fill_rule 填充或 stroke 描边。
> 半径按 half extent 夹取，半径 <= 0 退化为直角矩形（仍返回环，不返回空）。
> 失败形态：半宽/半高为负视为 0；segments <= 0 时每条角弧只留端点。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/shape/stroke.hpp`

> math/shape/stroke.hpp —— 折线描边成可填充区域（header-only）
>
> 输出是一组简单环（每段一个矩形、每个拐点一个楔形/斜接四边形、端点一个端帽）。
> 环之间可以重叠，交给 fill_rule 的非零绕数一次性吸收——这比"拼一条不自交的
> 布尔轮廓"简单得多，也不会在尖角处产生自交轮廓常见的反向三角形。
>
> 失败形态：width <= 0、点数 < 2 返回空；零长段被跳过；dash <= 0 视为实线，
> dash > 0 且 gap <= 0 时按 gap = dash 处理（避免死循环）。

- `enum class LineCap`
- `struct StrokeStyle`

### `math/signal/fft.hpp`

> math/fft.hpp —— 快速傅里叶变换（header-only）
>
> Radix-2 Cooley-Tukey，原地计算（除 twiddle 外零分配），re/im 双 span 布局
> （复数交错由调用方决定，原语本身不替谁做决定）。
> 设计约定：
> * n 必须是 2 的幂且 re/im 等长——否则返回 false 且**不改数据**
> （fail-loud：让调用方去 pad，不悄悄挑个邻近长度糊弄）。
> * 逆变换缩放 1/N，保证 forward → inverse 往返恒等（与 scipy 口径一致）。
> * twiddle 每个 stage 直接算 cos/sin 不用递推——递推的误差随 log N 累积，
> 可视化频谱不需要为省几次 trig 赔上精度。
> * 不抛异常；span 为空/不等长/非 2 幂均安全返回。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/signal/signal_convolve.hpp`

> signal_convolve.hpp —— 卷积 / 相关（1D 直接 + FFT，2D 直接 + 可分离），header-only

- `enum class ConvolveMode`

### `math/signal/signal_deriv_integral.hpp`

> math/signal_deriv_integral.hpp —— 离散差分与累加（header-only）
>
> 命名空间 math::signal 下刻意不叫 mean()，避免与 stats::mean 冲突（结构文档 5.4）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/signal/signal_resample.hpp`

> signal_resample.hpp —— 采样率变换（线性 / 三次 / 窗 sinc；有理多相），header-only

- `enum class ResampleMethod`

### `math/signal/signal_window.hpp`

> math/signal_window.hpp —— 窗函数（header-only）

- `enum class WindowType : std::uint8_t`

### `math/spatial3d/affine3.hpp`

> affine3.hpp —— 分离存储的仿射变换 R/t（header-only）
>
> 为什么除了 Mat4 还要这个类型：Mat4 把旋转、平移、缩放混在 16 个数里，
> 做"只改平移、保留旋转"或"只取旋转"时必须先分解。仿射变换把 3×3 旋转与
> 平移分开存，算逆只需转置（旋转正交时），最常用的 3D 变换路径因此不需要
> 通用 4×4 求逆（通用求逆见 matrix/linalg.hpp）。

- `struct Affine3`

### `math/spatial3d/ao.hpp`

> ao.hpp —— 环境光遮蔽（header-only）
>
> 两种口径，输出都是 [0,1] 标量（0 = 完全遮蔽，1 = 完全敞开）：
> * vertex_ambient_occlusion：几何真值。每顶点沿法线半球投射固定样本，
> 射线被挡住的比例就是遮蔽率。候选面用 BboxTree 的 AABB 查询粗筛，
> 再做 Möller–Trumbore 精确求交 —— 不能直接拿 AABB 命中当遮挡，否则凹陷处会过暗。
> * screen_space_ao：只有深度图时的近似。对每格看邻域深度，比它更近的邻居贡献遮蔽。
>
> 样本方向用确定性的 Fibonacci 半球 + 固定旋转，不用随机数：
> 同一网格必须每次得到逐位相同的 AO（文档 8.6 浮点确定性）。

- `struct AoOptions`

### `math/spatial3d/atlas.hpp`

> atlas.hpp —— 贴图图集打包（header-only）
>
> 输入一组矩形尺寸，输出它们在有限宽度图集里的位置。两种算法：
> * pack_shelf：按高度降序逐行排（shelf / 层架）。快、可预测，适合尺寸相近的精灵；
> * pack_skyline：维护"天际线"折线段，每次找让新矩形顶边最低的位置。
> 尺寸差异大时比 shelf 省面积，代价是 O(n·段数)。
>
> 输出仍是标量/整数几何（图集尺寸 + 矩形列表 + UV 范围），不碰像素。
> 打包失败（单块超过 max_width/height）时该块的 valid = false，其余照常排 ——
> 不静默把它塞进画布，让调用方自己决定跳过还是报错。

- `struct AtlasRect`
- `struct AtlasLayout`

### `math/spatial3d/bbox_tree.hpp`

> bbox_tree.hpp —— 静态 BVH：批量视锥剔除与射线查询（header-only）
>
> 构建用**最长轴中位数分裂**而不是 SAH：SAH 每次要对候选划分做面积代价评估，
> 构建慢一个量级、查询快 10~20%；终端图表的图元量（万级）里构建时间更显眼，
> 因此选 median。文件头写清取舍，避免以后有人误以为这是 SAH 实现。
>
> 遍历顺序：视锥剔除与射线都用"先近后远"的顺序，射线查询可以在首个命中后
> 提前返回（`first_hit_only`）。

- `struct BvhItem`
- `class BboxTree`

### `math/spatial3d/camera.hpp`

> camera.hpp —— 3D 轨道相机 + 透视投影到画布坐标（header-only）
>
> 设计取舍：3D 渲染**不**自造 z-buffer/终端光栅器，而是把 3D 点投影到 2D 画布
> 坐标后，作为 Scene 图元交给已有的 Scene→Canvas（braille/halfblock）管线。
> 深度只决定着色（近亮远暗），以最低成本获得可辨识的立体感。
>
> 矩阵缓存：view/projection/view-projection 只在相机参数变化时重算一次；
> 一个散点/曲面里的成千上万次 project 不再重复建矩阵。`project_batch` 是
> 批量入口，语义与逐个调用 `project` 完全一致。

- `struct Projected`
- `struct Camera`

### `math/spatial3d/camera_controller.hpp`

> camera_controller.hpp —— 轨道相机交互状态（header-only）
>
> 把"拖拽 = 改方位角/俯仰角、滚轮 = 改距离、右键拖 = 改目标点"这套交互状态
> 从 GUI/TUI 事件处理里抽出来，两端共用同一套手感与限位（俯仰角钳制在
> ±89.9° 避免 up 与视线共线、距离钳制避免穿过目标点）。
>
> 摄像头本身的矩阵构造在 camera.hpp；这里只产出 `Camera` 的 eye/target 参数。

- `struct OrbitState`

### `math/spatial3d/clip.hpp`

> clip.hpp —— Sutherland–Hodgman 多边形裁剪 + Liang–Barsky 线段裁剪（header-only）
>
> 3D 多边形裁剪按**半空间**做（可以裁到视锥任一平面、也可以裁到用户切面）；
> 2D 线段裁剪只裁矩形（终端画布就是矩形），用 Liang–Barsky 一次算完参数区间。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/spatial3d/clip_planes.hpp`

> clip_planes.hpp —— 用户切面集合（剖切/半透明视图，header-only）
>
> 与 frustum 的区别：视锥平面由投影矩阵决定且**不可配置**，用户切面是任意
> 平面、可以多个、可以逐个开关。多个切面之间是**与**关系（都在内侧才保留），
> 与 OpenGL 的 gl_ClipDistance 语义一致。

- `struct ClipPlaneSet`

### `math/spatial3d/convex_hull.hpp`

> convex_hull.hpp —— 3D 凸包（增量法，header-only）
>
> 算法：先取 4 个不共面的种子点组成初始四面体，再逐点加入——删掉所有"该点可见"
> 的面，用 horizon 边（只被一个可见面用到的边）与新点重新缝面。
> 复杂度 O(n·F)，n 是点数；图表里的散点/体素云在几千点量级，够用。
> 不做 QuickHull 的极值点预筛，也不做共面点的免疫处理（共面输入会退化成
> 最小四面体——调用方应先确认输入是三维的）。

- `struct ConvexHull3`

### `math/spatial3d/coverage.hpp`

> coverage.hpp —— 纯几何覆盖率（header-only）
>
> 输出是"每个网格位置被三角形覆盖了多少"，值为 [0,1] 的比例，不是像素、不是颜色。
> 三种粒度：
> * 中心采样（center）：0 或 1，等价 sample_triangle 的 coverage；
> * MSAA 子样本：每格内固定 4/8/16 个偏移子样本，命中比例 = 覆盖率（离散近似）；
> * 解析面积：只给整三角形的面积与每格的"边缘权重"（像素中心到边界的带符号距离），
> 供上层做无 MSAA 的抗锯齿。
>
> 子样本偏移是**规则格点 + 抖动**的固定表，不是蒙特卡洛随机：图表渲染要求同一输入
> 逐字节可复现（见文档 8.6 浮点确定性），随机采样会破坏 golden 比对。

- `enum class SamplePattern`
- `struct CoverageGrid`

### `math/spatial3d/cross2.hpp`

> math/spatial3d/cross2.hpp —— 2D 有向面积（header-only）
>
> 三角采样、三角化、点在多边形内判定都要同一份「2× 有向面积」。
> 曾经 sample_triangle / triangulate 各写一份，单头拼接时 ODR 冲突（同名同签名重定义），
> 因此抽到这里当唯一真源。本头自足：直接用 vec::Vec2，不依赖外部 using 别名。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/spatial3d/csg.hpp`

> csg.hpp —— 三角网格实体布尔（union / intersect / subtract，header-only）
>
> 算法：BSP 树（Naylor 的构造实体几何经典做法，即 csg.js 所采用的那一套）。
> 1. 把网格拆成"多边形汤"（每个三角形一个多边形，带所在平面）；
> 2. 用多边形集合建 BSP 树，`clipTo` 把一棵树的全部多边形裁到另一棵树的空间里；
> 3. union = a.clipTo(b) ∪ b.clipTo(a) ∪ (b ∩ a 的反面) ……
> 具体三步在 csg_boolean() 里给出，减法只是把 b 反转后再求交。
> 4. 多边形三角化回 Mesh3（扇形，weld 合并重复点）。
>
> 为什么不在这里做"精确谓词 + 鲁棒内核"：
> 本库是图表库，CSG 服务于"把两个几何体拼起来看形状"，不是 CAD 布尔运算。
> BSP 对**已闭合、绕序一致**的网格是稳定可用的；退化输入（自相交、非流形、
> 缝隙）会给出一致但不保证水密的结果——这是明确的取舍，不是遗漏。
>
> 符号约定：多边形绕序 = 外法线右手定则，封闭实体用法线朝外。

- `struct CsgPlane`
- `struct CsgPolygon`
- `class CsgNode`
- `enum class CsgOp`

### `math/spatial3d/curvature.hpp`

> curvature.hpp —— 离散曲率（header-only）
>
> 走 Meyer 的 Laplace–Beltrami 框架，不拟合局部二次曲面（那个对不规则采样更脆）：
> * 平均曲率法向： H·n = (1 / 2A) Σ_j (cot α_ij + cot β_ij)(p_j − p_i)
> * 高斯曲率：     K = (2π − Σ 角度) / A（角亏）
> * 主曲率：       κ₁,₂ = H ± √(H² − K)
> 面积 A 用混合面积（锐角三角形取 Voronoi 面积，钝角三角形取 半/四分之一面积）——
> 直接拿三角形面积均分会在不规则网格上把曲率估歪 2–3 倍。
>
> 平均曲率符号跟顶点法线走：法线朝外时，凸处 H < 0（球面外侧为正曲率但 H 为负），
> 与 Meyer 原文一致。上游要"凸为正"就自己取负。

- `struct CurvatureField`
- `enum class CurvatureKind`

### `math/spatial3d/delaunay3d.hpp`

> delaunay3d.hpp —— 3D Delaunay 四面体化（Bowyer-Watson，header-only）
>
> 流程与其他实现一致：先造一个包住所有点的"超四面体"，逐点插入——删掉所有
> 外接球包含该点的四面体，把剩下的洞用该点与边界三角形重新缝合，最后删掉
> 含超四面体顶点的单元。
> 退化：四点共面/外接球半径异常大时该单元会被判为"不坏"而保留，因此极端共面
> 输入的结果可能含有非 Delaunay 的薄片——这是 Bowyer-Watson 的已知弱点，
> 本库不做精确谓词，调用方对共面点云应先抖动。

- `struct Delaunay3D`

### `math/spatial3d/depth_grid.hpp`

> depth_grid.hpp —— 标量深度缓冲（header-only）
>
> 只存深度，不存像素：深度测试的比较方式与写入策略由调用方指定。三种模式里
> `test_only` 是影子贴图的"光照可见性查询"用的 —— 只问"这个深度能不能过测试"，
> 不改缓冲。
>
> 用 double 而不是 float：深度精度直接决定终端里隐藏线的抖动，而 3.9 的隐藏线
> 判定要跟浮点容差打交道，double 让容差可以稳定取到 1e-9 量级而不被量化噪声淹没。

- `enum class DepthCompare`
- `struct DepthGrid`

### `math/spatial3d/dual_contouring.hpp`

> dual_contouring.hpp —— 对偶轮廓（Hermite 数据 + QEF 顶点，header-only）
>
> 与 surface_nets 的差别只在"顶点放哪里"：
> surface_nets 用穿越边交点的平均（mass point），dual_contouring 解一个
> QEF（二次误差函数）：min Σ (nᵢ·(x − pᵢ))²，其中 pᵢ 是穿越边上的交点、
> nᵢ 是那里的梯度（Hermite 法线）。QEF 解能让顶点同时贴合多张切平面，
> 于是尖锐棱角与薄壁不会被磨圆 —— 这正是 DC 相对 SN 的全部价值。
>
> QEF 求解：直接解 3×3 正规方程 (Σnnᵀ) x = Σn(n·p)，外加 Tikhonov 正则
> ‖Ax−b‖² + α‖x−m‖²（m 为 mass point）。正则项有两个作用：
> 1. 网格平坦区域 Σnnᵀ 奇异（所有法线共线），正则保证可解；
> 2. 把解往格子中心拉，避免 SVD 伪逆那种"最小范数解跑到格外的角落"。
> 代价是严格来说不再是"精确最小范数解"，但这在本库的目标精度下不可见，
> 而省掉整套对称特征分解带来的是实现量与数值稳定性的双重收益。
>
> 顶点一律夹到本格 bbox 内：QEF 在病态输入（例如 6 个法线互相垂直）下解可以
> 飞到很远，夹取是标准做法，也是 DC 保持"每格一个顶点"结构的前提。

- `class QefSolver`
- `struct DualContouringResult`

### `math/spatial3d/dual_quat.hpp`

> dual_quat.hpp —— 对偶四元数：刚性变换的插值正确表示（header-only）
>
> 为什么需要它：分别对旋转（slerp）与平移（lerp）做插值，得到的是"螺旋线以外"
> 的错误路径——轴心会漂移。对偶四元数把旋转与平移编码进同一个双四元数，
> 用 DLB（dual quaternion linear blending）插值，任意 t 的结果都是刚体变换，
> 且轴心保持不动。终端图表用它做相机/骨骼的平滑过渡。

- `struct DualQuat`

### `math/spatial3d/euler.hpp`

> euler.hpp —— 欧拉角 <-> 四元数/矩阵（header-only）
>
> 欧拉角只用于**用户输入与显示**（拖动条、DSL 配置、日志），不参与内部组合：
> 组合走四元数（quat.hpp），因此这里只提供两个方向的转换。
>
> 旋转顺序按右手系语义定义：`EulerOrder::XYZ` 表示"先绕 X、再绕 Y、最后绕 Z"，
> 与 `R = Rz · Ry · Rx` 等价。**角度 -> 四元数**六种顺序都支持（终端图表 3D 视角
> 只需要 YXZ，其余顺序留给导入外部模型的场景）；**四元数 -> 角度**只有 XYZ / YXZ /
> ZYX 有解析解，其余三种退回 XYZ 分解并把 `Euler::order` 改成 XYZ（见 to_euler）。

- `enum class EulerOrder`
- `struct Euler`

### `math/spatial3d/fast_marching.hpp`

> fast_marching.hpp —— 快速行进法（FMM，header-only）
>
> 解程函方程 |∇T| = 1 / F：给定速度场 F > 0 与种子点（T = 0），求每个格点的到达时间。
> F ≡ 1 时 T 就是测地距离场 —— 距离场 → 等值面（marching_*）→ 终端可视化，一条链。
>
> 实现要点（一阶 Godunov 迎风 + 二叉堆 + 惰性删除）：
> * 每轴只取"已被确定（accepted）"邻点里最小的两个时间，按可用轴数解 1/2/3 维
> 一元二次，判别式为负就降维；
> * 堆里是暂定时间，弹出最小者即可确定（单调性，Dijkstra 式），一次扫完不迭代；
> * 惰性删除代替可减键堆：弹出时比较暂定值与当前值即可判过期。
>
> 精度取舍：一阶迎风在轴向对齐界面上精确，对角方向 O(h) 误差（优于快速扫描，
> 劣于二阶 FMM）。图表用例够用；要更高精度请换二阶迎风，本文件刻意不展开。
> 各向异性间距会破坏 Godunov 单侧差分的简单形式，故用平均格距 h。

- `struct FastMarchingResult`

### `math/spatial3d/feature.hpp`

> feature.hpp —— 特征线提取（header-only）
>
> 三类特征，输出都是**边集**（顶点对），供上层加粗/着色：
> * 锐边（sharp）：相邻两面法线夹角超过阈值。这是"硬边"的几何定义，
> 与渲染里的 smoothing group 同一个判据；
> * 边界环（boundary）：只被一个面引用的边；
> * 脊/谷（ridge/valley）：沿主曲率方向曲率的局部极值。判定用"顶点曲率大于所有邻点"
> 这个保守形式 —— 真正的脊线要求沿**最大主曲率方向**求导，但那个方向在离散网格上
> 只能按切平面投影估，噪声比信号大。保守判据在规则网格上同样能出脊，且不会伪造。
>
> 所有判据都只看两侧面/邻点，不迭代、不生长，因此结果可复现且与遍历顺序无关
> （输出按 (min,max) 顶点对排序）。

- `struct FeatureEdges`

### `math/spatial3d/frustum.hpp`

> frustum.hpp —— 视锥 6 平面 + 剔除判定（header-only）
>
> 平面从**行主序** view-projection 矩阵直接抽出（Gribb–Hartmann）：行主序下
> "第 4 列 ± 第 i 列"给出 6 个平面，不需要转置。抽出的平面法线指向锥内，
> 因此 `signed_distance >= 0` 表示"在内侧"。
>
> 剔除是保守的：返回 false 只表示"确定不可见"，仍可能漏掉真正不可见的物体
> （盒子只测中心与半径，不做逐角点），这符合渲染里对剔除的惯例要求。

- `struct Plane3`
- `struct Frustum`

### `math/spatial3d/half_edge.hpp`

> half_edge.hpp —— 半边结构（header-only）
>
> 所有拓扑算法（细分、重网格、曲率、轮廓线、UV 展开）都要求"从一条边能 O(1)
> 找到它的对边/相邻面"这一条性质。三角面列表做不到：查对边要扫全表，O(F)。
>
> 本实现刻意**不引入第二个网格类型**：Mesh3 仍是唯一的数据载体，半边只是它上面
> 的一层只读索引视图（从 Mesh3 构建，不反向写入）。这样 chart 层拿到的还是普通
> 三角列表，只有需要拓扑的算法才付这层构建代价。

- `struct HalfEdge`
- `class HalfEdgeMesh`

### `math/spatial3d/hidden_line.hpp`

> hidden_line.hpp —— 隐藏线消除：线段按深度缓冲逐点测试（header-only）
>
> 输入是"已经投影到网格坐标 + 带深度"的线段，输出是可见子段（同一坐标系）。
> 这是隐藏线消除里最朴素也最稳的一档：把线段按 DDA 步进，逐点查深度缓冲，
> 连续可见的采样点合并成一段。缺点是被遮挡处的端点精度受步长限制 —— 但终端只有
> 几十行几百列，一个格就是最小可分辨单位，逐点测试已经超出显示精度。
>
> 与 chart 的 `hlr`（隐藏线）同级算法，但那一份在 chart 层处理 Document/Scene 语义；
> 这里只处理"网格 + 深度"，不认识任何上层类型。

- `struct ScreenSegment`

### `math/spatial3d/intersect3.hpp`

> intersect3.hpp —— 3D 求交（射线/线段 × 三角/盒/球/平面，header-only）
>
> 全部返回"是否命中 + 参数 t"（t 是沿 ray 方向的比例，命中点 = origin + t·dir）。
> 约定：(1) dir **不必**归一化，t 的单位随之改变；(2) 只接受 t ≥ 0 的命中
> （射线不向后打）；(3) 退化输入（零长方向、零面积三角）一律返回 false，
> 不返回 NaN 的 t——终端渲染宁可丢一个像素，也不能让坐标变 NaN 扩散到整帧。

- `struct Hit`

### `math/spatial3d/kd_tree.hpp`

> kd_tree.hpp —— 静态 kd 树：kNN 与半径查询（header-only）
>
> 构建：按最大值轴中位数切分（`nth_element`，O(n log n)），只存索引不搬点。
> 查询：kNN 用"上界优先队列 + 分裂平面剪枝"——当 PQ 里已有 k 个且
> `|q[axis] - split|` 超过当前最差距离时整枝跳过，这是 kd 树唯一的剪枝依据。
>
> 树是静态的（构建后不改）：动态插入会让剪枝失效，那种场景用 `spatial_hash.hpp`。

- `class KdTree`

### `math/spatial3d/level_set.hpp`

> level_set.hpp —— 水平集方程（header-only）
>
> 三种操作，都直接在 VolumeGrid 上跑：
> 1. level_set_advance(phi, dt, speed)    —— φ_t + F|∇φ| = 0，一阶 Godunov 迎风；
> 2. level_set_reinitialize(phi)          —— 用 fast_marching 在内外两侧各跑一次
> 单位速度到达时间，得到**精确到一阶**的符号距离，
> 比 PDE 重初始化（φ_τ + sign(φ0)(|∇φ|−1) = 0）
> 少一套 CFL 与收敛判据；
> 3. level_set_curvature_flow(phi, dt, w) —— φ_t = −w·κ|∇φ|，κ = div(∇φ/|∇φ|)，
> 把界面往曲率中心拉（平滑尖刺）。
>
> 为什么重初始化走 FMM 而不是 PDE：PDE 版本要跑几十步、要盯 CFL、还可能在界面附近
> 把零水平集推出原本位置；FMM 版本只解一次程函方程，零水平集位置由种子（符号变化处）
> 决定，天然不动。代价是内外两侧速度场是"单位速度"，不做局部速度修正（不需要）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/spatial3d/lod.hpp`

> lod.hpp —— 细节层级选择（header-only）
>
> 终端画布的分辨率极低（80×24 起），"远处用更少的点/段"是渲染大点云时唯一
> 有效的降复杂度手段。判据用**屏幕占比**而不是世界距离：距离阈值在改缩放时
> 立刻失效，屏幕占比重算一次就跟着变。

- `struct LodTable`

### `math/spatial3d/marching_cubes.hpp`

> marching_cubes.hpp —— 等值面提取入口（header-only）
>
> 本库的 marching cubes 走**立方体→6 四面体分解**（实现见 `marching_tetrahedra.hpp`），
> 不内嵌 256 项三角形查表。取舍写清：
> · 收益：零查表（头文件里没有上千行表数据）、无"歧义面"（经典 MC 的 6 个
> 歧义构型需要额外判定才能不裂洞）、代码量与维护成本低一个数量级。
> · 代价：三角形数量约为经典 MC 的 2 倍。终端画布的分辨率下这个代价无关紧要，
> 点云/体素规模也撑不到需要省那一半三角形的量级。
> 需要严格经典 MC 拓扑（如与外部工具逐三角对比）时应另写带表的实现，不要改这里。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/spatial3d/marching_tetrahedra.hpp`

> marching_tetrahedra.hpp —— 四面体等值面提取（header-only）
>
> 相比 marching cubes 的 256 项查表：四面体分解只有 **16 种顶点内外组合**、
> 只有 1 种歧义（2 内 2 外），且那个歧义在四面体上是"面四边形"，两种三角化
> 都合法、不会产生裂洞。因此这里没有任何查表，代码量是 MC 的十分之一，
> 代价是三角形数量多约 2 倍（每个立方体切 6 个四面体）。
>
> 立方体 → 6 四面体：以 0–6 对角线为公共边切分，6 个四面体恰好铺满立方体
> 且相邻立方体的分解在共享面上一致（都按同一对角线切），因此曲面无缝。

- `class EdgeVertexCache`
- `struct Tet`

### `math/spatial3d/mat4.hpp`

> mat4.hpp —— 4×4 齐次变换矩阵（header-only，行主序）
>
> 约定与图形教材一致：矩阵 × 列向量，元素 m[r*4+c] 即第 r 行第 c 列。
> 变换链 = perspective · look_at，即 clip = perspective(look_at(p))。
>
> 与 matrix/mat4.hpp 的分工：那边是纯代数（Matrix<4,4>、乘逆、谱分解），
> 不认"相机/投影"语义；本头是**3D 变换语义**（view/projection/TRS），
> 并且投影矩阵支持随时改（resize 后改 fovy/aspect 的移动端惯用法）。

- `struct Mat4`

### `math/spatial3d/mesh.hpp`

> mesh.hpp —— 三角网格的通用容器（header-only）
>
> 索引化网格：(positions, indices) 分离存储。所有网格生成器（marching cubes /
> convex hull / subdivision）都产出这个类型，所有消费者（渲染、拾取、法线计算）
> 都只认它——这是 3D 管线里唯一的数据契约，避免每个算法自带一套顶点结构。

- `struct Mesh3`

### `math/spatial3d/mesh_spectral.hpp`

> mesh_spectral.hpp —— 网格拉普拉斯特征模态（header-only）
>
> 求归一化图拉普拉斯 L_sym = I − D^{-1/2} W D^{-1/2} 的**最小几个非零特征值**对应的
> 特征向量。W 用余切权重（几何量，不是拓扑邻接），因此模态反映形状而不是连接关系。
>
> 为什么不直接对 L_sym 做幂迭代：幂迭代收敛到**最大**特征值，而我们要最小。于是改用
> A = I − L_sym 的幂迭代（A 与 L_sym 特征向量相同、特征值 1−λ 互为镜像），每求出一个
> 模态就对已求出的模态（含常数向量）做一次 Gram–Schmidt 正交化 —— 这是子空间迭代的
> 最简形式（power iteration with deflation），不需要 Lanczos/ARnoldi 的复杂度。
>
> 代价：收敛速度由相邻特征值的比值决定，模态越多越慢，且对近简并特征值会退化。
> 对"低频形变 / 图分割 / 聚类"这几个用途够用；要健壮的完整谱，请换 ARPACK 一类的实现。

- `struct SpectralModes`

### `math/spatial3d/morton.hpp`

> morton.hpp —— Z-order 编码与空间排序（header-only）
>
> 用途：把 3D 点按 Morton 码排序后，空间相邻的点在内存里也相邻，逐点遍历的
> 缓存命中率显著上升（体素/点云的通用加速手段）。**只做编码与排序**，不做
> 树结构——树在 morton 序上用"公共前缀分块"即可，见 `bbox_tree.hpp` 的构建。
>
> 位宽：3D 每轴 21 位（总 63 位，塞进 uint64_t）；2D 每轴 32 位（uint64_t）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/spatial3d/obb.hpp`

> obb.hpp —— 有向包围盒（OBB，header-only）
>
> OBB 存在的意义是**倾斜物体的紧包围**：AABB 对旋转 45° 的长条会膨胀到 2 倍，
> 剔除精度直接掉一半。这里只做"中心 + 三个正交半轴"的表示与最常用的两个判定
> （点包含、OBB-OBB），不实现最紧 OBB 拟合（需要协方差 + PCA 特征向量）。

- `struct Obb3`

### `math/spatial3d/octree.hpp`

> octree.hpp —— 八叉树：点云/体素索引与半径查询（header-only）
>
> 与 kd 树的分工：kd 树按"中位数切一个轴"，适合查询分布稀疏的点云；
> 八叉树按"空间等分八格"，天然对齐体素网格、支持"取某层所有非空格"这类
> 操作（体渲染/占位图），代价是极端聚簇时会退化成链——用 `kMaxDepth` 兜底。

- `class Octree`

### `math/spatial3d/param_map.hpp`

> param_map.hpp —— UV 展开：调和映射（边界固定）+ LSCM 简版（header-only）
>
> 调和映射的原理只有一句：内部顶点的 UV 取邻居 UV 的平均（离散 Laplace 方程），
> 边界顶点的 UV 先固定。于是问题变成"边界怎么放"——本实现用**按弧长比例放到
> 单位圆**（Tutte 嵌入），它有一个很强的保证：**只要网格是凸边界的拓扑盘，
> 结果一定无翻转**。这就是为什么它当作默认路径：不需要求解线性系统、
> 不会失败、还有翻转计数可以自检。
>
> LSCM 简版走的是同一套 Gauss-Seidel 迭代，只是把内部顶点的目标从"平均"换成
> "保角"（用两个正交方向的方程交替松弛）。它允许边界自由、形状更接近原曲面，
> 但**没有数学上的无翻转保证**，所以 `flipped_triangles` 必须由调用方检查。

- `struct UvResult`

### `math/spatial3d/pick.hpp`

> pick.hpp —— 射线拾取：命中面 + 重心坐标（header-only）
>
> `intersect3.hpp` 只回答"命中没有、t 是多少"；拾取要的是"命中的是第几个面、
> 面上的哪个位置（重心坐标）"——这样才能把命中点映射回数据点/顶点属性。
> 因此这里在三角形级别做批量求交并在命中间取最小 t。

- `struct PickResult`

### `math/spatial3d/point_cloud.hpp`

> point_cloud.hpp —— 点云基础算子（header-only）
>
> 四件事：法线估计（PCA）、体素下采样、统计离群滤波、ICP 配准。
>
> 邻域一律用**暴力 kNN**，不建 KD 树：这里的输入规模是"终端能可视化的点云"（万级以内），
> 暴力 O(n·k) 的常数比建树 + 指针追逐更小，且完全无状态、无随机、可复现。真要百万点
> 请上 `kd_tree.hpp`，那是另一条路径。
>
> ICP 的旋转用 **Horn 四元数法**求闭式最优解：对 4×4 对称矩阵做幂迭代取主特征向量，
> 避免引入 SVD。代价是极少数近简并构型（输入共线/共面且权重退化）收敛慢，实现里用
> 固定迭代上限兜底，并把最终 rms 交回调用方判断可信度。

- `struct NearestNeighbors`
- `struct IcpResult`

### `math/spatial3d/polygon_offset.hpp`

> polygon_offset.hpp —— 深度偏移（header-only）
>
> 解决"线和面共面打架"（z-fighting）：把线往观察者方向推一点，或按斜率放大偏移量。
>
> 斜率缩放偏移的物理意义：同样 1 个单位法向偏移，在几乎侧对摄像机的面上，
> 沿深度方向的投影会被放大 1/|cos θ| 倍，固定偏移不够用。因此
> offset = factor · max(|dz/dx|, |dz/dy|) + units · 深度量化步长
> factor 与 units 都由调用方给，本文件只做算术 —— 不猜"合适的值"。

- `struct PolygonOffset`

### `math/spatial3d/pose.hpp`

> pose.hpp —— 位姿：位置 + 朝向 + 缩放（header-only）
>
> `Pose` 是"场景里一个对象在哪、朝哪、多大"，与 `Affine3`（通用仿射）的区别是
> 它把缩放单独放且**总是可逆**（compute 时跳过零缩放）。场景图节点、拾取、
> 相机跟随都用它；要矩阵就 `to_mat4()`，要反变换就 `inverse()`。

- `struct Pose`

### `math/spatial3d/projection.hpp`

> projection.hpp —— 投影参数包 + NDC 映射（header-only）
>
> 投影"类型"（透视/正交）与"参数"（fovy/aspect/near/far 或 half-extent）在
> 场景里要一起传，所以打成一个包；`to_ndc` 负责 w 除法与视锥内判定。
> 矩阵构造仍然落到 Mat4::perspective_mutable / Mat4::ortho，不重复公式。

- `enum class ProjectionKind`
- `struct NdcPoint`
- `struct Projection`

### `math/spatial3d/quadtree.hpp`

> quadtree.hpp —— 二维四叉树：点聚合与矩形查询（header-only）
>
> 与 chart 层的聚合桶不同：这里只吃"二维点 + 权重"，输出"哪些点落在矩形里、
> 某区域的总权重/极值"，不涉及任何图表语义（热力图/等值线加速都复用它）。

- `struct Point2`
- `struct Rect2`
- `class QuadTree`

### `math/spatial3d/quat.hpp`

> quat.hpp —— 单位四元数：旋转表示、插值、与 Mat4 互转（header-only）
>
> 为什么内部表示用四元数而不是欧拉角：多层变换叠加（相机轨道 + 物体自转 +
> 4D 旋转平面投影）时欧拉角会万向节死锁，而且线性插值走的是错误路径。
> 欧拉角只出现在"用户输入 / 显示"两端，进出各转一次（见 euler.hpp）。
>
> 约定：本类型的四元数用于表示**旋转**，非单位四元数在参与组合前先归一化；
> 归一化遇到零长度时退化为单位四元数（不抛异常、不产生 NaN）。

- `struct Quat`

### `math/spatial3d/remesh.hpp`

> remesh.hpp —— 各向同性重网格（目标边长 + 切向松弛，header-only）
>
> 每轮迭代四步（Botsch & Kobbelt 的 incremental isotropic remeshing）：
> split（边长 > split_ratio·L 插中点）→ collapse（< collapse_ratio·L 坍缩）
> → flip（按 valence 偏离 6 的能量下降翻内边）→ relax（切向 Laplacian + 投影回原曲面）。
>
> 为什么松弛后必须投影回输入曲面：纯切向松弛会沿曲面滑动，几轮后薄壳会明显缩水；
> 用"原始网格最近点"作投影目标，重网格顶点始终贴在输入曲面上。
> 边界默认钉死（boundary_fixed）：破坏边界折线比留几条过短的边更糟。

- `struct RemeshOptions`
- `struct RemeshResult`
- `class SurfaceProjector`
- `struct RemeshAdjacency`

### `math/spatial3d/rotation.hpp`

> rotation.hpp —— 旋转的常用构造/分解（header-only）
>
> 这里放"由两个方向算一个旋转"这类几何语义，纯矩阵代数在 matrix/，旋转表示在
> quat.hpp；本文件只做**语义层**：从一个/两个向量直接得到旋转，避免调用方
> 反复手写 Rodrigues 公式与正交化。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/spatial3d/sample_triangle.hpp`

> sample_triangle.hpp —— 三角形在离散网格上的采样（header-only）
>
> 契约（3.8 全组同一条）：**几何进、标量出**。这里不产像素、不产颜色、不产字符，
> 只回答"网格的哪些位置落在三角形里、重心权重是多少"。
>
> 实现：边函数（edge function）半平面判定 + 逐行扫描。逐行先求该行与三条边的交点，
> 得到本行的 x 区间，只在该区间内逐格测重心 —— 这就是"长条裁剪"：
> 窄长三角形不会被展开成整个包围盒的逐格循环。
>
> 重心权重对绕序不敏感：按有向面积归一化后，逆时针/顺时针三角形都直接落在 [0,1]。

- `struct GridBounds`
- `struct TriangleSampling`

### `math/spatial3d/sdf.hpp`

> sdf.hpp —— 有符号距离场原语与布尔运算（header-only）
>
> 约定：**负值在内、正值在外**、单位与世界坐标一致（欧氏距离）。
> 这些函数直接可以喂给 `marching_cubes_from_field` 或 `VolumeGrid` 采样。
>
> 只提供解析原语 + min/max 布尔：不做 BSP、不做网格到 SDF 的烘焙（后者需要
> 距离查询加速结构，落地在 `bbox_tree.hpp` 之外，属于离线工具而非运行时）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/spatial3d/shadow_map.hpp`

> shadow_map.hpp —— 光空间深度图 + PCF 可见性查询（header-only）
>
> 输出仍然是标量场（深度网格）与标量可见性（0..1），不产像素。
>
> 深度用投影后的 NDC z：它在透视投影下非线性，但**单调**，做"比大小"足够；
> 若上层需要线性深度（比如按距离衰减的软阴影），请在 light_view_proj 里改，
> 本文件不替你二次线性化。
>
> 已知取舍：完全落在近平面之后的三角形被整块丢弃（不做裁剪），因为图表场景里
> 投影体由调用方精确设置，近平面切割是调用方的责任。

- `struct ShadowMap`

### `math/spatial3d/silhouette.hpp`

> silhouette.hpp —— 轮廓线（header-only）
>
> 轮廓边 = 两侧面朝向观察者的符号不同的边。两种口径：
> * faceted：用面法线判朝向。硬边网格（多面体）的正确做法，轮廓是折线；
> * smooth：用顶点法线判朝向，边两端符号不同即为轮廓。平滑网格上能得到连续的
> 一圈轮廓，代价是轮廓位置受法线插值影响（与渲染器的 silhouette 一致）。
>
> view_dir 约定：**从观察者指向场景**。dots > 0 即背面（朝远处）。透视版本用
> (eye − p) 逐点替换常量方向，因此需要把每个候选的参考点取在面重心上。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/spatial3d/smoothing.hpp`

> smoothing.hpp —— 网格平滑：Laplacian / Taubin / 保体积（header-only）
>
> 只吃 Mesh3 的 positions，顶点邻接由 indices 现算（一次 O(F)，比建半边便宜）。
>
> 三个函数的取舍：
> · laplacian：最朴素，几轮就明显缩水（体积蒸发），只适合"消锯齿"这种一次性用途；
> · taubin：λ/μ 两步（μ 为负），把收缩抵消掉——需要保形的场合**默认用它**；
> · volume_preserving：Taubin 之后按包围体积做一次整体缩放，处理"极端曲率
> 区域仍缓慢缩水"的残余项。缩放是全局的，会略微改变局部尺寸，这是刻意的
> 折中（真正的局部保体积需要逐顶点体积权重，本库不打算做到那么重）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/spatial3d/spatial_hash.hpp`

> spatial_hash.hpp —— 均匀网格空间哈希（header-only）
>
> 适用：点密度**近似均匀**的粒子/点云邻域查询。密度差异大时（聚簇）均匀网格
> 会退化（多数点挤在一个格子里），那种情况该用 `kd_tree.hpp`——这是刻意的分工，
> 两个实现各有明确适用面，不做"自适应网格"折中。
>
> 实现：`unordered_map<cell_key, vector<index>>`，cell 边长固定。

- `class SpatialHash`

### `math/spatial3d/sphere.hpp`

> sphere.hpp —— 包围球与球体求交（header-only）
>
> 包围球只用于**剔除与自动取景**，不追求最紧：中心取包围盒中心、半径取到最远点，
> 加 2% 余量吸收浮点误差。最紧包围球（Welzl）在 3D 里代价高而收益仅几个百分点，
> 对终端图表毫无意义，因此刻意不做。

- `struct Sphere3`

### `math/spatial3d/subdivision.hpp`

> subdivision.hpp —— 细分曲面：Loop / Catmull-Clark（header-only）
>
> Mesh3 只有三角面，所以：
> · `loop_subdivide` 是标准 Loop（三角网格的正牌细分）；
> · `catmull_clark_subdivide` 在三角网格上按 CC 的顶点/边/面点规则做一次
> 1→3 四边形化再三角化（CC 的标准形式是四边形网格；三角网格上这是等价
> 推广，产出比 Loop 更"方"的表面）。
> 不做蝴蝶细分：它的优势在带尖特征的插值型细分，而这里没有特征边标注机制，
> 按普通边用蝴蝶权重反而会产生过冲。

- `struct EdgeTable`

### `math/spatial3d/surface_nets.hpp`

> surface_nets.hpp —— 快速等值面：每格一个顶点、每边一个四边形（header-only）
>
> Surface Nets 与 Marching Cubes 的区别只有两点：
> 1. **顶点在格内，不在格边上**——每格（含符号变化的格子）放一个顶点，位置取该格
> 所有穿越边交点（线性插值）的平均值。相邻格子天然共享顶点，不必去重。
> 2. **不需要 256 项查表**：格子的 8 个角点混合符号时，对 12 条边逐条判断是否穿越，
> 每条穿越边连接它周围 4 个格子的顶点，形成一个四边形。
> 代价是没有 MC 的形状保真（顶点被压到格心附近），收益是内存占用与实现量都显著更低，
> 且在纯终端可视化里（等值面最终要栅格化成字符/半块）这种精度差异基本看不出。

- `struct SurfaceNetsResult`

### `math/spatial3d/tangent_space.hpp`

> tangent_space.hpp —— 切线空间（TBN）构建（header-only）
>
> 法线贴图要靠 TBN 把纹理空间的方向掰到世界空间。这里只做数学，不读贴图：
> 给 positions + uvs + indices + normals，返回每顶点的正交 TBN。
>
> 用 Lengyel 的逐三角形累加：每个三角形解出 ∂P/∂u 与 ∂P/∂v，按面积权重不显式加权
> （累加密度的天然权重就是面积），再做 Gram–Schmidt 让 tangent 与 normal 正交，
> bitangent 的手性（±）交给 handedness 累加值的符号决定 —— 镜像 UV 的网格也能对。

- `struct TangentFrame`

### `math/spatial3d/texture.hpp`

> texture.hpp —— 标量贴图采样（header-only）
>
> 3.8 的贴图是**标量场**：一张 double 网格 + 采样方式。不给 RGB —— 颜色属于
> core::Rgb / color 层，这里只提供"采一个数"的算术。上层要三通道就调三次或自己封装。
>
> 覆盖：最近邻 / 双线性 / 三线性（mip 链），clamp / repeat / mirror 三种环绕，
> 以及按屏幕空间导数选 mip 层（避免远处闪烁）。

- `enum class WrapMode`
- `struct TextureView`
- `struct MipChain`

### `math/spatial3d/transform.hpp`

> transform.hpp —— 变换的组合/分解与相机投影构造（header-only）
>
> 本文件是"语义层薄壳"：组合/分解、look_at、perspective、auto_fit 都在这里，
> 底层仍然只调用 Mat4 的成员构造，不重新推导矩阵公式。分解出的平移/旋转/缩放
> 与 `Affine3`（分离存储）配合使用；需要四元数就直接取 `rotation()`。

- `struct Decomposed`

### `math/spatial3d/transform_stack.hpp`

> transform_stack.hpp —— 变换栈（场景图 push/pop，header-only）
>
> 场景图遍历时每进一层乘一个局部矩阵、出层还原——用栈而不是递归传参，
> 好处是深度优先遍历里只有一条"当前矩阵"，任何时刻取它就是世界矩阵。
>
> 语义：`push()` 先把当前矩阵复制压栈（不改变当前），`push(m)` 再左乘 m；
> `pop()` 出栈恢复。深度上限固定，栈满时 push 变成 no-op（不抛异常）——
> 图表场景图的深度是个位数，触顶说明写错了调用方，no-op 至少不会崩。

- `class TransformStack`
- `class TransformScope`

### `math/spatial3d/triangle.hpp`

> triangle.hpp —— 三角形语义（法线/面积/重心/包含判定，header-only）
>
> 2D/3D 的通用多边形算法在 geom/，这里只放**三角形**这一种最常用的形状：
> 它的重心坐标有解析解、包含判定无歧义，因此值得单独一个类型而不是走通用多边形。

- `struct Triangle3`

### `math/spatial3d/triangulate.hpp`

> triangulate.hpp —— 耳切三角化（header-only）
>
> 输入二维简单多边形（可能带洞），输出指向输入点集的下标三元组。
> 只做耳切：O(n²)，对终端图表几十个轮廓点足够；不做约束 Delaunay（那需要
> 扫描线 + 鲁棒谓词，另一个量级）。
> 三条真实数据上必须过的边界：退化共线（严格凸才当耳）、洞（桥接进外环）、
> 绕序（内部统一按 CCW 处理，输出 CCW）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/spatial3d/viewport.hpp`

> viewport.hpp —— NDC/像素坐标互转（header-only）
>
> 终端画布的 y 轴向下，NDC 的 y 轴向上，这一处符号翻转是最常见的 3D 上下颠倒
> 来源；只在 `ndc_to_screen` 里翻一次，其它地方一律按 NDC 处理。

- `struct Viewport`

### `math/spatial3d/volume_grid.hpp`

> volume_grid.hpp —— 稠密标量场网格（header-only）
>
> 等值面提取（marching cubes）、体渲染、SDF 采样的公共底座：规则网格 + 标量值，
> 查询用三线性插值，梯度用中心差分。故意只支持**轴对齐规则网格**——稀疏/自适应
> 网格的复杂度在终端渲染场景里完全换不回收益。

- `class VolumeGrid`

### `math/spatial3d/voronoi3d.hpp`

> voronoi3d.hpp —— Voronoi 单元（Delaunay 的对偶，header-only）
>
> 严格来说 Voronoi 单元是"到本 site 比到任何其他 site 都近的点集"，是一个凸
> 多面体。本实现只取它在 Delaunay 上的**对偶骨架**：site 的单元顶点 = 与该
> site 相邻的四面体的外心。这足以支撑"Voronoi 中心点标注/邻接关系/最近邻
> 可视化"，但**不是**裁剪好的凸多面体（那需要逐半空间裁剪，见文件末尾说明）。
>
> 取这个口径的理由很实在：终端图表里 Voronoi 的用法基本是"画格心 + 画相邻
> 连线"，没人要真的看到凸多面体的每个面；裁成多面体多出来的代码量与运行时间
> 换不到可见收益。真需要凸多面体时，用 hyperplane/site 平面集合自己做裁剪。

- `struct VoronoiCell`
- `struct Voronoi3D`

### `math/spatial4d/bounds4.hpp`

> bounds4.hpp —— 4D 轴对齐包围盒（header-only）
>
> 和 3D 的 Bounds 一样是 [min, max] 逐轴夹持，但 4D 多一个常被忽略的坑：
> 变换后的 AABB 必须用 16 个角点重算，不能只变换 min/max 两个点——旋转会把
> 原先的极值轴互换，只变换两点会得到一个偏小（甚至空）的盒子。

- `struct Bounds4`

### `math/spatial4d/camera4.hpp`

> camera4.hpp —— 4D→3D 透视投影（header-only，"除以 W"的齐次除法）
>
> 4D 管线第一阶段的世界→3D：把 4D 相机架在第 4 轴（W）上、看向原点，对 Vec4
> 做透视除法，产出 spatial3d::Vec3（交给 3D 轨道相机做第二阶段 3D→2D）。
> spatial3d::Camera 吃 Vec3 出画布坐标，本结构吃 Vec4 出 Vec3——串起来即完整
> 4D→2D 链。3D 向量语义归 spatial3d，两者同在 L1 math，依赖方向合法。

- `struct Projected4`
- `struct Camera4`

### `math/spatial4d/cross4.hpp`

> cross4.hpp —— 4D 三重叉积 / 超平面法向（header-only）
>
> 4D 里"垂直于三条向量"的那个方向就是三重叉积：n = cross4(a,b,c)，模长等于
> 三向量张成的平行六面体的 3-体积。它是 4D 超平面法向的唯一来源（hyperplane）、
> 也是 4D 多胞体面法向与切片方向的原语（polytope4 / slice4）。
>
> 两个必须写在契约里的点：
> 1. 退化判据用 |n| 而不是某个坐标：三向量线性相关时 n 全零，符号毫无意义。
> 2. 超平面没有方向（n 与 −n 是同一张平面）。要比较两张平面必须先把符号统一，
> 否则同一组端点换个顺序就得到相反法向，"点在平面上侧还是下侧"会随机翻转。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/spatial4d/delaunay4.hpp`

> delaunay4.hpp —— 4D Delaunay 剖分（空外接超球枚举），header-only

- `struct Delaunay4`

### `math/spatial4d/field4.hpp`

> field4.hpp —— 4D 标量场视图（span + 4 维尺寸 + 轴序），header-only

- `struct Field4`
- `struct Field4Values`
- `struct Field4Vector`

### `math/spatial4d/field4_ops.hpp`

> field4_ops.hpp —— 4D 场的逐点算子、微分算子、沿轴归约与重采样，header-only

- `struct Field4MultiValues`
- `enum class Field4Reduce`

### `math/spatial4d/hopf.hpp`

> hopf.hpp —— Hopf 纤维化 S³ → S²，header-only

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/spatial4d/hull4.hpp`

> hull4.hpp —— 4D 凸包（4-子集支撑超平面枚举），header-only

- `struct Hull4Facet`
- `struct ConvexHull4`

### `math/spatial4d/hyperplane.hpp`

> hyperplane.hpp —— 4D 超平面（3 维仿射子空间）（header-only）
>
> 4D 里的"平面"是 3 维超平面，由 单位法向量 + 偏移量 描述：n·p = offset。
> 四点确定一个超平面，法向量是三条边向量的 4D 叉积（3×3 余子式展开）。
> 退化判据必须用 |n| 而不是行列式符号：四点共面时叉积的模趋零，符号毫无意义。

- `struct Hyperplane4`

### `math/spatial4d/interp4.hpp`

> interp4.hpp —— 4D 插值（4-单形重心 / 网格四线性 / 距离反比），header-only

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/spatial4d/marching4.hpp`

> marching4.hpp —— 4D 等值面提取（逐 4-单形，输出 4D 三角网格），header-only

- `struct Mesh4`

### `math/spatial4d/mat5.hpp`

> mat5.hpp —— 5×5 齐次矩阵（header-only，行主序，4D 齐次坐标）
>
> 约定与 spatial3d/mat4.hpp 一致：矩阵 × 列向量。用 5×5（而非 4×4）容纳 4D
> 齐次坐标 (x,y,z,w,1)：`transform(p)` 计算 M·(x,y,z,w,1) 并取前四个分量，
> 平移也落进同一个矩阵（与 mat4 的 w=1 齐次平移同思路）。
>
> 4D 旋转与 3D 的本质区别：3D 只有 3 个坐标轴、旋转发生在**轴正交的平面**里
> （XY/XZ/YZ）；4D 有 4 个轴，任取两轴张成一个旋转平面，共 C(4,2)=6 个：
> XY(0,1) XZ(0,2) XW(0,3) YZ(1,2) YW(1,3) ZW(2,3)。

- `struct Mat5`

### `math/spatial4d/polytope4.hpp`

> polytope4.hpp —— 4D 正多胞体线框生成（header-only）
>
> chart/spatial4d/wire.hpp 要的是「顶点表 + 边表」，此前没有任何库内生成器：
> 超立方体的 16 顶点 / 32 边是在 examples/74、examples/75 与 gui_win32 demo 里
> 各手写一遍的。这里把几何收进 math 层，示例与 GUI 只消费。
>
> 四个正多胞体（都按"所有边长 = edge_length"输出，具体尺度由参数定，默认 2.0）：
> 4-cube   {4,3,3}  tesseract4  16 顶点 / 32 边（4-正则）
> 4-simplex{3,3,3}  simplex4     5 顶点 / 10 边（5-cell，完全图）
> 16-cell  {3,3,4}  cell16_4     8 顶点 / 24 边（6-正则，超八面体）
> 24-cell  {3,4,3}  cell24_4    24 顶点 / 96 边（8-正则，唯一自对偶）
>
> 只产线框，不产面/胞：终端线框渲染只用边，面级数据（4D 光栅化所需）等真有消费者再加。

- `struct Polytope4`

### `math/spatial4d/projection4d.hpp`

> projection4d.hpp —— 4D → 3D/2D 投影（header-only）
>
> 4D 透视没有"眼睛在某个点"的直观几何，但公式与 3D 完全同构：观察者站在
> w = +d 处看向 w = 0，把点沿 w 方向压到 w = 0 的"视网膜"上：
> (x,y,z,w) → (x,y,z) · d / (d − w)
> d − w ≤ 0 表示点落在观察者身后或在视网膜平面上，必须判为不可见（否则会翻号）。

- `struct Projection4d`
- `struct Projected4d`

### `math/spatial4d/rotation4.hpp`

> rotation4.hpp —— 六个平面生成元与双旋转（header-only）
>
> 4D 旋转的自由度是 6（三个两两正交的旋转平面两两组合）。`rotate_plane` 来自
> mat5，本文件只补"语义层"：把平面写成命名常量、给出**双旋转**（两个正交平面
> 同时旋转，等角或不等角）的构造与判定。
>
> 关键事实：SO(4) 里任意两个**正交平面**的旋转互不干扰，因此可以直接相乘；
> 两个不垂直的平面组合后不再是"绕平面转"，必须走 so4.hpp 的指数映射。

- `enum class Plane4`

### `math/spatial4d/rotor4.hpp`

> rotor4.hpp —— 4D 旋量（双四元数）表示（header-only）
>
> 4D 旋转最紧凑正确的表示不是 6 个角（有 ±2π 周期与等角退化），而是**两个单位
> 四元数**：p' = qL·p·qR*。它把 SO(4) = (S³×S³)/{±1} 的双覆盖直接摆出来：
> 复合只需两组四元数乘法，插值只需两次 S³ slerp，且没有万向锁。
>
> 分量约定 q = (实部, i, j, k)，与 so4_sampling 的左/右乘矩阵一致。

- `struct Rotor4`
- `struct Rotor4Angles`

### `math/spatial4d/simplex4.hpp`

> simplex4.hpp —— 4D 单纯形（5-cell）：体积 / 重心坐标 / 包含判定，header-only

- `struct Simplex4`

### `math/spatial4d/slice4.hpp`

> slice4.hpp —— 4D 线框的超平面切片（header-only）
>
> 4D 形体的"截面"是 3D 的，但终端上看 4D 最省事的表达是：把每条边与切片超平面的
> 交点挑出来，连成一圈/一团点。这里只做前半段——**求交点集**，且只承认两类点：
> 1. 边跨过超平面（两端异侧）→ 一个交点；
> 2. 端点本身贴在超平面上（|d| ≤ eps）→ 该端点。
> 交点集是"形"的来源：想画成线框就按边顺序连，想画点云就逐点打点；排序/成环涉及
> 面上相邻关系，等真有消费者再加，不在这里猜。
>
> 落在超平面内的整条边会贡献两个端点，语义上正确（这条边属于截面）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/spatial4d/so4.hpp`

> so4.hpp —— SO(4) 的指数/对数映射与双旋转分解（header-only）
>
> 3D 旋转 3 个数就够，4D 要 6 个；且 SO(4) = (S³×S³)/{±1}，任意 4D 旋转都能写成
> **两个平面旋转之积**，两角可以不等。要拿到这两个角/平面并做唯一插值，只能走
> 李代数（反对称矩阵）的 log/exp。
>
> 符号约定与 mat5::rotate_plane 一致：生成元 E_k 的 (i,j) = −1、(j,i) = +1，
> 所以 so4_exp({a,0,0,0,0,0}) == rotate_xy(a)，不会翻号。

- `struct So4Invariants`
- `struct DoubleRotation`

### `math/spatial4d/so4_sampling.hpp`

> so4_sampling.hpp —— SO(4) 上的均匀采样与 Haar 密度（header-only）
>
> SO(4) 的 Haar 测度不是 SO(3) 那样"轴角均匀"。用双四元数 (qL,qR) ∈ S³×S³ 表示时
> r = qL p qR*，均匀采样等于分别在两个 S³ 上均匀取点——这是最省事且严格正确的做法。
> 若改用双角 (θ1,θ2) 参数化，密度要乘 (cos θ1 − cos θ2)² sin θ1 sin θ2，否则会
> 在等角处（θ1=θ2）漏样本。

- `struct So4Sampler`

### `math/spatial4d/transform4.hpp`

> transform4.hpp —— 5×5 构造与分解：平移 / 6 平面旋转 / 缩放（header-only）
>
> 与 spatial3d/transform.hpp 同一套语义：compose = T·R·S，decompose 逆运算。
> 4D 的旋转部分有 16 个元素，分解时对 4 个列向量做 Gram-Schmidt —— 与 3D 完全
> 同构，只是维数从 3 变 4。

- `struct Decomposed4`

### `math/stats/stats.hpp`

> math/stats.hpp —— 描述统计（header-only）
>
> NumPy/pandas 统计函数的最小集：均值、中位数、方差/标准差、协方差、皮尔逊相关。
> 设计约定：
> * 输入一律 std::span<const double>，不用模板——调用方传 vector/array/C 数组皆可，
> 且每个 TU 只编译一份展开，守住"编译极速"。
> * NaN 视为缺失并**跳过**（与 util/data/rolling 同口径）；空输入或全 NaN 返回 quiet NaN。
> * 均值用 Kahan 补偿求和；方差用 Welford 单遍算法——长序列上不丢有效位。
> * 不抛异常、不分配堆内存（median 内部的局部 vector 除外）。

- `struct TukeyFence`

### `math/stats/stats_filter.hpp`

> math/stats_filter.hpp —— 滑动统计滤波（header-only）

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/stats/stats_fit.hpp`

> math/stats_fit.hpp —— 线性/多项式拟合与 R²（header-only）

- `struct LinearFit`

### `math/stats/stats_histogram.hpp`

> math/stats_histogram.hpp —— 分箱/直方图/密度估计（header-only）

- `struct Histogram`

### `math/strided_span.hpp`

> math/strided_span.hpp —— 跨层数据边界的唯一形态：指针 + 维长 + 步长（header-only）
>
> 为什么需要它：上层（data(4)）支持 strides 与广播，切片视图（隔列、转置、广播行）
> 没有连续内存可指。硬转 std::span 只能内部拷贝，"零拷贝"变成"静默拷贝"；但"非连续
> 就一律拷贝"同样错——一份 10^7 元素的体数据拷贝就是 80 MB，比它造成的 cache miss 更贵。
>
> 因此本类只描述视图，不做任何决定；由调用方按两个判定分档（结构文档 5.9）：
> * contiguous()      —— 全连续，可零成本转 std::span；
> * unit_innermost()  —— 最内层 stride == 1，外层算基址、内层原生指针递增（可向量化）。
>
> 约定：
> * strides 可为负（翻转视图）或 0（广播）。任何写入语义都必须先拒绝 stride == 0：
> 同一元素被多次引用，写谁是不确定的。
> * 本类**不**延长底层数组寿命；生命周期由调用方保证（结构文档 8.7）。
> * 不做边界检查（debug 断言除外），热循环里的下标由调用方保证。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/vec/unit.hpp`

> math/vec/unit.hpp —— 唯一向量模板 Unit<Dim, Scalar>（策略 A，L1）
>
> 设计取舍（相对策略 A 文档的两处刻意偏差）：
> 1. 文档用"匿名 union + 命名成员"实现 v.x/v.y；匿名 struct 是 GNU 扩展，
> 本工程 -Wpedantic + CI -Werror 会直接报错。改为 Dim=2/3 偏特化**直接放命名成员**，
> operator[] 用 constexpr switch 映射，同样零额外内存、标准合规。
> 2. 不对齐强加 alignas：Unit<3,float> 强对齐到 16 会多占 4 字节且制造平台差异，
> 自然对齐才是稳定的 ABI 基线（见结构文档对照表）。
>
> 主力四组（2/3 维 × float/double）在 .cpp 显式实例化 + 头文件 extern template；
> 其它组合照常隐式实例化，无运行时分支。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/vec/vec2.hpp`

> math/vec/vec2.hpp —— 2D 向量别名（header-only）
>
> 策略 A：结构体只有 `Unit<Dim, Scalar>` 一份，本头只给 2D 常用组合起人话名字，
> 不引入新类型、不做任何运算转发（运算一律在 unit.hpp 的 UnitOps 里）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/vec/vec3.hpp`

> math/vec/vec3.hpp —— 3D 向量别名（header-only）
>
> 同 vec2.hpp：别名头，真源是 unit.hpp 的 `Unit<3, Scalar>`。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/vec/vec4.hpp`

> math/vec/vec4.hpp —— 4D 向量别名（header-only）
>
> 同 vec2.hpp：别名头，真源是 unit.hpp 的 `Unit<4, Scalar>`。
> 注意 4×4 齐次变换本体在 math/spatial3d、math/spatial4d（L1），本层只提供向量代数。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/vec/vec_swizzle.hpp`

> math/vec/swizzle.hpp —— 分量重组/洗牌（header-only）

- （无命名空间级声明，或为纯宏 / 伞形头）

### `math/vec/vec_utils.hpp`

> math/vec/utils.hpp —— 向量插值、限长、反射/折射、投影、正交（header-only）

- （无命名空间级声明，或为纯宏 / 伞形头）

## util（L1）

### `util/assert.hpp`

> assert.hpp —— 断言宏（header-only）
>
> 错误处理的第二档（另一档是 core/error.hpp 的 Result）：
> * TERMCHART_ASSERT       —— Release 下也生效（契约破坏必须早失败）；
> * TERMCHART_DEBUG_ASSERT —— 仅 NDEBUG 未定义时生效（昂贵的不变量检查）；
> * 渲染热路径**不要**用它做常规校验：那里用钳位或 Result。
>
> 失败时直接 abort 而非抛异常：不动 ODR/ABI，也不让调用方以为"能 catch 回来"。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `util/base64.hpp`

> base64.hpp —— 标准 base64（RFC 4648，含 '=' 填充）
>
> 本文件是**规格文件清单之外的补充**，理由：OSC 52 剪贴板（term/，L2）与
> kitty / iterm2 图像协议（protocol/，L9）都需要 base64，而 term 在 protocol 之下，
> 不能反向依赖。把唯一实现放在最底层 util/，所有需要方都调这里，避免出现第二份
> 实现后各自漂移（protocol 里原先那份内联实现已改调本文件）。
>
> 纯函数、无状态、无 I/O；列入 header-only 清单。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `util/bits.hpp`

> bits.hpp —— 位操作（header-only）
>
> 光栅器（raster/*）与制表符绘制大量依赖位掩码：这里是**唯一**的位操作归口，
> 避免各处手写 `1 << (n - 1)` 而错位。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `util/file.hpp`

> file.hpp —— 以 UTF-8 路径打开文件
>
> 为什么需要这一层：Windows 上 `std::fopen(path, ...)` 的窄字符版本按**当前 ANSI
> 代码页**解释路径，而库内路径一律是 UTF-8。用户名含中文时（`C:\Users\琳琳\...`）
> 直接 fopen 必然失败——调用方明明传了正确路径，却拿到 IoError。
>
> 收口策略：所有「按调用方给的路径读写」都走 fopen_utf8，平台差异只落在
> src/util/file_win32.cpp / file_posix.cpp，公开头不出现任何 #ifdef。

- `TERMCHART_API std::FILE* fopen_utf8(const std::string& path, const char* mode)`

### `util/format.hpp`

> format.hpp —— 轻量整数 / 浮点格式化
>
> 为什么不用 iostream / std::format：
> * iostream 受 locale 影响，同一份程序在不同机器上输出不同（golden 测试会炸）；
> * std::format 依赖较新的标准库且体积大；项目只要"固定小数位 + 去尾零"两种。
> 因此这里用 <charconv> 的 to_chars：locale 无关、无分配、最快。

- `TERMCHART_API std::string format_double(double value, int precision = 2)`
- `TERMCHART_API std::string format_double_trimmed(double value, int precision = 2)`
- `TERMCHART_API void append_double(std::string& out, double value, int precision = 2)`
- `TERMCHART_API std::string format_int(std::int64_t value)`
- `TERMCHART_API std::string format_compact(double value, int precision = 1)`
- `TERMCHART_API std::string to_hex_string(const Rgb& color)`

### `util/geo/geojson.hpp`

> util/geo/geojson.hpp —— GeoJSON 解析（最小集，仅 FeatureCollection）
>
> GeoJSON 规范参考 RFC 7946。本文件只覆盖：
> * FeatureCollection → 一组 Polygon / MultiPolygon（边界数据）；
> * 每个 Feature 的 `properties` 全部拷成 std::string → std::string；
> * `geometry.type == "Polygon" | "MultiPolygon"`（其他类型抛错并返回 false）；
> * 坐标数组 [lon, lat] → Point（高度忽略）。
>
> 用途：把世界地图/中国省份/主要城市的边界从 assets/maps/*.json 读进 termchart，
> 再走 util::geo::projection 投影到画布坐标系。
>
> 故意不写：
> * GeometryCollection（用得少，Poly/MultiPoly 已覆盖 ≥99% 边界数据）；
> * 弧线（RFC 7946 §3.1.6 弧线段，termchart 用直线段足够）；
> * 跨子午线环（antimeridian cutting）—— caller 自己预处理。
>
> 错误：解析失败返回 false，错误信息通过 out_error 输出。

- `struct GeoPolygon`
- `struct GeoFeatureCollection`
- `struct GeoBounds`

### `util/geo/projection.hpp`

> util/geo/projection.hpp —— 经纬度 → 平面投影
>
> 极简集：4 种最常用投影，纯函数、零依赖、终端坐标友好（aspect 由 caller 自定）。
> 输入：纬度（-90..90）+ 经度（-180..180）→ 输出：平面 (x, y)（单位无定义，
> 调用方决定 1 单位 = 多少字符格 / 多少像素）。
>
> 约定：y 向上为正（北向上）；调用方需要"y 向下"时自行取负。
>
> 边界：极点附近 Mercator / Equirectangular 输出趋于无穷，由 caller 钳制。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `util/geom.hpp`

> geom.hpp —— 平面几何：点线距离、线段关系、多边形面积/重心/凸包
>
> 只依赖 core（Point），纯函数、无状态、无 I/O。`graph/crossing` 的严格相交判定
> 与这里是同一套规则，图模块直接复用本文件，不再各写一份。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `util/grapheme.hpp`

> grapheme.hpp —— grapheme cluster 边界检测（UAX #29 简化版）
>
> 这里是**唯一做分割**的地方（core/grapheme.hpp 只定义数据结构）。
> 属性区间表来自 detail/grapheme_tables.hpp（层号 -1，任何层可用）。
>
> 实现的规则集：GB3（CR×LF）、GB4/GB5（控制符自成簇）、GB6–GB8（Hangul）、
> GB9（×Extend/ZWJ）、GB9a（×SpacingMark）、GB9b（Prepend×）、
> GB11（ZWJ×扩展象形）、GB12/GB13（地区旗标成对连缀）。
> 未实现 emoji 序列的全部细则（UAX #51 的杂项键帽等）——见 ROADMAP 阶段 7。

- `TERMCHART_API std::size_t next_boundary(std::string_view text, std::size_t pos) noexcept`
- `TERMCHART_API std::size_t cluster_count(std::string_view text) noexcept`
- `TERMCHART_API std::size_t next_boundary(std::span<const char32_t> text, std::size_t pos) noexcept`
- `TERMCHART_API std::size_t cluster_count(std::span<const char32_t> text) noexcept`
- `TERMCHART_API std::vector<GraphemeCluster> split_clusters(std::string_view text)`
- `TERMCHART_API bool is_extended_pictographic(char32_t cp) noexcept`

### `util/logging.hpp`

> logging.hpp —— 分级日志，编译期可关
>
> 两级开关：
> * 运行期 set_log_level()：默认 Info；
> * 编译期 TERMCHART_MAX_LOG_LEVEL（0..5），高于它的 TERMCHART_LOG_* 直接编译消失，
> 保证 Release 里日志分支零成本。
> sink 可替换：测试用 capture_log() 抓取输出，不写 stderr。

- `enum class LogLevel : std::uint8_t`
- `TERMCHART_API void set_log_level(LogLevel level) noexcept`
- `TERMCHART_API LogLevel log_level() noexcept`
- `TERMCHART_API const char* level_name(LogLevel level) noexcept`
- `TERMCHART_API void write_log(LogLevel level, std::string_view message) noexcept`
- `TERMCHART_API void capture_log_begin() noexcept`
- `TERMCHART_API std::vector<std::string> capture_log_end() noexcept`

### `util/math.hpp`

> math.hpp —— 标量数学（header-only）
>
> 只提供终端绘图真正需要的那几个函数；依赖 <cmath> 但不引入 eigen/boost。
> 所有函数 constexpr / noexcept：布局与缩放是在热路径上跑的。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `util/polymorph/any_props.hpp`

> @concept C-07
> any_props.hpp.hpp —— 任意属性表
> 手工填实：按名字保存任意属性标记。

- `class AnyProps`

### `util/polymorph/component_ref.hpp`

> @concept C-07
> component_ref.hpp.hpp —— 组件引用
> 手工填实：以 64 位 id 表示组件引用。

- `class ComponentRef`

### `util/polymorph/dispatch_policy.hpp`

> @concept C-07
> dispatch_policy.hpp.hpp —— 分发策略
> 手工填实：决定事件分发是冒泡还是捕获。

- `enum class DispatchPolicy : std::uint8_t`

### `util/polymorph/interface.hpp`

> @concept C-07
> interface.hpp.hpp —— 接口擦除槽
> 手工填实：保存类型 id 与函数指针。

- `struct Interface`

### `util/polymorph/small_any.hpp`

> @concept C-07
> small_any.hpp.hpp —— 小型任意值
> 手工填实：固定容量内联存储的小型任意值。

- `class SmallAny`

### `util/polymorph/type_id.hpp`

> @concept C-07
> type_id.hpp —— 无 RTTI 的编译期类型标识（S14.2，header-only）

- `class SmallAny`

### `util/polymorph/vtable.hpp`

> @concept C-07
> vtable.hpp.hpp —— 手写虚表
> 手工填实：构造/析构/调用三个函数指针。

- `struct VTable`

### `util/random.hpp`

> random.hpp —— 可复现伪随机（header-only）
>
> 为什么自带：**可复现**是硬需求。散点抖动、力导向初始布局、用例 fixture
> 都要"同一个种子得到同一个结果"，std::random_device/mt19937 的默认初始化做不到。
> 算法：splitmix64（无状态争用、质量足够、实现 20 行）。

- `class Rng`

### `util/scheduler.hpp`

> scheduler.hpp —— 单线程定时任务调度器
>
> 不建线程、不读时钟：**调用方每个 tick 传入"现在"**，调度器据此决定谁到期。
> 于是它是纯逻辑，可以确定性地测（配合 util/timer 的注入时间点），也不会出现
> "库内部偷偷起了个线程"这种事。线程与事件循环属于 app/（L20）。
>
> 周期任务采用**固定间隔、不补偿追赶**：每次触发后从当次时刻重排下一次。
> 长时间卡顿（例如调试器断住）之后不会一次补跑几十次——那会让界面雪崩。

- `class Scheduler`

### `util/task.hpp`

> task.hpp —— 可取消任务句柄
>
> 用途：把"这件事还要不要继续做"从执行体里解耦出来。执行体只持有只读的
> `CancellationToken`（随时问一句 cancelled()），发起方持有 `TaskHandle`
> （可 cancel、可在收尾时 finish）。两者共享一份原子状态，因此 cancel 可以在
> 别的线程发生。
>
> 边界说明：这里**不建线程、不排队、不调度**——只提供取消语义。要定时请用
> util/scheduler，要线程请用 app/（L20）。

- `class TaskState`
- `class CancellationToken`
- `class TaskHandle`

### `util/text.hpp`

> text.hpp —— 文本排版：截断、对齐、换行、填充
>
> 所有操作以**显示宽度**而非码点数为单位——这是终端排版与 Web 的根本差异之一。
> 因此全部依赖 util/wcwidth.hpp 与 util/grapheme.hpp。

- `enum class Align : std::uint8_t`
- `TERMCHART_API std::string repeat(char32_t cp, std::size_t n)`
- `TERMCHART_API std::string pad(std::string_view text, int width, Align align = Align::Left, char32_t pad_char = U' ')`
- `TERMCHART_API std::string truncate(std::string_view text, int max_width, Align align = Align::Left, std::string_view ellipsis = "...")`
- `TERMCHART_API std::vector<std::string> wrap(std::string_view text, int width, bool force_break = true)`
- `TERMCHART_API std::string fit(std::string_view text, int max_width, Align align = Align::Left)`

### `util/timer.hpp`

> timer.hpp —— 单调时钟、秒表、帧计时、超时判断
>
> 全部基于 `std::chrono::steady_clock`：它单调递增，不受系统时间调整影响，
> 适合测耗时；而"墙上时间"应当用 system_clock，本模块不掺和。
>
> 可测试性：帧计时与超时都提供**注入时间点**的接口（tick_at / expired_at），
> 单测因此不依赖真实时间流逝（也不会因为机器慢而抖动）。

- `class Stopwatch`
- `class FrameTimer`
- `class Timeout`

### `util/utf8.hpp`

> utf8.hpp —— UTF-8 编解码，对非法序列容错
>
> 容错策略（这是本文件的核心决策）：**永不抛异常、永不 UB**。
> 输入可能来自 CSV、来自管道、来自 fuzz（tests/fuzz/fuzz_utf8.cpp）：
> * 非法序列 → 产出 U+FFFD，**只消耗 1 字节**后继续（保证游标一定前进）；
> * 截断序列 → 同上；调用方可选地把 "consumed < 期望" 当作"数据还没到"。

- `struct Utf8Decode`
- `TERMCHART_API Utf8Decode decode(std::string_view bytes, std::size_t pos) noexcept`
- `TERMCHART_API std::size_t encode(char32_t cp, char* out) noexcept`
- `TERMCHART_API void append(std::string& out, char32_t cp)`
- `TERMCHART_API std::string to_utf8(char32_t cp)`
- `TERMCHART_API std::size_t codepoint_count(std::string_view text) noexcept`
- `TERMCHART_API std::size_t next_codepoint(std::string_view text, std::size_t pos) noexcept`
- `TERMCHART_API std::size_t prev_codepoint(std::string_view text, std::size_t pos) noexcept`
- `TERMCHART_API std::size_t prefix_bytes(std::string_view text, std::size_t max_cp) noexcept`
- `TERMCHART_API bool is_valid(std::string_view text) noexcept`
- `TERMCHART_API Result<std::string> sanitize(std::string_view text) noexcept`

### `util/wcwidth.hpp`

> wcwidth.hpp —— 显示宽度
>
> 宽度模型：**主码点决定宽度，组合记号 (side bearing) 宽 0**（详情见
> docs/design/utf8_handling.md）。因此宽度查询的输入可以是码点或
> GraphemeCluster，二者语义一致。emoji 宽度策略见 docs/design/emoji_width.md。

- `struct WidthOptions`

## color（L2）

### `color/colormap.hpp`

> colormap.hpp —— 连续色表：viridis / inferno / magma / plasma / turbo
>
> 为什么用**多项式拟合**而不是数据文件：
> * 避免把原始数据（CC0）打包进仓库，也避免需要在运行期加载 asset；
> * 拟合的最大误差约 2/255，终端着色场景不可分辨；
> * 于是 colormap 是纯函数，无状态、线程安全、无需初始化。
> 拟合系数来自公开的多项式拟合（Google, "Analytic Approximations for Colormaps"），
> 见 docs/reference/module_matrix.md 之外的说明；需要权威数据时用 utile/sample 表替换。

- `enum class ColormapKind : std::uint8_t`
- `TERMCHART_API Rgb sample(ColormapKind kind, double t) noexcept`
- `TERMCHART_API std::span<const Rgb> stops(ColormapKind kind, std::size_t count = 256)`
- `TERMCHART_API const char* colormap_name(ColormapKind kind) noexcept`

### `color/gradient.hpp`

> gradient.hpp —— 渐变生成
>
> 线性多段渐变：给色阶条、热度标尺、流式明暗用；真·连续色表走 colormap.hpp。
> 这里是无状态值类型：构造后只读，可被 style/theme 复用。

- `enum class GradientMode`
- `class Gradient`
- `TERMCHART_API Rgb mix(Rgb from, Rgb to, double t) noexcept`
- `TERMCHART_API Rgb mix(Rgb from, Rgb to, double t, GradientMode mode) noexcept`
- `TERMCHART_API Rgb contrasting_text_color(Rgb background) noexcept`

### `color/named_colors.hpp`

> named_colors.hpp —— CSS 颜色名查找表（header-only）
>
> 用途：让用户能写 "#2f6f4f" 之外的 "seagreen"，也让示例代码更可读。
> 表按名字升序存放，查询走二分——**因此顺序与内容是契约**：新增必须保持有序
> （重新生成见 tools/gen_colormap.py 的同名策略）。
>
> 当前为 **CSS Color 命名色全集 148 色**（含 gray/grey 两套拼法与 rebeccapurple，
> 即 CSS Color Module Level 4 的完整列表，不含 `transparent`/`currentcolor`
> 这两个关键字——它们不是颜色值，由 Color 侧单独处理）。
> 查不到的名字由 Color 侧回落到 "不是颜色名" 而非魔数。
>
> 契约由 `tests/unit/color/test_color.cpp` 守住：表必须严格升序、无重复、
> 数量等于 kNamedColorCount、抽查若干色值与 CSS 规范一致。

- `struct NamedColorEntry`

### `color/palette.hpp`

> palette.hpp —— 命名调色板
>
> 与 colormap 的区别：**离散**。系列图例、多条折线要的是"彼此可区分的一组色"，
> 而不是连续色带。因此 palette 是一份条目顺序重要的数组（第 i 个系列取第 i 色）。

- `enum class PaletteKind : std::uint8_t`
- `TERMCHART_API std::span<const Rgb> palette(PaletteKind kind) noexcept`
- `TERMCHART_API std::span<const Rgb> palette_by_name(std::string_view name) noexcept`
- `TERMCHART_API Rgb series_color(PaletteKind kind, std::size_t index) noexcept`
- `TERMCHART_API std::size_t palette_size(PaletteKind kind) noexcept`
- `TERMCHART_API const char* palette_name(PaletteKind kind) noexcept`

### `color/quantize.hpp`

> quantize.hpp —— 真彩 → 256 → 16 降级
>
> 颜色管线的一环（docs/design/color_pipeline.md）：
> 真彩 Rgb →（终端能力）→ Ansi256 / Ansi16 / None。
> 能力本身由 term/caps.hpp 给出，本文件只做"退化算法"，不知道终端是否存在。

- `TERMCHART_API std::uint8_t to_index_256(Rgb color) noexcept`
- `TERMCHART_API std::uint8_t to_index_16(Rgb color) noexcept`
- `TERMCHART_API Rgb from_index_256(std::uint8_t index) noexcept`
- `TERMCHART_API Rgb from_index_16(std::uint8_t index) noexcept`
- `TERMCHART_API Color degrade(Color color, ColorDepth depth) noexcept`
- `TERMCHART_API Style degrade(Style style, ColorDepth depth) noexcept`

### `color/resolve.hpp`

> resolve.hpp —— Color / Style → 真正的 RGB（GUI 与位图输出的分界点）
>
> 终端侧通常把 `Color` 原样交给 SGR 序列化，由终端去解释（16 色/256 色/真彩）；
> 但 GUI 和位图输出（PNG 截图、sixel 预览）必须拿到**具体像素色**。这个文件就是
> 那道转换，而且是唯一实现：
> * None  → 用调用方给的默认色（终端默认前景/背景），不是黑色；
> * Ansi16 / Indexed → 查表；
> * Rgb   → 先按 ColorDepth 量化再取色，保证"GUI 里看到的颜色"与"终端实际
> 显示的颜色"一致（深度不足时不假装能显示真彩）。

- `struct ResolveOptions`
- `struct ResolvedStyle`

### `color/rgba.hpp`

> rgba.hpp —— 带透明度的颜色参数包（header-only，属 cmake/header_only.txt）
>
> 分层：这是 L2 color 层的"管线中间态"，不是底层像素格式。core::Rgb 永远只有
> 3 字节，alpha 只活在这里与调用方手里；压平（blend）之后才落回 Rgb 上屏。
>
> 为什么 blend 在这里而不是 math：math 是 L1，不能 include L2 的 Rgba。把具体
> 业务类型当参数传给 math 就是分层违规，所以混合留在这层。

- `struct Rgba`

### `color/theme.hpp`

> @concept C-06
> theme.hpp —— 主题聚合 + 按名取用（header-only）
>
> Theme 把名字与 ThemePalette 绑在一起，theme_by_name() 提供按名取用的薄入口
> （dark/light/mono），语义色板常量来自 theme_dark/light/mono。无注册表、无全局
> 状态——要扩展主题就再加一张 constexpr 表并在这个 switch 里加一行。
>
> 与色板同处 color/（L2）：图表（chart=L12）也要按名取主题，住在 widget/（L18）
> 的话图表引用不到。

- `struct Theme`

### `color/theme_dark.hpp`

> theme_dark.hpp —— 深色主题：值语义色板常量表（header-only，不可变）
>
> 无全局状态、无注册表：要用就按值取用这张 constexpr 表。色值取向是
> 深底浅字的终端默认观感（背景接近纯黑、强调色取终端常见的蓝）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `color/theme_light.hpp`

> theme_light.hpp —— 浅色主题：值语义色板常量表（header-only，不可变）
>
> 与 theme_dark 同构，槽位一致；背景亮、文字暗。浅底下的"高亮底色"
> 用淡蓝而不是加深前景，保证与 background 的对比方向一致。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `color/theme_mono.hpp`

> theme_mono.hpp —— 单色主题：值语义色板常量表（header-only，不可变）
>
> 只用灰阶（r==g==b），给无真彩/无 16 色降级路径与黑白终端用。
> success/danger 与前景同白：亮度编码不了语义，语义差异由组件自己的
> 字符形态承担（如 checkbox 的 'x'/' '、按钮的按压反白）。图表侧的四个槽同理取灰阶。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `color/theme_palette.hpp`

> theme_palette.hpp —— 全局调色板（值语义，header-only，不可变）
>
> **为什么住在 color/（L2）而不是 widget/**：这份色板要同时驱动 **图表**
> （chart=L12）与 **控件**（widget=L18）。原先它住在 widget/（L18），而分层规则是
> "文件只能 include 层号 ≤ 自己模块的文件"——chart(12) 根本引用不到 widget(18) 的
> 东西，于是"全局主题"实际分裂成两套互不相通的配色：控件走 ThemePalette，图表走
> 另一套 DefaultColor。下沉到 color/(L2) 后两侧都能引用，**一份色板驱动全局**。
>
> 无全局状态、无注册表：色板本身是纯值聚合，用法按值取用（也可整体替换）。

- `struct ThemePalette`

## io（L2）

### `io/binary_reader.hpp`

> io/binary_reader.hpp —— 定长读取与字节序（L2，header-only）
>
> 给 parquet、自定义二进制源、PNG/MP4 这类「按字段解释字节」的场景用。
>
> 字节序：**不要手搓位运算**，也不要用 std::byteswap——那是 C++23 设施，本库定死
> C++20（这条比文档原文更正：`std::byteswap` 属于 C++23，C++20 用不了）。
> 这里的做法是按顺序取字节再移位组装，语义只有一处、不可能写反：
> Little: v |= byte[i] << (8*i)     Big: v = (v << 8) | byte[i]
> 浮点用「按位重解释」：先读整数，再 memcpy 到 float/double，不经过任何数值转换。
>
> 越界一律 ErrorCode::OutOfRange（调用方据此判断"文件被截断"），不做 clamp。

- `enum class Endian : unsigned char`
- `class BinaryReader`

### `io/buffer_pool.hpp`

> io/buffer_pool.hpp —— 线程本地块缓冲池（L2）
>
> 解决什么：分块读（文件兜底路径、stdin）每块都新建一个 64KB 缓冲，分配器压力不小；
> 池化后稳态下零分配。
>
> 作用域（**刻意收窄**）：
> * mmap 路径**不经本池**——映射区已经就绪，再借块就是多一次拷贝；
> * 只服务流式读取（stdin / 分块文件 / 未来网络流）。
>
> 线程模型：每线程一份池（function-local thread_local），无锁。Lease 持有块的所有权，
> 析构时**还回借出它的那个池**（池指针随 Lease 走），因此跨线程传 Lease 不会写错池。
>
> 为什么用 unique_ptr<块> 而不是池内索引：池的存储容器扩容会移动元素，索引一旦失效
> 就是悬垂；直接让 Lease 持有所有权，归还时判断空闲槽上限即可，无索引无移动问题。

- `class TERMCHART_API BufferPool`

### `io/char_predicate.hpp`

> io/char_predicate.hpp —— ASCII 字符判定（L2，header-only）
>
> 为什么不用 std::isdigit / std::isspace：
> * 它们受 locale 影响（"C" 之外的 locale 会把别的字符判成数字/空白）；
> * 它们要求参数是 unsigned char 或 EOF，传负值 char 是 UB；
> * 它们是函数调用（某些实现走 locale 表指针），无法被内联成 SIMD 比较。
> 这里全部是 constexpr 的纯范围比较，编译器可直接向量化，且与 locale 无关。
>
> 只覆盖 ASCII 0x00–0x7F：非 ASCII 字节在 UTF-8 里是多字节序列的一部分，
> 「是不是数字」这类判断必须先解码（util/utf8.hpp），不能按字节猜。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `io/diagnostic.hpp`

> io/diagnostic.hpp —— 解析诊断（header-only，L2）
>
> 从 dsl/parser_base.hpp 下沉而来：io 的 csv/json 解析需要同口径的诊断
> （ErrorCode + 行列 + 字节偏移），而 io=2 不能 include dsl=17（层号硬墙）。
> dsl/parser_base.hpp 现以 using 别名 re-export 本类型，既有调用点零改动。
> 设计口径（与 core/error.hpp 的错误策略一致）：
> * 解析不抛异常：错误记录进 ParseDiagnostic，由入口转成 Result 错误码；
> * 只保留第一个错误（后续错误往往是它引发的连锁噪声）。

- `struct ParseDiagnostic`

### `io/file_stream.hpp`

> io/file_stream.hpp —— 本地文件字节流（L2）
>
> 两条读取路径，**互斥**（这是本文件的核心决策）：
> 1. mmap 路径（默认优先）：整个文件映射进地址空间，read_chunk 直接把映射区的
> 一段视图交出去，whole() 给出全量 span。零拷贝、零额外缓冲、**不经 buffer_pool**。
> 2. 分块路径（兜底）：mmap 不可用（空文件、管道、/proc 类特殊文件、平台限制）时，
> 退回 64KB 缓冲反复 fread。Chunk 只在下次 read_chunk 前有效。
>
> 为什么不用 std::ifstream：GB 级 CSV 用 iostream 读要走 streambuf 的逐字符拷贝，
> 比 raw fread 慢一个量级；而且拿不到「整文件已就绪的连续地址」这件事，mmap 省掉的
> 正是那一次全量拷贝。
>
> 中文路径：Windows 侧用 CreateFileW（UTF-8 → UTF-16 在 cpp 内转换），POSIX 侧直接
> ::open。公开头里没有任何平台 #ifdef。

- `class TERMCHART_API FileStream`

### `io/line_reader.hpp`

> io/line_reader.hpp —— 分块按行读取（L2）
>
> 用途**收窄**（看 io/csv_lexer.hpp 的说明）：只服务无引号语义的纯行文本（日志、
> 纯文本行扫描、`.tsv` 这类没有"单元格内换行"的格式）。**严禁把它当成
> csv_lexer / json_lexer 的前置喂料器**——先按行切会把引号内的换行切成两段残缺数据。
>
> 行尾口径：`\n`、`\r\n` 与**单独的 `\r`**（旧 Mac）都切行，行内容不含行尾符。
> 单独的 `\r` 是真实数据里的常客：不认它，整段文件会被读成一行，或者行尾残留 `\r`
> 让后续的 stod/atof 直接失败（文档 7.3 的防雷点）。
>
> 不 OOM：任意长的单行走"compact + 缓冲翻倍"续读，最坏只增长到该行自身长度
> （行必须放得下，没有第二条路）。
>
> 生命周期：`next()` 交出的 string_view 指向内部缓冲（或 from_string 持有的串），
> 有效期到下一次 next()/close() 为止；要跨行保留请自行拷贝。
>
> 另：`io/csv_lexer.hpp` 的 `CsvLexer` 才是认引号的、可跨 Chunk 续接的路径。

- `class TERMCHART_API LineReader`

### `io/memory_stream.hpp`

> io/memory_stream.hpp —— 内存字节流（L2）
>
> 用途：内置数据、测试数据、已解码的 HTTP body。不涉及 I/O，read_chunk 只是把
> 视图切成若干块交给调用方，因此「跨块」行为可以用极小 chunk 精确测出来。
>
> 两种所有权：
> * MemoryStream(std::string_view) —— 不拥有，调用方保证 bytes 活到流析构；
> * MemoryStream(std::string)      —— 拥有（move 进来），视图指向自身缓冲，
> 因此本类 move 之后会重建视图，不会悬垂。

- `class TERMCHART_API MemoryStream`

### `io/stdin_stream.hpp`

> io/stdin_stream.hpp —— 标准输入字节流（L2）
>
> 场景：`cat data.csv | ./chart`、CI 里的 heredoc、宿主把数据从管道灌进来。
>
> 三个约定：
> * 不假设 stdin 可 seek，也不缓存整段：只按 chunk 反复 fread；
> * 不做「读一行」语义（那是 io/line_reader.hpp 的 LineReader 的活），本类只给字节块；
> * 构造时可以注入 FILE*，测试无需真重定向 stdin。

- `class TERMCHART_API StdinStream`

### `io/stream_base.hpp`

> io/stream_base.hpp —— 字节流契约（L2，header-only）
>
> 本层只做「字节 → 文本/token」，流抽象只有一件事：交出一块字节，交不交得出来用
> bool 表达。**Chunk 是字节块边界，不是行边界**：一行、一个字段、一个 JSON 字符串
> 都可能横跨两次 read_chunk，词法状态机必须能跨块续接（见 io/csv_lexer.hpp）。
>
> 生命周期（最容易踩的坑）：
> * Chunk 是 std::string_view，**不拥有内存**；它的有效期只到下一次 read_chunk /
> 析构为止。要跨块保留必须拷进自己的缓冲（词法器内部就是这么做的）。
> * 严禁让 Chunk 指向已被释放/被覆盖的临时缓冲——mmap 源能活到 close()，分块读
> 源不能。
>
> 错误模型：全库唯一 Result<T, ErrorCode>（core/expected.hpp）。本文件不引入第二
> 种错误类型；打开失败一律 Result，读过程中「没有更多字节」不是错误，返回 false。

- `enum class StreamKind : unsigned char`

### `io/text_decode.hpp`

> io/text_decode.hpp —— 字节 → 文本（L2）
>
> 只做一件事：判断这段字节是不是合法 UTF-8，并给出**可以直接读的文本视图**。
> 不做 Unicode 排版、不做归一化、不做 BOM 语义（BOM 由 csv/json 各自按需跳过）。
>
> 零拷贝口径（性能关键）：
> * 合法 UTF-8 → `DecodedText::text` 直接指向入参 bytes，**不拷进 std::string**；
> * 非法序列 → 按 U+FFFD 替换写进调用方给的 scratch，text 指向 scratch。
> 因此返回值里的 view 有效期 = min(bytes, scratch) 的有效期，调用方负责别提前释放。
>
> 严格模式（DecodeMode::Strict）遇到非法序列返回 ErrorCode::MalformedUtf8，
> 用于「必须干净」的输入（配置文件、DSL 源）；默认是 Replace，因为真实 CSV 里
> 乱码很常见，崩掉不如替换成 U+FFFD 并在诊断里说明。
> bytes 与 scratch 可以是同一个 std::string（内部会检测别名并先复制，绝不返回悬垂视图）。
>
> 实现复用 util/utf8.hpp 的解码器：UTF-8 的边界规则（超长编码、代理区、截断）
> 只允许有一份实现，本文件不重复实现解码。

- `enum class DecodeMode : unsigned char`
- `struct DecodedText`

### `io/xml.hpp`

> io/xml.hpp —— 最小 XML 只读解析器（L2，供全库复用）
>
> 面向 plist / SVG / DOCX / XHTML 这类"读 XML 文档结构"的通用需求，提供
> 与载体无关的只读 DOM：元素名、属性、子元素与文本。字体层（UFO 的 glif /
> plist、SVG 表字形）、文档层、数据摄取层都复用这一份，不在各模块里另造。
>
> 覆盖范围（够用即可，不做完整 XML 规范）：
> * 元素、自闭合元素、属性（单/双引号）、文本、注释、处理指令（<?xml?>）；
> * DOCTYPE 声明（含内部子集 [...]，整体跳过，不做 DTD 校验）；
> * CDATA 段（内容原样并入 text）与实体（&amp; &lt; &gt; &quot; &apos;、
> &#x..; / &#..; 数字字符引用）；
> * 输入可带 UTF-8 BOM；输出属性/文本已解码实体，按 UTF-8 存放。
> 明确不做：命名空间解析、DTD/外部实体（安全考虑一律不展开）、混合内容
> 顺序保真（元素间文本按出现顺序拼接进 text）、XPath。格式错误返回
> ErrorCode::ParseError，任何情况下不抛异常、不越界读。

- `struct XmlNode`

## ingest（L3）

### `ingest/adapters/adapter_base.hpp`

> ingest/adapters/adapter_base.hpp —— 适配器通用约定（L3，纯头）
>
> 防雷（文档 4.3）：**没有 virtual class IAdapter**。适配器是函数模板或满足 concept
> 的具体类，虚表开销在这里没有收益，数据流是静态分发的。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `ingest/adapters/csv_adapter.hpp`

> ingest/adapters/csv_adapter.hpp —— CSV 摄取适配器（L3）
>
> 防雷（文档 4.3）：只把 token 收成**原始单元格字符串**，类型推断交给 type_infer。
> 复用已迁入的 ingest/parsers/csv_lexer.hpp（quote/换行/跨块状态都在那里）。

- `struct CsvAdapterOptions`
- `class CsvRowCollector`

### `ingest/adapters/excel_adapter.hpp`

> ingest/adapters/excel_adapter.hpp —— Excel 表格扩展点（L3，纯头）
>
> 显式 Unsupported：xls/xlsx 解码是可选外部依赖；CSV/JSON 已覆盖纯文本表格。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `ingest/adapters/json_adapter.hpp`

> ingest/adapters/json_adapter.hpp —— JSON → RawTable（L3）
>
> 防雷（文档 4.3）：**缺字段必须补齐**。先收集所有对象的键（插入序）得到列集合，
> 再逐行 append：某行缺 key 就 push nullopt。每列长度恒等于 rows()，下游不会越界。
> 复用已迁入的 ingest/parsers/json.hpp，不重复实现 JSON 解析。

- `struct JsonAdapterOptions`

### `ingest/adapters/parquet_adapter.hpp`

> ingest/adapters/parquet_adapter.hpp —— Parquet 扩展点（L3，纯头）
>
> 显式 Unsupported：不引第三方依赖，不静默降级。接入真实 Parquet reader 时只需替换
> 本函数实现，调用方与 RawTable 契约不变。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `ingest/adapters/sql_adapter.hpp`

> ingest/adapters/sql_adapter.hpp —— SQL 结果集扩展点（L3，纯头）
>
> 显式 Unsupported：SQL 客户端是可选外部依赖，接入时只需替换本函数实现。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `ingest/adapters/stream_adapter.hpp`

> ingest/adapters/stream_adapter.hpp —— 流式结构化源的分块迭代（L3，纯头）
>
> 防雷（文档 4.3）：无限流**绝不整流入一个 RawTable**。CsvWindowReader::next()
> 每次最多产出 window_rows 行；调用方用完即弃，内存恒定。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `ingest/ingest.hpp`

> ingest/ingest.hpp —— L02_ingest 总对外入口（纯头伞形头）
>
> 使用者只需要 include 这一个头。链路：
> L01_io 字节流 → ingest/parsers（已从 io 迁入）→ adapters → type_infer → RawTable
> → L04_data::frame（下游桥接）→ math
>
> 【架构防雷】本层绝不 include L04_data / L03_math / L03_scale；RawTable 本身
> 只用标准库，可单独拎到别的 C++ 项目。错误码来自 core（ErrorCode），不是业务绑定。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `ingest/model/raw_column.hpp`

> ingest/model/raw_column.hpp —— 通用原始列（L3）
>
> 防雷（文档 5.1）：**绝不存 string_view**。io 的 Chunk 只在下次 read_chunk 前有效，
> ingest 是接收终端，必须强持有内存。
>
> 存储布局（2026-12-07 审查后改为 arena）：
> append 阶段：一块连续字符 arena + 每格一条 Entry{offset,length,valid}。
> 2000 万格 → 2000 万条 12 字节索引 + 一块连续字节，零小字符串分配；
> 读取 = arena.data() + offset，一次指针偏移，缓存友好。
> 物化阶段：按 dtype 转成 typed vector 并**释放 arena**，避免两份真相。
> arena 偏移是 uint32_t，单列超过 4GB 显式报错，绝不静默截断。
>
> 依赖：C++ 标准库 + core/expected（项目统一错误码）。不依赖 data/math，可独立复用。

- `enum class RawDtype : std::uint8_t`
- `class RawColumn`

### `ingest/model/raw_table.hpp`

> ingest/model/raw_table.hpp —— ingest 对外唯一标准输出（L3）
>
> 防雷（2026-12-07 审查后收紧）：
> * 按行 append、内部转置到列；不变量 rows == columns_[0].size() 是**唯一真相**，
> rows_ 缓存成员已删除，外部也拿不到可破坏不变量的 vector<RawColumn>&。
> * 写操作必须过校验：set_columns / append_row / append_null_row 返回 AppendResult，
> 失败时带"期望 N、收到 M"；edit_column 是受控单列写入，强制长度不变。
> * 只有 span 版 append_row：删掉 initializer_list<string_view> 重载，
> 堵住 `append_row({x, std::to_string(n)})` 这类临时对象转 view 的悬垂入口。
> * 列名走 unordered_map O(1)；"找不到"统一用 std::optional<size_t>。

- `enum class AppendError : std::uint8_t`
- `struct AppendIssue`
- `class RawTable`

### `ingest/parsers/csv.hpp`

> ingest/parsers/csv.hpp —— CSV 数值入口（零拷贝切分，L3）
> 从 L01_io 迁入：IO 层只负责字节读写，解析语义归 ingest。
>
> 与 dsl/csv_sniff 的分工（**刻意两份，不是遗漏**）：
> * 本文件：数值数据进图表的快路径——string_view 切分 + from_chars 直转
> double，列主序 vector<vector<double>>，空字段/NA 落 NaN；
> * dsl/csv_sniff：方言分析与表格文档（列类型推断 → document::TableModel），
> 它依赖 document（L8），而 io=2 不能 include L8，**结构上无法下沉合并**；
> 未来若合并，需先把它的 TableModel 组装层拆到 L8+，记入 backlog。
>
> 支持范围（明确列出，避免"以为支持"）：
> ✅ 单字符 delimiter，0 = 自动嗅探（, ; \t | 中引号外出现最多者）；
> ✅ 表头可选；UTF-8 BOM 跳过；注释行（comment 前缀，允许前导空白）；
> ✅ 引号字段 "..."：内含分隔符与换行；"" 表示一个字面引号；
> 无转义的字段走零拷贝 view 快路径，含 "" 的字段退化为一次分配；
> ✅ 行尾 LF / CRLF / CR；
> ✅ 缺值口径：空字段与 "NaN"/"nan"/"NA"（大小写不敏感）→ quiet NaN。
> ⛔ 非数字字段（如文本列）→ ParseError（带行列诊断）：这是数值入口，
> 要容忍文本请走 dsl/csv_sniff 的 TableModel；
> ⛔ 数字前导 + 号（from_chars 口径，与 io/json 一致）；
> ⛔ 反斜杠转义、多字符分隔符、`sep=` 指令。

- `struct CsvOptions`
- `struct CsvTable`

### `ingest/parsers/csv_lexer.hpp`

> ingest/parsers/csv_lexer.hpp —— 增量 CSV 词法器（L3）
> 从 L01_io 迁入：IO 层只负责字节读写，词法/解析语义归 ingest。
>
> 与 io/csv.hpp 的分工：
> * csv.hpp       整段已在内存里 → 数值表（列主序 vector<vector<double>>）；
> * csv_lexer.hpp 按 Chunk 增量喂字节 → 字段流（行/列/原文），不认识数字、不认识表头。
> 两条路径共用 RFC 4180 的语义，但**不共用实现**：一个要零拷贝切数字，一个要跨块
> 保状态，硬合并会让两边都变慢。
>
> 为什么必须增量：CSV 允许引号内换行（"张三\n男"）。先按 \n 切行会把一个单元格切成
> 两条残缺数据，后续列偏移全错。所以换行归属词法状态机，**line_reader 不得作为本类
> 的前置喂料器**（见 io/line_reader.hpp 的用途说明）。
>
> 跨块保留（三样东西，缺一不可）：
> 1. 引号开合状态；
> 2. 未完成 token 的暂存（pending_）；
> 3. 上一块末尾的 '\r'（等下一块首字节判断是 \r\n 还是单独的 \r）。
>
> 零拷贝口径：无引号字段且完整落在当前 Chunk 内 → 回调收到指向 Chunk 的 view；
> 引号字段（因为 "" 转义使切片不连续）与跨块字段 → 指向内部缓冲。两者都只在
> **回调期间有效**，要留存必须自己拷贝。
>
> 错误：未闭合引号、单字段超过 max_field_bytes → ErrorCode::ParseError / OutOfRange。

- `struct CsvLexerOptions`
- `struct CsvField`
- `class TERMCHART_API CsvLexer`

### `ingest/parsers/json.hpp`

> ingest/parsers/json.hpp —— JSON 解析（L3）
> 从 L01_io 迁入：IO 层只负责字节读写，解析语义归 ingest。
>
> 解析核心与方言无关，dsl 及其余上层模块直接复用本文件（"数据入口归 io"）。
>
> 支持范围（**明确列出，避免"以为支持"**）：
> ✅ 完整 JSON 值：null / true / false / 数字 / 字符串 / 数组 / 对象，任意嵌套；
> ✅ 数字：负号、小数、科学计数法（1e5、-2.5E-3）；按 double 存储（大整数
> 会丢精度，如实记录而非假装精确）；
> ✅ 字符串转义：\" \\ \/ \b \f \n \r \t \uXXXX（含代理对 → UTF-8）；
> ✅ 对象保持**插入序**（vector<pair> 而非 map），重复键后者覆盖前者；
> ✅ 嵌套深度上限（默认 64）与输入长度上限（默认 16MB），超限返回错误而非
> 栈爆/内存爆；
> ✅ 诊断：首个错误带行列与字节偏移（与 io/csv 同口径）。
> ⛔ 不支持：注释、尾逗号、单引号字符串、NaN/Infinity、数字前导 + 号、
> 控制字符未转义直出（按 JSON 规范拒绝）。
>
> 错误：解析失败返回 ErrorCode::ParseError / OutOfRange / InvalidArgument，
> 可选地把**首个**诊断写到 out_diagnostic。

- `class JsonValue`
- `struct JsonOptions`

### `ingest/parsers/json_lexer.hpp`

> ingest/parsers/json_lexer.hpp —— JSON token 分词器（L3）
> 从 L01_io 迁入：IO 层只负责字节读写，词法/解析语义归 ingest。
>
> 只分词，不建树：结构（对象/数组的装配）由上层适配器负责。与 io/json.hpp 的关系是
> 「同一份语法、两个消费粒度」——json.hpp 直接交付 JsonValue，本文件交付 token 流，
> 供需要自定义装配（列式、流式、只取部分字段）的调用方使用。
>
> 明确不支持（避免"以为支持"）：
> ⛔ 跨 Chunk 续接：本类要求整段 source 在构造时给全。JSON 的字符串转义与数字
> 前缀判定跨块代价高，而 JSON 文档普遍小于 CSV，先做拉取式。
> ⛔ 注释、尾逗号、单引号字符串、NaN/Infinity。
>
> 深度：'[' / '{' 计一层，超过 max_depth 直接返回 OutOfRange（防 [[[[[... 打爆调用栈，
> 本类不递归、无栈，但下游装配器可能递归，限额必须在这里就守住）。

- `enum class JsonTokenType : unsigned char`
- `struct JsonToken`
- `struct JsonLexerOptions`
- `class TERMCHART_API JsonLexer`

### `ingest/pipeline/pipeline.hpp`

> ingest/pipeline/pipeline.hpp —— 摄取流水线（L3）
>
> 防雷（文档 4.6）：Fluent API + **每步短路**：任一步失败立刻 return error，
> 绝不带着半成品往下走。串联已迁入的 parsers → adapters → type_infer → schema。

- `class Pipeline`

### `ingest/schema/schema_builder.hpp`

> ingest/schema/schema_builder.hpp —— Fluent schema 构造（L3，纯头）

- `class SchemaBuilder`

### `ingest/schema/schema_spec.hpp`

> ingest/schema/schema_spec.hpp —— Schema 描述（L3，纯头）

- `enum class SchemaPolicy : std::uint8_t`
- `struct ColumnSpec`
- `struct SchemaSpec`
- `struct SchemaViolation`
- `struct SchemaReport`

### `ingest/schema/schema_validate.hpp`

> ingest/schema/schema_validate.hpp —— schema 校验（L3）
>
> 防雷（文档 4.5）：**validate 只做逻辑判断，绝不修改 RawTable**。宽松模式要置缺失
> 时显式调用 coerce_violations()，避免"校验函数顺手改数据"的隐式副作用。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `ingest/type_infer/datetime_parser.hpp`

> ingest/type_infer/datetime_parser.hpp —— 时间文本 → UTC 毫秒（L3）
>
> 防雷（文档 4.4 / 5.3）：不绑第三方日期库；**无时区一律按 UTC**（不猜本地时区），
> 带偏移则换算成 UTC。这样跨时区画图不会出现"早 8 小时 / 晚 8 小时"错位。
>
> 支持：YYYY-MM-DD / YYYY/MM/DD（可跟 T 或空格 + HH:MM[:SS[.mmm]]），
> Z / +HH:MM / -HH:MM 偏移，10 位 epoch 秒 / 13 位 epoch 毫秒。
> 不支持：月份名称、闰秒、本地时区名（Explicit Unsupported，不猜）。

- `struct ParsedDateTime`

### `ingest/type_infer/dtype_infer.hpp`

> ingest/type_infer/dtype_infer.hpp —— 列类型推断（L3）
>
> 防雷（文档 4.4 / 5.2）：禁正则，**状态机逐字符扫描**；只抽样前 N 行（默认 1000），
> 一旦定型，整列按同一类型解析，解析失败按策略置缺失或报错。

- `struct InferOptions`

### `ingest/type_infer/missing_detect.hpp`

> ingest/type_infer/missing_detect.hpp —— 缺失值识别（L3）
>
> 防雷（文档 4.4）：内置标记（"" / NA / NaN / NULL / null / nil / N/A / - ...）
> 预先 FNV-1a 散列成常量集合，匹配时先 O(1) 查 hash，再比长度/字符串防碰撞。
> 自定义标记数量通常很小，线性扫描即可，但同样先比 hash。

- `struct MissingOptions`

### `ingest/utils/ingest_print.hpp`

> ingest/utils/ingest_print.hpp —— RawTable 调试打印（L3）

- `TERMCHART_API void print_raw_table(const RawTable& table, std::ostream& output, std::size_t sample_rows = 5)`

### `ingest/utils/str_helpers.hpp`

> ingest/utils/str_helpers.hpp —— ingest 内部字符串辅助（L3，纯头，不对外暴露）
>
> 缺失值匹配用的 FNV-1a 64 位 hash 在这里：missing_detect 用它把内置标记预散列成
> 常量集合，匹配时 O(1)，不拿源字符串逐个 ==（文档 4.4 防雷）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `ingest/utils/string_trim.hpp`

> ingest/utils/string_trim.hpp —— 零拷贝 trim（L3，纯头）
>
> 防雷（文档 4.7）：只挪首尾指针，绝不 new std::string。千万行 CSV 里，
> 一次 trim 一次拷贝 = 千万次分配，这是硬性能门槛。

- （无命名空间级声明，或为纯宏 / 伞形头）

## scale（L3）

### `scale/auto_domain.hpp`

> auto_domain.hpp —— 由数据范围反推「好看」的值域
>
> 图表不该把轴正好卡在 min/max 上（看着压抑且易出界）。这里按 5% 留白后，
> 把两端对齐到 nice 步长；可选 include_zero 让坐标轴穿过原点（财务/差值图常用）。

- `struct Domain`
- `TERMCHART_API Domain nice_domain(double data_min, double data_max, bool include_zero = false) noexcept`

### `scale/band.hpp`

> band.hpp —— 带状比例尺（每个类别占一条等宽带，forward 返回带中心）
>
> 与 CategoryScale 把类别压成"网格点"不同，BandScale 把 [range_min, range_max]
> 均分成 n 条等宽带，第 i 个类别落在第 i 条带的中心。柱状/条形图让柱体落在带
> 内、两侧留 padding 时观感最自然。band_width() 暴露单带宽度供绘制。

- `class BandScale final : public Scale`

### `scale/category.hpp`

> category.hpp —— 类别比例尺（离散类别等距排布）
>
> 把 0..n-1 的类别索引线性映射到 [range_min, range_max]：第 i 个类别落在
> 等距网格点上。柱形/条形/分类型坐标轴常用。forward(类别索引) 取对应网格点，
> inverse(像素) 反算最近类别索引（用于命中判定）。

- `class CategoryScale final : public Scale`

### `scale/linear.hpp`

> linear.hpp —— 线性比例尺（最常用，也是其他比例尺的退化形态）
>
> 默认构造即「单位映射」domain [0,1] → range [0,1]，方便在未知数据范围时
> 先占位、后 set_domain。clamp 默认开启：绘图 API 的越界输入极其常见，
> 默认密封比默认崩溃友好。

- `class LinearScale final : public Scale`

### `scale/log.hpp`

> log.hpp —— 对数比例尺
>
> 域必须为正（或同时为负，这里只支持正域——负域先取绝对值再映射，调用方处理）。
> 零与负数在 forward 里返回 NaN：对数域里它们没有位置，UI 应在此之前过滤或
> 切到线性子段，而不是让整张图消失。

- `class LogScale final : public Scale`

### `scale/nice.hpp`

> nice.hpp —— nice number 算法（刻度与值域对齐的核心）
>
> 「好看的数」= 1 / 2 / 5 × 10^k。它让轴标签对人类可读，而不是 0.317、3.142…
> 这是 Heckbert「Graphics Gems」经典算法的最小可用版，被 ticks/auto_domain 复用。

- `TERMCHART_API double nice_number(double x, bool round = false) noexcept`
- `TERMCHART_API double nice_step(double span, int target_ticks) noexcept`

### `scale/registry.hpp`

> registry.hpp —— 比例尺注册表（与 chart/raster 同一套契约）
>
> instance() 用 function-local static：**构造前注册、构造后只读**（调用方在自身构造
> 时对注册表做浅拷贝快照并冻结，运行期注册属 UB——见 docs/design/registry.md）。
> 内置 `linear` / `log` 直接在 create() 里给出；自定义比例尺用 register_scale()
> 登记，重名以最后一次为准（便于测试里临时替换）。

- `class ScaleRegistry`

### `scale/scale.hpp`

> scale.hpp —— 数据坐标 ↔ 显示坐标的抽象（比例尺基类）
>
> 终端图表和 GUI 控件都要把「数据域」映射到「像素/归一域」。把这件事抽成
> 一个多态基类，是为了让 chart / graph / canvas 在**不知道具体映射**的情况下
> 工作：换线性为对数、换连续为分类，调用方代码一行不动。
>
> 不变量（所有派生类必须遵守）：
> * forward(data) 单调；inverse(forward(x)) ≈ x（在 valid 域内）；
> * 越界输入走 NaN 或夹紧，绝不未定义行为（数据来自用户 CSV，含 NaN）。

- `class Scale`

### `scale/symlog.hpp`

> symlog.hpp —— 对称对数比例尺（SymLog）
>
> 普通对数轴无法表达负数与零（它们在 log 域没有位置，只能丢弃整段数据）。
> SymLog 在零附近保留一段「线性区」（阈值 C = linthresh），线性区之外再走对数，
> 因此能在同一张轴上同时容纳大跨度的正负数据，且平滑穿过 0。变换：
>
> T(x) = sign(x) * log10(1 + |x| / C)
>
> 当 C → 0 时退化为纯对数；当 C → ∞ 时退化为纯线性。C 越大，零附近线性区越宽。

- `class SymLogScale final : public Scale`

### `scale/ticks.hpp`

> ticks.hpp —— 刻度生成
>
> 两种入口：
> * nice_ticks：纯数据轴，无需比例尺，直接给 [dmin,dmax] 上的 nice 刻度；
> * ticks_for：已有 Scale（线性/对数都行），在其 range 上均匀取点，但刻度
> 值对应 nice 的数据坐标——所以对数轴上刻度是 1/10/100 而非等距空格。

- `TERMCHART_API std::vector<double> nice_ticks(double domain_min, double domain_max, int target = 5) noexcept`
- `TERMCHART_API std::vector<double> ticks_for(const Scale& scale, int target = 5) noexcept`
- `TERMCHART_API std::vector<double> symlog_ticks(const SymLogScale& scale, int target = 5) noexcept`

### `scale/time.hpp`

> time.hpp —— 时间比例尺（时间戳数值线性映射，语义化时间轴）
>
> 把时间（以数值表示的时间戳，例如 Unix 秒/毫秒；单位由调用方统一）线性映射到
> 显示域。calendar-aware 的刻度（年/月/日/时）由 ticks 模块按数据范围选取，
> 本类只负责坐标变换。与 LinearScale 同构，单列一类以明确"这是时间轴"语义，
> 便于图表层识别并切换到时间刻度策略。

- `class TimeScale final : public Scale`

## data（L4）

### `data/conversion/astype.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/conversion/conversion.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/conversion/mask_convert.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/core/array_iterator.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/core/data_array.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/core/dtype.hpp`

- `enum class ScalarCode : std::uint8_t`
- `struct Wrap`
- `struct Promote`
- `struct Checked`
- `enum class Convert : std::uint8_t`
- `enum class Classify : std::uint8_t`

### `data/core/mask.hpp`

- `class TERMCHART_API Bitset`

### `data/core/shape_stride.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/core/storage.hpp`

- `class TERMCHART_API Buffer`

### `data/creation/constants.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/creation/create.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/creation/from_buffer.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/creation/meshgrid.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/creation/sequences.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/frame/column_profile.hpp`

> data/column_profile.hpp —— 列级画像：AutoViz 阶段二"特征探测"的底座（L4）
>
> 定位（对应 AutoViz 规格书阶段二）：
> 在 DataFrame 之上做**极其克制**的单遍探测——类型判定抽样、基数熔断、
> 空值率分桶。这里只回答"这列像什么、能干什么用"，不做任何绘图决策；
> 路由与否决在 autoviz 模块（L21）。
>
> 与 dsl/csv_sniff.hpp 的 ColumnProfile 分工（刻意两份）：
> * dsl::ColumnProfile：服务文档表格渲染，只要 filled/empty 计数；
> * 本文件：服务 AutoViz，要 distinct/基数分档/空值率/极值/单调性。
> 合并会让文档渲染背上统计成本，反过来会让 AutoViz 缺关键词，故并存。
>
> 性能口径：profile_columns 对整表是 O(列数 × 行数) 的单遍（每个 Cell 只
> 碰一次），distinct 探测带熔断（超过 distinct_cap 立即停），类型判定只抽样
> 前 sample_rows 行。不在此处计算方差/相关系数——那些按需、在聚合管线的
> 目的地才算，防止"解析阶段算尽统计量"的性能灾难。

- `enum class ColumnKind : std::uint8_t`
- `enum class CardinalityTier : std::uint8_t`
- `struct CardinalityPolicy`
- `struct ColumnProfile`
- `struct ProfileOptions`
- `struct BucketNullRate`
- `struct CivilParts`

### `data/frame/dataframe.hpp`

- `enum class CellType : std::uint8_t`
- `enum class CellFlag : std::uint8_t`
- `struct Cell`
- `struct DataFrame`
- `struct DataFrameOptions`

### `data/frame/dataframe_ingest.hpp`

> dataframe_ingest.hpp —— ingest（L02）与 data（L04）之间的唯一桥
>
> 链路：字节流 → ingest 的 lexer/adapter/type_infer → RawTable（字符串列 + 粗粒度
> dtype）→ **本文件** → DataFrame（Cell 列 + 数值/单位/脏值标记）。
>
> 为什么桥在 data 侧：ingest 不许反向依赖 data（L02 < L04，禁止边），所以转换函数
> 只能长在这里。CSV 与 JSON 两条摄入路径都应该落到这里，否则"类型推断规则"会各写
> 一套（dataframe.cpp 的 make_cell 已经和 JSON 轨用了同一份 flag 映射，本文件把它
> 变成公开可复用的那一个入口）。
>
> 与 dataframe.hpp 的 parse_dataframe 的分工：
> * parse_dataframe：**无依赖的宽容读取器**，自带 CSV 切分，任何脏输入都出表；
> * read_csv（本文件）：走 ingest 的正式 lexer（引号/跨块/大字段上限），失败时报错。
> 两者产出的 Cell 语义一致（都经 cell_from_text）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/frame/dataframe_json.hpp`

> data/dataframe_json.hpp —— JSON/JSONL → DataFrame（保 Key 入口，L4）
>
> 对应 AutoViz 规格书阶段一"双轨制解析"的 JSON 轨：
> * **绝对保留原始 Key**：列序 = 首个对象的键插入序（io/json 的对象保序），
> 其后对象的新键按出现顺序追加（并集），绝不重命名、绝不按字母序重排；
> * 嵌套对象/数组展平为**点路径**（loc.lat、tags.0）——键名不丢失，只是
> 换了一种可列名化的写法；
> * 缺失键 → Empty 单元格（不编造、不错位、不用上一行的值填充）；
> * 单行解析失败默认跳过并计数（脏数据流不该因一行畸形全表报废），
> 显式要 fail-loud 的调用方把 skip_invalid_lines 置 false。
> * 本阶段**不计算任何统计量**——输出的 DataFrame 只是轻底座，画像/路由
> 是 column_profile 与 autoviz 的事。
>
> 为什么住在 data（L4）而不是 io（L2）：产物是 DataFrame（L4 类型），io 不
> 许依赖上层；io/json 只提供 DOM 与 keys()，装配在这里做。

- `struct JsonFrameOptions`
- `struct JsonFrameResult`

### `data/indexing/indexing.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/indexing/slice_spec.hpp`

- `struct SliceSpec`
- `struct NormalizedSlice`

### `data/indexing/take_put.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/ops/accumulate.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/ops/binary.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/ops/clip.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/ops/compare.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/ops/logic.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/ops/nan_ops.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/ops/outer.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/ops/reduce.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/ops/unary.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/ops/where.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/parse/scalar_parse.hpp`

- `enum class ScalarStatus : std::uint8_t`
- `enum class ScalarFlag : std::uint8_t`
- `struct ParsedScalar`

### `data/reshape/expand_squeeze.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/reshape/ravel_flatten.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/reshape/reshape.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/reshape/transpose.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/series/aggregate.hpp`

> util/data/aggregate.hpp —— 聚合（group by + reducer）
>
> 设计目标：pandas DataFrame.groupby().agg() 的"够用版"，零依赖。
> 数据模型：`DataView` 是对外部 std::vector<double> 的非持有视图（指针+长度），
> 调用方负责生命周期；多列对齐靠 `Columns` —— 一组同长度 DataView，
> "分组键"由第一列决定（或显式指定 key column）。
>
> 用途：等宽直方图、按类目求和、按时间桶聚合、箱线图四分位数（min/25/50/75/max）。
>
> 约束：单线程；不抛异常；空输入返回空结果。

- `struct DataView`
- `enum class Reducer : std::uint8_t`
- `struct Group`
- `struct MultiReduceResult`
- `struct HistogramBin`
- `struct Quartiles`

### `data/series/fill_missing.hpp`

- `enum class FillStrategy : std::uint8_t`

### `data/series/ohlc.hpp`

> data/ohlc.hpp —— 时间轴重采样 → K 线 OHLC（L4）
>
> 按等宽时间桶把 (timestamp, value) 序列聚合成 K 线四价：open/high/low/close。
> 与 resample.hpp 的分工：那边按**值域**分桶（直方图式），这边按**时间轴**
> 分桶（金融序列式）——K 线图（chart/cartesian/candlestick）的数据入口。
>
> 约定：
> * timestamps 必须**非降序**（时间序列常态；io/csv 读入天然有序。
> 乱序输入行为未定义——调用方需先自行排序）；
> * 桶边界**锚定在每个桶的首个样本**（不规则采样下的合理口径，且单遍 O(N)）；
> * 空桶不产生 bar（顺序合并不感知未来样本，无法回填空桶）；
> * NaN 值的样本跳过（不参与任何价格）；
> * bucket_seconds ≤ 0 = 单桶（全量一根，用于"整段统计"）。
> * 单位为秒（Unix 时间戳口径）；调用方持有分钟/小时刻度自行换算。

- `struct OhlcBar`
- `struct OhlcOptions`

### `data/series/resample.hpp`

> util/data/resample.hpp —— 重采样（按规则桶聚合）
>
> 用途：把不规则间隔的时间序列按"每 N 个一桶"或"按显式桶边界"降采样，
> 输出每桶的聚合值（mean / sum / min / max / first / last）。
>
> 与 `aggregate::histogram` 的差异：resample 不要求等宽，
> 桶边界由 `BinEdges` 显式给出（等宽也只是其中一种生成方式）。

- `struct ResampleBin`

### `data/series/rolling.hpp`

> data/rolling.hpp —— 滚动窗口聚合
>
> 滚动统计（pandas Series.rolling(window).mean() 的最小集）。
> 中心约定：
> * 窗口长度 = window，**右对齐**：第 i 个输出由 [i-window+1, i] 决定；
> 前 i < window-1 个输出按 partial = true 处理（NaN 或 min_periods 触发）。
> * min_periods：窗口内最少非缺失值，少于则输出 NaN。
> * 支持：mean / sum / stddev / min / max / median。
> * 不抛异常；空 vector 返回空 vector。
>
> 另提供 EMA（指数移动平均）：O(N) 单遍递推，alpha = 2/(window+1)。
>
> 2026-10-22 重写后，rolling() 全体统计量均为 **O(N)** 滑动窗口（不再每步重算整个窗口）：
> * Mean / Sum  ：滑动和（SlidingSum，add/remove 各 O(1)）
> * Stddev      ：Welford 加/减（数值稳定，O(N)）
> * Min / Max   ：单调双端队列（O(N)）
> * Median      ：有序双 multiset（O(N log W)）
> 此前"纯 SMA 的 O(N) 滑动求和作为已知优化点"的 backlog 描述已过时——本文件现已是 O(N) 家族，
> 旧注释保留仅作历史对照。

- `enum class RollingStat : std::uint8_t`
- `struct RollingOptions`

### `data/sort_search/search.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/sort_search/sort.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/sort_search/unique.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/transform/fillna.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/transform/normalize.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/transform/pad.hpp`

- `enum class PadMode : unsigned char`

### `data/transform/roll.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/transform/rolling.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/transform/sampling.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `data/utils/data_algo_aux.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

## scene（L4）

### `scene/bounds.hpp`

> bounds.hpp —— Scene 的几何包围盒
>
> 为什么需要它：GUI 侧的 `render/scene_renderer` 要先知道"这份 Scene 有多大"才能
> 决定画布/无效区；终端侧也可以用它预分配画布。放在 scene/（L2）而不是 canvas/，
> 因为消费 Scene 的**每个**前端都需要它——不只终端那一条路径。
>
> 计算口径（刻意保守，宁可略大也不要漏）：
> * 线段取两端点；
> * 圆弧取"圆心 ± 半径"的正方形（不做最小包围盒）；
> * 文本按**显示宽度** × 1 行估算（宽字符算 2 列）；
> * 图片取它的矩形；
> * **不计描边宽度**：线宽会让实际墨迹略微外扩，本函数只保证几何上包得住。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `scene/builder.hpp`

> builder.hpp —— 流式构建辅助
>
> 存在的唯一理由：让"往 Scene 里追加图元"这件事读起来像绘图代码。
> 它**不持有** Scene（只持有引用），也不缓存当前路径——路径状态属于消费者。

- `class SceneBuilder`

### `scene/command.hpp`

> @concept C-07
> command.hpp —— Scene 的指令集（header-only）
>
> Scene 是**通用 2D 矢量 IR**：收纳 SVG / LaTeX-TikZ / canvas / PDF / GUI
> 都能消费的图元与状态指令（含路径、变换、裁剪、渐变、透明度、虚线、
> 线宽/线帽、混合模式）。把"状态机"放进 IR，可避免在各后端重复实现。
>
> 指令一律用聚合体 + std::variant：
> * variant 的 index() 就是指令类别，不需要额外的 kind 字段；
> * 聚合体天然可 constexpr 构造、可 operator==，于是 Scene 可整体比较。
>
> 扩编约定（2026-10-26）：
> * 新增指令一律**追加在 variant 末尾**；CommandKind 同步追加。kind_of()
> 是 index 直映射，插在中间会把 0..8 的数值顶翻（那套值要进快照/序列化）。
> * CommandVisitor / StatefulVisitor 对新指令提供**默认空 visit**，旧后端
> 无需改动即可编译；要真实渲染的后端自行 override 对应 hook。
>
> 本文件是 header-only（见 cmake/header_only.txt），不得有同名 src 实现。

- `struct MoveTo`
- `struct LineTo`
- `struct RectOp`
- `struct ArcOp`
- `struct FillOp`
- `struct StrokeOp`
- `struct TextOp`
- `struct ImageOp`
- `struct GroupOp`
- `struct CurveTo`
- `struct Transform`
- `struct PushTransformOp`
- `struct PopTransformOp`
- `struct ClipOp`
- `struct BeginPathOp`
- `struct ClosePathOp`
- `struct GradientStop`
- `struct LinearGradientOp`
- `struct RadialGradientOp`
- `struct GlobalAlphaOp`
- `struct DashOp`
- `enum class StrokeCap : std::uint8_t`
- `struct SetLineWidthOp`
- `struct SetStrokeCapOp`
- `enum class BlendMode : std::uint8_t`
- `struct BlendModeOp`
- `enum class CommandKind : std::uint8_t`

### `scene/scene.hpp`

> scene.hpp —— 绘制指令序列（矢量 IR）
>
> 三条渲染路径在它这里分岔：
> * 终端实时：Scene → canvas/scene_renderer → Canvas → to_buffer() → CellBuffer → renderer；
> * vector 导出：Scene → backend/vector/*（svg / latex-TikZ）；
> * Document：scene 被 document/block.hpp 的 Chart 块持有，走 structured 导出。
>
> 因此 Scene 只有两个承诺：**可顺序回放**与**可整体比较**（golden 与
> roundtrip 测试都依赖后者）。它不理解颜色、不做裁剪、不算布局。

- `class Scene`

### `scene/stateful_visitor.hpp`

> stateful_visitor.hpp —— 有状态 Scene 消费者基类
>
> 把"Fill/Stroke 是状态指令、路径需累积、Rect 有填充/描边分支"这套时序
> 收在一处。派生类只实现"往哪画"，不管"什么时候画"。
>
> 为什么需要它：canvas 的 ScenePainter 与 backend/vector 的 SVG 后端各自
> 写了一遍同一套状态机（MoveTo/LineTo 累积、遇到状态指令先按旧状态收口、
> Rect 按有无填充色分两支）。两处独立演化就会出现"同一份 Scene、两种画法"
> 的偏差；这里是那个偏差的唯一收敛点。
>
> 时序约定（与 svg_backend / scene_renderer 原行为一致）：
> * MoveTo     —— 更新 current_，不 flush（允许多子路径合成一条 <path>）；
> * LineTo     —— 首个 LineTo 触发 begin_path，其余 extend_path；
> * Fill/Stroke—— 先 end_path() 收口旧状态，再更新；重置 path_open_；
> * Rect/Arc/Text/Image —— 先 end_path() 收口，再 emit，并重置 path_open_；
> * run() 结束 —— 收尾一次。
>
> 两条容易写错的约束（写错就是静默错图，不是编译错误）：
> 1. end_path() 必须**无条件**调用，不能在基类里加 `if (path_open_)` 守卫：
> MoveTo 会把 path_open_ 置 false，但派生类累积的几何可能已经 dirty，
> 一守卫就漏掉这次收口。判空交给实现自己（d_.empty() / dirty 标志）。
> 2. end_path() 里读到的 fill_/stroke_ 是**旧值**——因为 FillOp/StrokeOp
> 的处理顺序是「先收口、后赋值」。这正是想要的：几何按它出现时的状态着色。

- `class StatefulVisitor : public CommandVisitor`

### `scene/visitor.hpp`

> visitor.hpp —— 指令访问者接口
>
> 为什么既给 std::visit 又给这套虚函数接口：
> * std::visit 适合"一次性、无状态"的消费（统计、序列化），零分配；
> * 虚函数访问者适合"有状态、可复用"的消费者（canvas 的光栅化器、
> SVG 后端），它们需要把状态挂在对象上而不是塞进 lambda 捕获。
>
> accept() 的实现放在 cpp：variant 的访问模板只实例化一次，不进头文件。

- `class CommandVisitor`
- `TERMCHART_API void accept(const Command& command, CommandVisitor& visitor)`
- `TERMCHART_API void accept_all(const Scene& scene, CommandVisitor& visitor)`

## media（L5）

### `media/encoder/gpa/bit_ops.hpp`

> bit_ops.hpp —— 无状态、零格式依赖的基础整数原语。
>
> 只接受基础整数类型，返回基础整数类型；不持有 Context / State / CDF，
> 不接收 AV1Block / HEVCBlock 之类的编码器专属结构。AV1 与 HEVC 的像素限幅
> 语义在此统一为同一份实现，语法层仍各自保留调用点，避免改动码流基线。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `media/encoder/gpa/metrics.hpp`

> metrics.hpp —— 无状态失真度量原语（累加器类型由调用方决定）。
>
> AV1 与 HEVC 的内核循环在此统一，精度/溢出口径仍由调用方选 AccumType：
> AV1 走 uint64_t，HEVC 的 4K 块走 long long。侧 stride 必须可分别指定——
> 源图与重建缓冲的行距本来就不同，单 stride 模板套不进真实调用点。
> 语义只含 diff 与累加，不夹带任何 band / RD 统计。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `media/encoder/i_encoder.hpp`

> i_encoder.hpp —— 编码器统一接口：只负责「裸帧 → 码流」，不碰容器封装。
>
> 与 docs/design/registry.md 的统一模式一致：Creator + function-local static
> instance()。gpa/ 下的纯数学核保持静态调用，不进注册表。

- `class IEncoder`
- `class EncoderRegistry`

### `media/image/bitmap.hpp`

> bitmap.hpp —— 转发头：Bitmap 的真身已下沉到 core/bitmap.hpp（值类型，见那里的注释）。
>
> 旧名 media::image::Bitmap 保留为别名（同一类型，签名兼容），既有调用方无需改动；
> 新代码建议直接 include "termchart/core/bitmap.hpp" 并用 core::Bitmap —— 这样引用链
> 不会因为 media 层改动而重编。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `media/image/bmp.hpp`

> bmp.hpp —— BMP 解码（自主实现，零依赖；输出 RGBA）
>
> 支持范围（**明确列出，避免"以为支持"**）：
> ✅ 文件头 'BM' + BITMAPINFOHEADER（40 字节）与后续更长的 V4/V5 头；
> ✅ 位深 1 / 4 / 8（调色板，BI_RGB）、24（BGR）、32（BGRX 或 BITFIELDS）、
> 16（BITFIELDS 或默认 RGB555）；
> ✅ 压缩 0（BI_RGB）与 3（BI_BITFIELDS，带 3~4 个 DWORD 掩码）；
> ✅ 行序 bottom-up（height 为正）与 top-down（height 为负）；
> ✅ 行 4 字节对齐、调色板缺省色表（bpp ≤ 8 且 ciColors 为 0 时按 2^bpp 项）；
> ⛔ 不支持：RLE4/RLE8 压缩（返回 Unsupported）、OS/2 的 12 字节旧头
> （返回 Unsupported）、每通道超过 8 位的 16bpp 掩码组合（按能处理的
> 掩码解析，掩码不连续/不覆盖时返回 ParseError）。
> 错误：头结构非法/尺寸越界/掩码不可解析 → ParseError；魔数或压缩不支持 →
> Unsupported。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `media/image/convert.hpp`

> convert.hpp —— 位图与标量场的互转（GUI 与终端共用）
>
> 本文件是**规格清单之外的补充**，理由：GUI 侧的图片控件要把 RGBA 位图转成标量场
> 再喂给 raster/（盲文/密度预览），终端侧的图像预览走的也是同一条转换。把唯一实现
> 放在 image/ 里，比让每个上层各写一遍亮度公式可靠。
>
> 两点约定（刻意如此，别再"优化"）：
> * 亮度用 Rec. 601 系数（0.299 / 0.587 / 0.114），**不做 gamma 校正** ——
> GUI 与终端必须看到同一个亮度，加 gamma 只会让两边不一致且难以解释；
> * alpha 不参与亮度，而是**乘进结果**：全透明像素在场里就是 0，
> 不会因为"透明黑"而变成一块黑斑。
>
> 纯函数、无状态；列入 header-only 清单。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `media/image/decoder.hpp`

> decoder.hpp —— 图像解码入口（按魔数识别格式后分发）
>
> 为什么先"识别再分发"：调用方拿到的常常是一段来路不明的字节（剪贴板、文件、
> 网络），先嗅探格式再交给对应解码器，比让每个解码器各自试一遍要清楚。
>
> 目前 **PNG（自带 inflate）与 BMP（自带解析）是原生零依赖解码器**；JPEG / GIF /
> WebP 走 vendored `stb_image`（可选依赖 `TERMCHART_ENABLE_STB_IMAGE`，默认关，
> 关时如实 `Unsupported`）。所有"识别得出但无解码器"的情况都返回
> `ErrorCode::Unsupported`，不做"猜着解"。解码器注册表等到第四种格式落地再引入
> （与 raster/chart 同构），现在引入只会是空壳。

- `enum class DetectedFormat : std::uint8_t`

### `media/image/encode.hpp`

> encode.hpp —— 统一位图编码分发器（自包含编码器入口）
>
> 与现有 encode_png / encode_jpeg 同哲学：零外部依赖，每个编码器把 Bitmap 编码成
> 完整文件字节流（std::string）。本文件只提供一个按格式分流的薄入口，新增格式
> （WebP / GIF / MP4 / AVIF）只需：(1) 在 ImageFormat 追加枚举值；(2) 实现对应的
> encode_* 函数（返回字节流）；(3) 在 encode() 里加一个 case。既有 encode_png /
> encode_jpeg 保持不变，对外契约不动。
>
> 视频/动画格式（GIF / MP4 / AVIF）走多帧重载 encode(std::span<const Bitmap>)，单帧
> 重载会退化成 1 帧调用，二者共用同一入口。

- `enum class ImageFormat`
- `enum class VideoCodec`
- `enum class VideoEncodeMode`
- `struct EncodeOptions`

### `media/image/field.hpp`

> field.hpp —— 光栅器消费的标量强度场（FloatField）
>
> raster/ 的所有光栅器都把"连续标量场"当成输入：场里每格是一个 0..1 的强度
> （密度 / 高度 / 命中次数归一化后的值）。它不属于"位图"（那是 core/bitmap.hpp
> 的彩色像素缓冲），因此单独成文件，避免一个 bitmap.hpp 既当像素又当标量。
>
> 存储直接复用下层的二维数组 `data::DataArray<float, 2>`（行主序 + COW），
> 本类只保留光栅器要的那层语义（越界读 0、越界写忽略），不再自建
> vector + 宽高 + 索引算式。纯值类型（无虚函数、无堆外状态），列入 header_only。

- `class FloatField`

### `media/image/gif_encode.hpp`

> gif_encode.hpp —— 最小 GIF89a 编码器（自包含 LZW，支持多帧动画）
>
> 零外部依赖：自带调色板量化（median-cut，≤256 色）+ GIF LZW 压缩，输出合规的
> GIF89a 字节流，任何解码器（ffmpeg / ImageMagick / 浏览器）都能读。多帧 frames
> 经 opts.loop_count / delay_ms 控制循环与帧间隔，单帧退化为静态图；透明通道当前
> 忽略（输出不透明 GIF）。公开接口与 encode_png / encode_jpeg / encode_mp4 同形。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `media/image/h264_encode.hpp`

> h264_encode.hpp —— 自写 H.264（baseline AVC）编码器
>
> 零依赖：自己写 NAL/SPS/PPS/slice 语法、YUV 转换与码流封装，不调用 libx264/ffmpeg。
> 当前实现为 **I_PCM 档**：每个宏块直接输出原始采样（无损、无变换/量化/熵编码），
> 用最少的码流语法把整条 YUV→NAL→MP4 链路打通并能被 ffprobe 解码。帧内预测 +
> 整数变换 + CAVLC 压缩档作为「高质量」第二阶段叠加，复用同一 NAL/容器骨架。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `media/image/hevc_encode.hpp`

> hevc_encode.hpp —— 自写 HEVC（H.265, Main profile）编码器
>
> 零依赖：自己写 NAL/VPS/SPS/PPS/slice 语法、YUV 转换与码流封装，不调用 libx265/ffmpeg。
> 三个档位：
> Pcm   —— I_PCM 无损档，字节级稳定，作为 diag_hevc.py 的黄金回归基线；
> Intra —— 阶段一真帧内压缩：35 种亮度模式逐 CU 决策 + 4x4 变换量化 + 残差 CABAC，
> 三套系数扫描随模式切换，已通过 FFmpeg 软/硬解逐像素门禁；
> Inter —— 阶段二帧间档：P 片真实现，Merge/AMVP + 1/4 像素插值（8-tap/4-tap）
> + 可选双参考 L0=[POC-1,POC-2]（hevc_multi_ref）。整数/亚像素/多参考
> 三条路径均经 ffmpeg 真解码 recon==dec 门禁，默认开关保字节级基线。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `media/image/jpeg_encode.hpp`

> jpeg_encode.hpp —— 最小 baseline JPEG 编码器（8 位，3 通道 YCbCr 4:4:4，无隔行/无算术编码）
>
> 与 png_encode 同哲学：零外部依赖，自带 FDCT / 量化 / 霍夫曼，输出合规 JFIF 流，
> 任何解码器（stb_image / Pillow / 浏览器）都能读。范围刻意最小：
> * 顺序（sequential）baseline，非渐进（progressive）；
> * 哈夫曼（Huffman）编码，非算术（arithmetic）编码；
> * 3 个分量 Y/Cb/Cr，4:4:4 不子采样（最简单且不失色）；
> * 标准量化表 + 标准 DC/AC 哈夫曼表（JPEG 规范 Annex K），按 quality 缩放。
> 颜色：先 RGB → YCbCr（BT.601），每个 8×8 块独立编码；图像尺寸补到 8 的倍数。

- `TERMCHART_API std::string encode_jpeg(const Bitmap& bitmap, int quality = 85)`

### `media/image/mp4.hpp`

> mp4.hpp —— MP4（ISO-BMFF）视频封装封装入口
>
> 零依赖：自己写 box 组装，不调用 libavformat/ffmpeg。把一串视频帧（Bitmap）按
> EncodeOptions::video_codec 选内部码流编码器，再封装成可被标准播放器/ffprobe 读取的
> MP4。video_codec=H264 / H265 走自写编码器；AV1 尚未实现——此时**显式返回空串**
> （绝不静默降级成 H.264），可用 is_video_codec_supported() 预检。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `media/image/png.hpp`

> png.hpp —— PNG 解码（8/16 位、非隔行；输出 RGBA）
>
> 与 png_encode.hpp 对称：编码器自带（零依赖），解码器也自带——同样是为了不把
> zlib 变成硬依赖。解码器包含一个完整的 **inflate**（stored / 固定 Huffman /
> 动态 Huffman 三种块），因此能读任意常规 PNG，而不只是本库自己写出的那种。
>
> 支持范围与刻意的限制（都在返回值里明确报错，不静默出错图）：
> * 位深：1 / 2 / 4 / 8 / 16；
> * 颜色类型：0 灰度、2 真彩、3 调色板、4 灰度+alpha、6 真彩+alpha；
> * tRNS：调色板透明与"单一透明色"（灰度/真彩）都处理；
> * **不支持隔行（Adam7）**：返回 `ErrorCode::Unsupported`；
> * 16 位样本**取高字节**降为 8 位（终端与 GUI 都用不到 16 位深度）；
> * 每个 chunk 的 CRC 都要对，错一个即返回 `ErrorCode::ParseError`。
> 输出恒为 4 通道 RGBA（调用方要 RGB 用 `Bitmap::without_alpha()`）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `media/image/png_encode.hpp`

> png_encode.hpp —— 最小 PNG 编码器（8 位 RGB / RGBA，非隔行）
>
> 为什么自带而不是用 libpng/zlib：本仓库的硬约束是"每个外部依赖都必须可缺失"
> （`TERMCHART_ENABLE_PNG` 默认 OFF）。这里只实现 PNG 必需的最小集合：
>
> * CRC-32（IEEE 802.3）—— 每个 chunk 的校验字段；
> * Adler-32 —— zlib 流尾校验；
> * zlib 流里的 **stored（未压缩）deflate 块** —— 不需要字典与霍夫曼编码，
> 体积比压缩版大约多 0.03%，但完全合规，任何解码器都能读。
>
> 将来接入真 deflate（或可选 zlib）时只换内部实现，公开接口不变。
> 代价说清楚：stored 块的输出体积 ≈ 原始像素 + 每 65535 字节 5 字节开销，
> 用于截图/内联图像足够，不适合当压缩格式用。

- `TERMCHART_API std::uint32_t crc32(const std::uint8_t* data, std::size_t len) noexcept`
- `TERMCHART_API std::uint32_t adler32(const std::uint8_t* data, std::size_t len) noexcept`
- `TERMCHART_API std::string encode_png(const Bitmap& bitmap)`

### `media/image/webp_decode.hpp`

- （无命名空间级声明，或为纯宏 / 伞形头）

### `media/image/webp_encode.hpp`

> webp_encode.hpp —— 自包含 VP8L lossless WebP 编码器（零依赖）
>
> 与 png_encode / jpeg_encode / gif_encode 同哲学：把 Bitmap 编码成完整文件字节流，
> 不引入任何外部依赖。当前实现 v1：
> · 单帧无损（无变换 / 无色彩缓存 / 平铺 8-bit 霍夫曼码 + 字面量像素）；
> · 编码后字节流逐字节可由 ffmpeg 解码（codec=webp, 子流 vp8l）。
> 后续增强（独立任务，不阻塞 v1 正确性）：频率自适应霍夫曼、LZ77 反向引用、
> VP8X/ANIM 多帧动画、有损 VP8。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `media/io/file_sink.hpp`

> file_sink.hpp —— 本地文件输出流。仅此文件包含具体文件系统逻辑。

- `class FileSink final : public IByteSink`

### `media/io/i_byte_sink.hpp`

> i_byte_sink.hpp —— 抽象输出流：编码器只认这个接口，不认具体文件系统。
>
> C ABI 的两段式缓冲用 memory_sink；落盘用 file_sink。接口刻意保持极小，
> 与 std::ostream 解耦，避免把 iostream 的 locale/异常语义带进媒体层。

- `class IByteSink`

### `media/io/memory_sink.hpp`

> memory_sink.hpp —— 内存输出流：给 C ABI 两段式缓冲与单测用。

- `class MemorySink final : public IByteSink`

### `media/media.hpp`

> media.hpp —— 媒体层门面：按注册名把裸帧编码为完整文件字节流。
>
> 底层 encode_* 保持原样，字节基线不变；本层只做注册表驱动的格式路由与容器
> 能力查询。C ABI 与按字符串选格式的调用方都走这里，不再手写 if-else 分流。
> 内置编码器由 register_all_builtin_codecs() 显式登记，不依赖静态初始化，
> 因此静态链接不会被裁掉。

- `void register_all_builtin_codecs()`

### `media/video/muxer/i_video_muxer.hpp`

> i_video_muxer.hpp —— 容器封装器接口与注册表。
>
> 与 EncoderRegistry 同样的模式，但这里管的是「容器」：png/jpeg/gif 单图，
> mp4/ivf 多帧。C ABI 的字符串路由只需查这里，不再手写 if-else。

- `enum class MuxKind : std::uint8_t`
- `class IVideoMuxer`
- `class MuxerRegistry`

## font（L6）

### `font/font_database.hpp`

> font_database.hpp —— 字体发现与加载缓存
>
> 职责边界：
> * 找得到字体（平台默认目录 + 用户追加路径）；
> * 同一路径只解析一次（解析是整份 TTF 读入 + 建 cmap，很贵）；
> * 家族名 → 字体文件 的匹配**只做文件名级**（零依赖解析 name 表是低收益高成本）。
>
> 找不到就明确失败（IoError / ParseError），不做"随便挑一个"的静默降级——
> 与全库 registry 的 fail-loud 取向一致：字体缺失是调用方必须知道的事实。

- `class TERMCHART_API FontDatabase`

### `font/font_face.hpp`

> font_face.hpp —— L06 字体门面：全库唯一的「字体句柄」
>
> 为什么需要这一层：字体解析（sfnt/cmap/loca/glyf/hmtx）已经在 L06 的
> font/parse/ttf_font 里做完了。整形层（L08）与排版层（L11）真正需要的
> 不是"一个 TTF 解析器"，而是三样东西：
>
> 1. **字体单位（UPEM）语义**。整形必须在 UPEM 空间完成，不能掺像素——
> 否则换个字号就得重新整形，字形缓存与输出尺寸耦合（文档 5.2 的核心论点）。
> 2. **稳定的 identity()**。字形缓存的键必须能区分字体实例，字体一换旧缓存
> 就得自然失效；靠裸指针当地址用，会在释放后被复用地址骗到。
> 3. **可回退的字体链**（见 font_set.hpp）。终端里 CJK 与拉丁常来自不同字体，
> "一个 run 一个字体"是错的。
>
> 所以本层只做包装：不重复解析、不缓存位图、不碰像素尺寸以外的任何东西。
> 公开头里不做平台分支，加载的路径差异全部落在 .cpp。

- `class TERMCHART_API FontFace`

### `font/font_set.hpp`

> font_set.hpp —— 覆盖优先的字体链（主字体 + 后备字体）
>
> 终端里"一个 run 一个字体"是错的：同一行中文常来自字体 B、拉丁来自字体 A。
> 所以整形层拿到的不是一个 FontFace，而是一个按覆盖关系解析的链：
> 码点 c 归属「第一个声明覆盖 c 的字体」，都没覆盖才退回 primary 画 .notdef。
>
> 顺序即优先级，本类不做任何"更优字体"打分——那是 FontDatabase 的家族选择，
> 不该混进覆盖解析（否则同一个码点在不同上下文落到不同字体，缓存全废）。

- `class TERMCHART_API FontSet`

### `font/parse/font_backend.hpp`

> font_backend.hpp —— 格式无关的字体后端接口与加载选项
>
> 本接口是 font/parse/ 多格式扩容的公共缝：FontFace 只持有 FontBackend，
> 不关心字节来自 glyf / CFF / 位图 / 容器；每种格式在 font/parse/ 下提供
> 一个实现。所有查询构造后只读，错误走 Result/Unexpected，不抛异常。
>
> 这里刻意使用运行时多态：后端由字节流嗅探后在运行时选择，且 FontFace 跨
> 格式统一持有；它不是 S8 之后 scene/widget 那种"无虚表 Node 树"，那些树
> 的遍历是编译期已知的组合。静态 concept 无法在单一 FontFace 句柄里承载
> 异构后端，故保留这条有边界的虚接口。

- `struct LoadOptions`
- `class FontBackend`

### `font/parse/glyph_curve.hpp`

> glyph_curve.hpp —— 保留曲线的字形轮廓（字体单位、y 向上）
>
> 与 GlyphOutline（已按 pixel_size 缩放并展平为折线）不同，GlyphCurve 保留
> 二次/三次贝塞尔曲线段，供字体转换（TTF↔OTF）、子集重建与 UFO 导出使用。
> 坐标约定：字体单位、y 向上、每个轮廓以 Move 开头、Close 结尾。

- `enum class CurveSegmentKind : std::uint8_t`
- `struct CurveSegment`
- `struct CurveContour`
- `struct GlyphCurve`

### `font/parse/ttf_font.hpp`

> ttf_font.hpp —— 自主 TTF 解析（sfnt 目录 + cmap + glyf/loca + hmtx + 二次
> 贝塞尔轮廓光栅化 + glyph cache），输出 8-bit 灰度位图
>
> 【目录约定】`font/parse/` 是**所有字体格式解析的唯一归口**：以后 OTF-CFF、
> TTC 集合、WOFF/WOFF2、Type1/PCF/BDF 等解析器都作为同目录下的
> `<format>_font.hpp` + `.cpp` 成对出现，不再散落到 `media/` 或其它模块。
> media 只管图像/视频编解码，不碰字体。
>
> 支持范围（**明确列出，避免"以为支持"**）：
> ✅ sfnt 版本 0x00010000（TrueType）与 'true' 变体；'ttcf' 集合取第一个字体；
> ✅ cmap format 4（BMP，含代理对段）与 format 12（全 Unicode），平台子表
> 选择序：(3,10) > (3,1) > (0,x) > 任意 format 4/12；
> ✅ glyf 简单轮廓（on/off 曲线 + REPEAT 旗标 + 隐含中点）与复合轮廓
> （ARGS_ARE_XY_VALUES / 缩放矩阵 / 分量变换，深度上限 8，循环引用防护）；
> ✅ loca 短/长格式（head.indexToLocFormat）；hhea 行高度量；hmtx 步进宽；
> ✅ 光栅化：二次贝塞尔自适应展平 → 扫描线非零环绕 → 4x4 超采样 → alpha；
> ✅ glyph cache：按（码点, 0.25px 量化后的尺寸）缓存位图。
> ⛔ 不执行 hinting 字节码（指令区正确跳过但不执行）；不解析可变字体
> （fvar/gvar）；不解析位图字形表（EBDT/CBDT → 该字形回退 .notdef）；
> 不解析 OpenType CFF（'CFF ' 轮廓，无 'glyf' → load 即 Unsupported）。
> 错误：表缺失、目录/表体越界读取 → ParseError；'CFF ' 无 glyf → Unsupported；
> 复合轮廓过深或表长度声明溢出 → OutOfRange。

- `struct LoadOptions`
- `struct TtfMetrics`
- `struct TtfGlyph`
- `struct GlyphOutline`
- `class TtfFont`

### `font/transform/font_convert.hpp`

> font_convert.hpp —— L06 字体写侧：跨格式转换（P5）
>
> 转换只做「轮廓格式」层面的事：
> * TrueType（glyf/loca 二次贝塞尔）↔ OpenType-CFF（CFF 三次贝塞尔）；
> * CFF2 → CFF1（落在 CFF 写侧）；
> * UFO 目录 → 独立 sfnt（默认 TrueType 轮廓）；
> * sfnt/TTC/WOFF/WOFF2 → UFO 目录（写回，保留二次/三次轮廓曲线）；
> * WOFF/WOFF2/TTC/OTC → 独立 sfnt 无损解包（Auto 目标保持原轮廓格式）。
> 规程（docs/design/font_layer.md §6.7）：转换是有损的，不承诺位级还原；
> 轮廓格式转换时 hinting（fpgm/prep/cvt /hintmask 指令）、可变字体表与 DSIG
> 会被丢弃并在 ConvertReport::dropped_tables 中列出；Auto 透传仅解包并丢弃
> DSIG。解析一律复用 font/parse 的唯一真源。

- `enum class OutlineFormat : std::uint8_t`
- `struct ConvertRequest`
- `struct ConvertReport`

### `font/transform/font_merge.hpp`

> font_merge.hpp —— L06 字体写侧：glyf 字体合并（P6）
>
> 对标 FontTools merge 的安全子集：把 ≥2 个 glyf 轮廓 TrueType 合成一个字体——
> 字形号顺序拼接、码点重映射、复合字形分量重定基；不重缩放、不合并整形表。
> 规程（docs/design/font_layer.md §6.13.3）：输入必须全部是 glyf 轮廓 sfnt 且
> unitsPerEm 一致；简单字形原始字节原样拷贝（点结构零改动），复合字形逐分量
> 重定基（child_index += base）；cmap 重建带碰撞策略；引用字形号的表（kern/
> GSUB/GPOS/彩色/位图/可变等）一律丢弃并入报告；解析复用 font/parse 唯一真源，
> 打包复用 sfnt_writer。

- `struct MergeInput`
- `struct MergeOptions`
- `struct MergeReport`

### `font/transform/font_validate.hpp`

> font_validate.hpp —— L06 字体写侧：字体结构校验（P5）
>
> 只报告不改写：输入字节流可以是 sfnt（TTF/OTF）、TTC/OTC、WOFF 1.0 或 WOFF 2.0。
> 校验项覆盖目录排序/越界/重叠、表长度、必需表、表校验和、head 魔数与
> checkSumAdjustment、loca/glyf/hmtx/maxp/hhea 的交叉约束、cmap 可解析性、
> TTC face 边界，以及 WOFF/WOFF2 容器头与目录。
> 与 font/parse 共享表定义（解析骨架委托 SfntReader / unwoff / unwoff2），
> 未知或损坏结构一律以 Error 级诊断报告，不静默修复。

- `enum class FontIssueSeverity : std::uint8_t`
- `struct FontIssue`
- `struct FontValidation`

### `font/transform/instance.hpp`

> instance.hpp —— L06 字体写侧：可变字体静态实例固化（P6）
>
> 对标 FontTools varLib.instancer：把 fvar/gvar/avar/HVAR 可变字体（glyf 路径）
> 与 fvar/VarStore blend 可变字体（CFF2 路径）在给定轴坐标处"烤干"为静态字体。
> 产物不含任何可变表；默认实例行为与静态字体一致。
> 规程（docs/design/font_layer.md §6.13.2）：坐标语义与读侧一致（用户坐标按 fvar
> 轴范围钳制、经 avar 修正）；钉住轴必须与 fvar 轴一一对应（缺轴/多轴
> InvalidArgument，不做局部实例化）；glyf 走保留曲线通道重建 glyf/loca/hmtx，
> CFF2 按 coords blend 后重建 CFF1；解析复用 font/parse 唯一真源，打包复用
> sfnt_writer。

- `struct InstanceRequest`
- `struct InstanceReport`

### `font/transform/sfnt_writer.hpp`

> sfnt_writer.hpp —— L06 字体写侧：sfnt / TTC / OTC 打包（P5）
>
> 写侧统一入口：只吃表集合（tag → 原始表字节），不内置任何解析逻辑；
> 所有解析（cmap/glyf/CFF/…) 仍在 font/parse 唯一归口完成。
> 规程（docs/design/font_layer.md §6.7）：
> * 表按 tag 升序写入目录，表体 4 字节对齐补零；
> * 重算 searchRange / entrySelector / rangeShift；
> * 每张表按大端 UInt32 累加校验和（末尾不足 4 字节按 0 补齐）；
> * head.checkSumAdjustment：先置 0 算全字体校验和，再回填 0xB1B0AFBA − 和；
> * 默认丢弃 DSIG（表集合变化后旧签名必然失效，不在本层重新签名）。
> 未知或损坏结构一律显式报错，不做静默修复。

- `struct SfntTable`
- `struct SfntFace`
- `struct SfntWriteOptions`

### `font/transform/subset.hpp`

> subset.hpp —— L06 字体写侧：字体子集化（P5）
>
> 输入必须是 sfnt（TTF/OTF）；TTC 需用 face_index 指定 face。输出为规范 sfnt 字节流。
> 支持：
> * TrueType 轮廓：简单/复合字形闭包、重新编号（glyph 0 固定保留）、glyf/loca 重建、
> hmtx/hhea/maxp/head 更新、cmap format 4/12 重建、post format 2 字形名重映射、
> COLR v0 闭包与重映射、SVG 表字形区间重映射；
> * CFF（OTTO）轮廓：CharStrings INDEX 过滤、charset 重建（保留 SID/字形名）、
> 自定义 Encoding 重映射、FDArray/FDSelect/Private 与 local Subrs 原样保留；
> * 布局表（GSUB/GPOS/GDEF/JSTF/MATH/kern）默认丢弃并记录，keep_layout_tables=true
> 时若存在则返回 Unsupported（不做整形等价子集）；
> * 变体表（fvar/gvar/avar/HVAR/VVAR/MVAR/cvar）默认丢弃并记录，keep_variation=true
> 时若存在则返回 Unsupported（无法安全重编号）；
> * 位图表（EBDT/EBLC/CBDT/CBLC/sbix）、hdmx/LTSH/VDMX、DSIG 一律丢弃并记录。
> 未知结构不静默修复：无法安全重写的表返回 Unsupported 而不是猜测。

- `struct SubsetRequest`
- `struct SubsetReport`

### `font/transform/table_edit.hpp`

> table_edit.hpp —— L06 字体写侧：表级编辑（P6）
>
> TTX"打开文件改一张表再存回"工作流的程序化等价物：读出表集合 → 调用方
> 增/删/换表 → 重打包。是 sfnt_writer 表集合 API 之上的薄封装，不引入第二套
> 解析；解析复用 font/parse 唯一真源，打包复用 sfnt_writer。
> 规程（docs/design/font_layer.md §6.13.4）：产物必须是 font_validate 无 Error
> 级诊断的合法 sfnt；TTC 输入按 face_index 取单 face，产物一律独立 sfnt。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `font/transform/ttx.hpp`

> ttx.hpp —— L06 字体写侧：TTX 式 XML dump / compile 往返（P6）
>
> 对标 FontTools ttx 的双向流：dump 把 sfnt/TTC face 变成 TTX 风格 XML 文本，
> compile 把 XML 编译回独立 sfnt。XML 结构对标 TTX（根元素 <ttFont>、每表一个
> 同名子元素），但不承诺与 fontTools 输出字节级兼容——目标是本层自洽往返：
> * dump → compile 重建等价字体（结构化清单之外的表逐字节原样回写）；
> * compile → dump 幂等（同字体两次 dump 文本一致）。
> 规程（docs/design/font_layer.md §6.13.1）：结构化表 = head/hhea/maxp/hmtx/cmap
> (format 4/12)/name/loca/glyf/post(v3.0)，其余表 <raw><hexdata> 原样往返。
> 解析复用 font/parse 唯一真源，打包复用 sfnt_writer；错误一律显式返回，不静默修复。

- `struct TtxDumpOptions`
- `struct TtxReport`

### `font/transform/ufo_writer.hpp`

> ufo_writer.hpp —— L06 字体写侧：UFO 目录写回（P5）
>
> 与 font/parse 的 UFO 只读后端互为逆过程：把保留曲线的字形轮廓（字体单位、
> y 向上）、步进宽度、码点与基础度量写出为合法 UFO 目录，目录结构：
> metainfo.plist          creator + formatVersion（1 / 2 / 3）
> fontinfo.plist          familyName / unitsPerEm / ascender / descender
> glyphs/contents.plist   字形名 → .glif 文件名
> glyphs/*.glif           GLIF format 1（UFO 1）或 format 2（UFO 2/3）
>
> 轮廓曲线原样保留：Quadratic 写成 offcurve + qcurve 点，Cubic 写成两个
> offcurve + curve 点，不展平、不近似。component 在写回时展开为轮廓。
> 规程见 docs/design/font_layer.md §6.12（UFO 写回）。

- `struct UfoFontInfo`
- `struct UfoGlyphData`

### `font/transform/woff_writer.hpp`

> woff_writer.hpp —— L06 字体写侧：WOFF 1.0 / WOFF2 编码（P5）
>
> * WOFF 1.0：每表 zlib 压缩，压缩后不更小时按规范存原文（compLength == origLength）。
> * WOFF2：glyf/loca 优先写成变换版（transformVersion 0：卸出简单/复合字形坐标与
> 指令流的 §5.1/§5.2 变换，loca 的 transformLength 固定为 0）；缺头表或结构
> 不可无损编码时自动回退 null transform（glyf/loca flags 0xCA/0xCB，hmtx flag
> 0x03，其余表 (0<<6)|index，未知 tag 走 index 63 转义）。brotli 流由自研编码器
> 真正压缩（LZ77 哈希链匹配 + 规范 Huffman 前缀码，逐块压缩/未压缩择优；严格
> RFC 7932 合法，见 docs/design/font_layer.md §6.6.3）。
> 输入统一先经 sfnt_writer::write_sfnt 规范化（表排序、校验和、head 调整、DSIG 丢弃），
> 返回字节流可被 parse 层 woff/woff2 解包回等价 sfnt。

- （无命名空间级声明，或为纯宏 / 伞形头）

## raster（L6）

### `raster/ascii.hpp`

> ascii.hpp —— 密度字符 1×1 光栅器（最朴素、零依赖）
>
> 用 . : - = + * # % @ 把强度映射成由淡到浓的 ASCII 字符。适合纯文本环境、
> 不能显示块字符的终端，以及 golden 快照的可读对照。

- `class AsciiRasterizer final : public Rasterizer`

### `raster/auto_select.hpp`

> auto_select.hpp —— 按终端能力自动挑光栅器
>
> 注意：本文件**不**依赖 term/（term 是更高层），能力以扁平布尔传入，与
> TerminalCaps 解耦——这样光栅器层就能在不知晓终端对象的情况下完成选择。

- `struct RasterCaps`
- `TERMCHART_API RasterKind pick_raster(const RasterCaps& caps, RasterKind preferred = RasterKind::Braille) noexcept`

### `raster/block.hpp`

> block.hpp —— 八级竖条 1×1 光栅器
>
> 每格按平均强度取 1/8 高度的填充块（▁▂▃▄▅▆▇█）。分辨率最低但零子像素开销，
> 适合大色块、进度条、密度概览。invert 翻转强度（照片负片）。

- `class BlockRasterizer final : public Rasterizer`

### `raster/braille.hpp`

> braille.hpp —— 盲文 2×4 子像素光栅器（分辨率最高）
>
> 每个终端格 = 2 列 × 4 行的点阵，点亮的点拼成 U+2800 系盲文字形。子像素→点
> 位的几何约定全部在 detail/braille_table.hpp，本文件只做"采样 + 查表"。

- `class BrailleRasterizer final : public Rasterizer`

### `raster/halfblock.hpp`

> halfblock.hpp —— 半块 1×2 光栅器（上下双色）
>
> 一个格 = 上、下两半。▀ 上半亮、▄ 下半亮、█ 全亮、空格全灭。因为半块字符让
> 上/下两半分别取前景/背景，单格即可表现两种颜色——这是比盲文更"彩色"的选择。

- `class HalfBlockRasterizer final : public Rasterizer`

### `raster/quadrant.hpp`

> quadrant.hpp —— 象限块 2×2 光栅器
>
> 一个格 = 2×2 子像素。标准象限块字符（U+2596–U+259F）只覆盖 10 种图案，
> 缺 3 点亮的组合，所以那种情况改画"唯一的熄灭象限"为熄灭色、其余为点亮色——
> 视觉效果等同 3 点亮。几何与点位约定见 src/raster/quadrant.cpp 的映射表。

- `class QuadrantRasterizer final : public Rasterizer`

### `raster/rasterizer.hpp`

> rasterizer.hpp —— 子像素光栅化基类与公共契约
>
> 终端字符是低分辨率网格，但一个字符格能塞下多个"子像素"：盲文 2×4、半块 1×2、
> 象限 2×2。光栅器把一个标量场（termchart::media::image::FloatField）压进这种子像素网格，产出
> CellBuffer——同一份场，换光栅器就是换分辨率/风格，GUI 控件与终端后端复用同一套。
>
> 不变量：
> * rasterize 无副作用、不抛异常、不写 stdout；
> * 输出的 CellBuffer 尺寸 = field / (subpixel_w, subpixel_h)；
> * 单色光栅器：点亮处用 opts.fg，熄灭处用 opts.bg（invert 交换二者并反相）。

- `enum class RasterKind`
- `struct RasterOptions`
- `class Rasterizer`
- `TERMCHART_API const char* raster_name(RasterKind kind) noexcept`

### `raster/registry.hpp`

> registry.hpp —— 光栅器注册表（可扩展、构造期冻结）
>
> 用 function-local static 的 instance() 保证"构造前注册、构造后只读"的注册表
> 契约（见 docs/design/registry.md）。
>
> 两类来源：
> * 内置种类（Braille/HalfBlock/...）：硬编码在编译单元里，create(kind) 直接给；
> * 自定义种类：通过 register_raster(name, creator) 登记，create(name) 查表。
> 后者是**扩展点**——新增光栅器不必改本模块的枚举或 switch（见
> tests/integration/replace_raster_custom.cpp）。
>
> 全仓六个注册表统一提供 names()/size()/empty() 枚举三件套。

- `class RasterRegistry`

### `raster/sextant.hpp`

> sextant.hpp —— 六分仪字符光栅器（2×3 子像素，Unicode 1FB00 区）
>
> 保真度介于象限(2×2=4) 与盲文(2×4=8) 之间，是终端字符图里"中等保真度"的一档。
> 每个字符格切成 2 列 × 3 行的 6 个 sextant 区域，按填充情况映射到 Unicode
> "Symbols for Legacy Computing" 的六分仪块（U+1FB00 起，码点 = 0x1FB00 + 6 位掩码；
> 位序约定：左上 0 / 左中 1 / 左下 2 / 右上 3 / 右中 4 / 右下 5）。

- `class SextantRasterizer final : public Rasterizer`

## network（L7）

### `network/abort.hpp`

> @concept C-07
> abort.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：abort 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class AbortComponent final : public ::termchart::core::ComponentIdentity<AbortComponent>, public ::termchart::core::NodeHandleHolder<AbortComponent>`

### `network/ack.hpp`

> @concept C-07
> ack.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：ack 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class AckComponent final : public ::termchart::core::ComponentIdentity<AckComponent>, public ::termchart::core::NodeHandleHolder<AckComponent>`

### `network/backpressure.hpp`

> @concept C-07
> backpressure.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：backpressure 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class BackpressureComponent final : public ::termchart::core::ComponentIdentity<BackpressureComponent>, public ::termchart::core::NodeHandleHolder<BackpressureComponent>`

### `network/batch.hpp`

> @concept C-07
> batch.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：batch 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class BatchComponent final : public ::termchart::core::ComponentIdentity<BatchComponent>, public ::termchart::core::NodeHandleHolder<BatchComponent>`

### `network/channel.hpp`

> @concept C-07
> channel.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：channel 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ChannelComponent final : public ::termchart::core::ComponentIdentity<ChannelComponent>, public ::termchart::core::NodeHandleHolder<ChannelComponent>`

### `network/codec.hpp`

> @concept C-07
> codec.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：codec 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class CodecComponent final : public ::termchart::core::ComponentIdentity<CodecComponent>, public ::termchart::core::NodeHandleHolder<CodecComponent>`

### `network/correlation.hpp`

> @concept C-07
> correlation.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：correlation 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class CorrelationComponent final : public ::termchart::core::ComponentIdentity<CorrelationComponent>, public ::termchart::core::NodeHandleHolder<CorrelationComponent>`

### `network/deserialize.hpp`

> @concept C-07
> deserialize.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：deserialize 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class DeserializeComponent final : public ::termchart::core::ComponentIdentity<DeserializeComponent>, public ::termchart::core::NodeHandleHolder<DeserializeComponent>`

### `network/dispatch.hpp`

> @concept C-07
> dispatch.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：dispatch 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class DispatchComponent final : public ::termchart::core::ComponentIdentity<DispatchComponent>, public ::termchart::core::NodeHandleHolder<DispatchComponent>`

### `network/envelope.hpp`

> @concept C-07
> envelope.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：envelope 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class EnvelopeComponent final : public ::termchart::core::ComponentIdentity<EnvelopeComponent>, public ::termchart::core::NodeHandleHolder<EnvelopeComponent>`

### `network/error_frame.hpp`

> @concept C-07
> error_frame.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：error_frame 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ErrorFrameComponent final : public ::termchart::core::ComponentIdentity<ErrorFrameComponent>, public ::termchart::core::NodeHandleHolder<ErrorFrameComponent>`

### `network/flush.hpp`

> @concept C-07
> flush.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：flush 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class FlushComponent final : public ::termchart::core::ComponentIdentity<FlushComponent>, public ::termchart::core::NodeHandleHolder<FlushComponent>`

### `network/framing.hpp`

> @concept C-07
> framing.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：framing 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class FramingComponent final : public ::termchart::core::ComponentIdentity<FramingComponent>, public ::termchart::core::NodeHandleHolder<FramingComponent>`

### `network/handshake.hpp`

> @concept C-07
> handshake.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：handshake 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class HandshakeComponent final : public ::termchart::core::ComponentIdentity<HandshakeComponent>, public ::termchart::core::NodeHandleHolder<HandshakeComponent>`

### `network/heartbeat.hpp`

> @concept C-07
> heartbeat.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：heartbeat 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class HeartbeatComponent final : public ::termchart::core::ComponentIdentity<HeartbeatComponent>, public ::termchart::core::NodeHandleHolder<HeartbeatComponent>`

### `network/http.hpp`

> http.hpp —— HTTP/1.1 客户端（network 模块，L7）
>
> 支持范围（**明确列出，避免"以为支持"**）：
> ✅ http:// 明文与 https://（TLS 走 network/tls 注册表的后端，fail-loud）；
> ✅ 代理：显式 `HttpOptions::proxy`（"http://h:p" / "socks5://h:p" / 裸 "h:p"）
> 或**自动探测**（环境变量 HTTPS_PROXY/HTTP_PROXY/ALL_PROXY + NO_PROXY，
> Windows 注册表系统代理 / macOS SystemConfiguration；都没有则直连）；
> ✅ 请求：任意 method、自定义头、请求体（Content-Length 自动补）；
> ✅ 响应：状态行 + 响应头 + 响应体；体长按 Content-Length / chunked /
> 读到连接关闭三种规则解析（HEAD 与 204/304 按规范不收体）；
> ✅ 重定向：301/302/303/307/308 跟 Location（默认上限 5 次；303 降为 GET）；
> ✅ 每请求独立连接，发 `Connection: close`（库内不做连接池——图表库的
> 拉取场景一次一个 URL，池化是纯负担）；
> ⛔ 不支持：HTTP/2、Cookie 管理、摘要认证、请求体流式分块上传、
> 非 ASCII 头的原始字节透传（按 std::string 收）。
> 代理语义（分级 fail-loud）：
> * 显式配了代理却连不上/隧道建不起 → **报错**（不静默回落直连）；
> * 探测来的代理（环境变量/系统设置）不可用 → warn 后回落直连
> （代理是可选加速路径，直连是正确默认行为，curl/requests 同款行为）。
> 错误：连接失败 IoError；TLS 后端缺失/握手失败 Unsupported / IoError；
> 响应超限 OutOfRange；协议解析失败 ParseError。

- `struct Uri`
- `struct Request`
- `struct Response`
- `struct HttpOptions`

### `network/inbox.hpp`

> @concept C-07
> inbox.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：inbox 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class InboxComponent final : public ::termchart::core::ComponentIdentity<InboxComponent>, public ::termchart::core::NodeHandleHolder<InboxComponent>`

### `network/message.hpp`

> @concept C-07
> message.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：message 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class MessageComponent final : public ::termchart::core::ComponentIdentity<MessageComponent>, public ::termchart::core::NodeHandleHolder<MessageComponent>`

### `network/multiplex.hpp`

> @concept C-07
> multiplex.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：multiplex 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class MultiplexComponent final : public ::termchart::core::ComponentIdentity<MultiplexComponent>, public ::termchart::core::NodeHandleHolder<MultiplexComponent>`

### `network/nack.hpp`

> @concept C-07
> nack.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：nack 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class NackComponent final : public ::termchart::core::ComponentIdentity<NackComponent>, public ::termchart::core::NodeHandleHolder<NackComponent>`

### `network/outbox.hpp`

> @concept C-07
> outbox.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：outbox 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class OutboxComponent final : public ::termchart::core::ComponentIdentity<OutboxComponent>, public ::termchart::core::NodeHandleHolder<OutboxComponent>`

### `network/protocol.hpp`

> @concept C-07
> protocol.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：protocol 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ProtocolComponent final : public ::termchart::core::ComponentIdentity<ProtocolComponent>, public ::termchart::core::NodeHandleHolder<ProtocolComponent>`

### `network/publish.hpp`

> @concept C-07
> publish.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：publish 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class PublishComponent final : public ::termchart::core::ComponentIdentity<PublishComponent>, public ::termchart::core::NodeHandleHolder<PublishComponent>`

### `network/queue.hpp`

> @concept C-07
> queue.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：queue 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class QueueComponent final : public ::termchart::core::ComponentIdentity<QueueComponent>, public ::termchart::core::NodeHandleHolder<QueueComponent>`

### `network/reconnect.hpp`

> @concept C-07
> reconnect.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：reconnect 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ReconnectComponent final : public ::termchart::core::ComponentIdentity<ReconnectComponent>, public ::termchart::core::NodeHandleHolder<ReconnectComponent>`

### `network/retry.hpp`

> @concept C-07
> retry.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：retry 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class RetryComponent final : public ::termchart::core::ComponentIdentity<RetryComponent>, public ::termchart::core::NodeHandleHolder<RetryComponent>`

### `network/route.hpp`

> @concept C-07
> route.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：route 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class RouteComponent final : public ::termchart::core::ComponentIdentity<RouteComponent>, public ::termchart::core::NodeHandleHolder<RouteComponent>`

### `network/schema.hpp`

> @concept C-07
> schema.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：schema 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class SchemaComponent final : public ::termchart::core::ComponentIdentity<SchemaComponent>, public ::termchart::core::NodeHandleHolder<SchemaComponent>`

### `network/serialize.hpp`

> @concept C-07
> serialize.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：serialize 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class SerializeComponent final : public ::termchart::core::ComponentIdentity<SerializeComponent>, public ::termchart::core::NodeHandleHolder<SerializeComponent>`

### `network/session_token.hpp`

> @concept C-07
> session_token.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：session_token 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class SessionTokenComponent final : public ::termchart::core::ComponentIdentity<SessionTokenComponent>, public ::termchart::core::NodeHandleHolder<SessionTokenComponent>`

### `network/socket.hpp`

> socket.hpp —— 跨平台 TCP socket 抽象（network 模块，L7）
>
> 平台差异全部落在 src/network/socket_posix.cpp 与 socket_win32.cpp，
> 公开头**没有任何 #ifdef**（与 term/terminal.hpp 同哲学）。
>
> 契约：
> * 不抛异常：失败返回 Result（IoError / PlatformError / InvalidArgument）；
> * connect 超时由 poll/select **显式实现**（非阻塞 connect + 等待 + 恢复阻塞）
> ——SO_SNDTIMEO 在 Linux 上对 connect() 无效，不能靠它；
> * 单次读/写超时经 SO_RCVTIMEO / SO_SNDTIMEO 实现；
> * DNS 解析（域名 → 地址）在 connect 内完成（进程级 TTL 缓存，见
> src/network/dns_cache.cpp），调用方无需自己 getaddrinfo；
> * 移动语义（PIMPL），拷贝删除——一个 socket 只有一份底层句柄。

- `struct SocketOptions`
- `class TcpSocket`

### `network/stream.hpp`

> @concept C-07
> stream.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：stream 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class StreamComponent final : public ::termchart::core::ComponentIdentity<StreamComponent>, public ::termchart::core::NodeHandleHolder<StreamComponent>`

### `network/subscribe.hpp`

> @concept C-07
> subscribe.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：subscribe 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class SubscribeComponent final : public ::termchart::core::ComponentIdentity<SubscribeComponent>, public ::termchart::core::NodeHandleHolder<SubscribeComponent>`

### `network/tls/backend.hpp`

> backend.hpp —— TLS 后端抽象接口（network/tls，L7）
>
> 可插拔契约（与 raster/chart/scale 注册表同构，见 docs/design/registry.md）：
> * 内置后端（network/tls/builtin/，自主实现）与第三方后端（BearSSL/mbedTLS…）
> 实现同一接口，经 TlsRegistry 注册，调用方按名字取用；
> * 命名项缺失时**显式报错**（fail-loud），不静默降级——请求 "builtin" 而
> 未链接该后端即 Unsupported，绝不偷偷退回明文；
> * 后端只做"客户端 TLS 记录层"：握手 + 加解密读写 + close_notify。
> 证书链验证由后端负责（hostname 同时用于 SNI 与主机名校验）。

- `class TlsBackend`

### `network/tls/registry.hpp`

> registry.hpp —— TLS 后端注册表（可扩展、构造期冻结）
>
> 与 raster/registry.hpp 同构（docs/design/registry.md 的口径）：
> * instance() 一律 function-local static；
> * 构造后只读（拷贝/赋值删除）；注册的唯一安全时机是 App 构造前；
> * 注册的是**工厂**（每次 create 给新实例），不是原型；
> * 查询：supports(name) / create(name)；未知名字返回 nullptr，
> 由调用方显式报错（fail-loud，不静默降级——绝不偷偷退回明文）。

- `class TlsRegistry`

### `network/tls/schannel.hpp`

> schannel.hpp —— Windows 原生 TLS 后端（SChannel / Schannel SSP）
>
> 平台后端之一（另一支是 OpenSSL，随可选依赖编译）：
> * 实现 TlsBackend（握手 + 记录层加解密 + close_notify）；
> * 一个后端实例服务**一条连接**（握手掌状态 CtxtHandle 在实例里）——
> 每次 create() 拿新实例，勿跨连接复用；
> * 证书链与主机名**手动验证**（SCH_CRED_MANUAL_CRED_VALIDATION +
> CertGetCertificateChain / CertVerifyCertificateChainPolicy(SSL)），
> 失败即握手失败，绝不接受"链错了但握手过了"的连接；
> * 注册：registry.cpp 构造注册表时直接把本后端登记进去（显式引用
> create_backend，避免"静态库里无人引用的 TU 被链接器丢弃"陷阱）；
> register_backend() 留给需要显式控制注册时机的调用方。
>
> 已知环境限制：**已无**。2026-10-21 修复了此前被误判为"沙箱策略限制"的真 bug：
> MinGW-w64 的 schannel.h 结构体已是 V4（含 dwCredFormat），但 SCH_CRED_VERSION
> 宏仍停留在 0x00000002；SChannel 对 dwVersion 精确匹配，传 2 会被
> AcquireCredentialsHandleW 以 SEC_E_UNKNOWN_CREDENTIALS（0x8009030D）拒绝，
> 导致**所有** https 握手失败（不止沙箱——真机同样命中）。修复为显式传 4。
> 若未来再遇该错误码，先查 dwVersion，勿再归因于环境。

- `TERMCHART_API void register_backend() noexcept`

### `network/transport.hpp`

> @concept C-07
> transport.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：transport 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TransportComponent final : public ::termchart::core::ComponentIdentity<TransportComponent>, public ::termchart::core::NodeHandleHolder<TransportComponent>`

### `network/versioned.hpp`

> @concept C-07
> versioned.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：versioned 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class VersionedComponent final : public ::termchart::core::ComponentIdentity<VersionedComponent>, public ::termchart::core::NodeHandleHolder<VersionedComponent>`

### `network/wire_format.hpp`

> @concept C-07
> wire_format.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：wire_format 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class WireFormatComponent final : public ::termchart::core::ComponentIdentity<WireFormatComponent>, public ::termchart::core::NodeHandleHolder<WireFormatComponent>`

## term（L7）

### `term/ansi.hpp`

> ansi.hpp —— ANSI 序列常量与生成
>
> 边界（重要，别在这里加东西）：
> * 本文件只管 **光标/擦除/屏幕切换** 这类控制序列；
> * 颜色与属性序列（SGR）的唯一生成点是 render/sgr.hpp —— 收窄边已登记，
> 任何别的模块都不许自己拼 ESC[...m。
> 序列常量表见 detail/ansi_tables.hpp。

- `TERMCHART_API void append_cursor_to(std::string& out, int row, int col) noexcept`
- `TERMCHART_API void append_cursor_up(std::string& out, int n = 1) noexcept`
- `TERMCHART_API void append_cursor_down(std::string& out, int n = 1) noexcept`
- `TERMCHART_API void append_cursor_forward(std::string& out, int n = 1) noexcept`
- `TERMCHART_API void append_cursor_back(std::string& out, int n = 1) noexcept`
- `TERMCHART_API void append_cursor_home(std::string& out) noexcept`
- `TERMCHART_API std::string cursor_to(int row, int col) noexcept`
- `TERMCHART_API std::string cursor_home() noexcept`
- `TERMCHART_API void append_erase_to_end_of_line(std::string& out) noexcept`
- `TERMCHART_API void append_erase_line(std::string& out) noexcept`
- `TERMCHART_API void append_erase_display(std::string& out) noexcept`
- `TERMCHART_API std::string erase_line() noexcept`
- `TERMCHART_API std::string hide_cursor() noexcept`
- `TERMCHART_API std::string show_cursor() noexcept`
- `TERMCHART_API std::string enter_alt_screen() noexcept`
- `TERMCHART_API std::string exit_alt_screen() noexcept`
- `TERMCHART_API void append_move(std::string& out, int from_row, int from_col, int to_row, int to_col) noexcept`

### `term/capability_probe.hpp`

> capability_probe.hpp —— 侧探：宽度以**实测**为准（规格 1.5.8）
>
> 规范表（text_shaping/cluster_width.hpp 的规则 1–6）是"应该多宽"，而终端实际
> 给多宽才决定排版会不会错位。已有能力查询（`term/capability_query.hpp`）问的是
> "支持哪些特性"，**没有**回答"这个 emoji 到底占几格"，所以这里补一条独立通路：
>
> 把探针簇摆在已知列 → 写出去 → CPR（ESC[6n）读回光标列 → 差值即格宽。
>
> 三条工程约束：
> * 本头无 I/O 副作用：序列生成 / 应答解析 / 列差换算都是纯函数，单测可确定性
> 覆盖（含畸形应答）；真正读写由 `ProbeIo` 注入，默认实现摸 stdin/stdout，
> 测试用内存假 IO。
> * 结果**带作用域**：键 =（终端名, TERM_PROGRAM, 字体族, 字号）。换字体/换字号
> 必须重新探测——同一终端不同字体下 emoji 宽度可以不同。
> * 探测不到就返回 0（未知），**不猜**：调用方按"规范表兜底"处理，而不是拿一个
> 编造的宽度当真值（规格 6.29 的 fail-loud 取向）。

- `struct ProbeCluster`
- `struct ProbeKey`
- `struct CursorPosition`
- `struct ProbeIo`
- `class TERMCHART_API WidthProbeCache`

### `term/capability_query.hpp`

> capability_query.hpp —— DA1 / DA2 主动探测
>
> 环境变量（见 term/caps.hpp）只能"猜"，DA 是终端**自报**的能力，二者互补：
> DA1  ESC [ c     → 终端回 ESC [ ? Ps ; … c
> DA2  ESC [ > c   → 终端回 ESC [ > Ps ; … c
>
> 本模块只做两件事：生成查询序列、解析回复。真正的读写终端由 term/terminal 或
> app/ 负责——保持这里无 I/O，单测才能确定性地验证解析（含畸形输入）。

- `struct DeviceAttributes`
- `struct Da1Features`

### `term/caps.hpp`

> @concept C-08
> caps.hpp —— 终端能力探测
>
> 优先级规则见 docs/reference/terminal_capabilities.md：
> 显式环境变量 > TERM 名称 > 默认保守值。
> **纯函数**：能力探测不读写终端、不发查询序列，输入是环境变量快照 + 是否 tty。
> 因此 CI / 单元测试可以把环境变量塞进来，完全可复现。

- `enum class ImageProtocolKind : std::uint8_t`
- `struct CapEnvironment`
- `struct TerminalCaps`
- `TERMCHART_API TerminalCaps detect(const CapEnvironment& env, bool tty) noexcept`
- `TERMCHART_API TerminalCaps minimal() noexcept`
- `TERMCHART_API ColorDepth color_depth_for(const CapEnvironment& env) noexcept`
- `TERMCHART_API ImageProtocolKind image_protocol_for(const CapEnvironment& env) noexcept`
- `TERMCHART_API bool unicode_for(const CapEnvironment& env) noexcept`
- `TERMCHART_API const char* image_protocol_name(ImageProtocolKind kind) noexcept`

### `term/clipboard.hpp`

> clipboard.hpp —— OSC 52 剪贴板
>
> 写入： ESC ] 52 ; <target> ; <base64 文本> ST
> 读取： 同样发一条，但 base64 为空，终端会**回包**同样形状的序列
>
> 安全提醒：OSC 52 是否生效由终端决定——很多终端默认关闭写入，也有终端只允许
> 读取。因此本模块只生成序列，不假设它一定成功；调用方不应把剪贴板当作可靠存储。

- `enum class ClipboardTarget : char`

### `term/color_fallback.hpp`

> color_fallback.hpp —— 颜色降级（TerminalCaps → 实际可用的颜色深度）
>
> 降级**算法只有一份**，在 color/quantize（L1）：真彩 → 256 色 → 16 色 → 无色的
> 量化与最邻近匹配都在那里。本文件是 term 层的桥接：从 TerminalCaps 取出实际可用
> 的 ColorDepth，再转发给 quantize::degrade，避免"每个调用点自己判断一遍"。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `term/daemon_safe.hpp`

> daemon_safe.hpp —— 非 tty 安全模式
>
> 场景：库被 cron / systemd / CI / 管道用。此时若照常发 ANSI 序列，
> 日志里会留下 \x1b[2J 之类的噪声，而用户只会反馈"输出脏了"。
>
> 策略（与本文件同名的 docs 节点保持一致）：
> * 非 tty → 不发颜色、不进交替屏幕、不隐藏光标、不进原始模式；
> * CI 明确要求"可预期输出"时，进一步把颜色档位打到 None。

- `struct DaemonSafeSettings`
- `TERMCHART_API DaemonSafeSettings daemon_safe_for(bool tty, bool ci) noexcept`
- `TERMCHART_API TerminalCaps apply(const TerminalCaps& caps, const DaemonSafeSettings& safe) noexcept`
- `TERMCHART_API TerminalOptions apply(const TerminalOptions& options, const DaemonSafeSettings& safe) noexcept`

### `term/hyperlink.hpp`

> hyperlink.hpp —— OSC 8 超链接
>
> 序列形状（OSC 8 用 ST `ESC \` 结束，不用 BEL）：
> 打开： ESC ] 8 ; [id=<id>;]<uri> ST
> 文本
> 关闭： ESC ] 8 ; ; ST
>
> 支持的范围很广（iTerm2 / kitty / WezTerm / Windows Terminal / VTE 系），
> 不支持的终端会**原样显示** URI 与文本——因此 hyperlink() 只在明确需要时才用。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `term/mouse_mode.hpp`

> mouse_mode.hpp —— 鼠标上报开关（DECSET / DECRST）
>
> 只生成序列，不写 stdout、不改自身状态：调用方（term/terminal 或 app/）决定何时
> 打开、何时关闭，并负责在异常退出时复位（见 term/terminal 的 RAII 门面）。
>
> 模式与坐标编码是**两组独立开关**，必须分别设置：
> * 模式（9 / 1000 / 1002 / 1003）决定"什么时候上报"；
> * 编码（1005 / 1006 / 1015）决定"怎么编码坐标"。
> 默认编码是 X10 风格，坐标上限 223 列且有歧义，所以实际使用一律建议配 SGR(1006)。

- `enum class MouseMode : std::uint16_t`
- `enum class MouseEncoding : std::uint16_t`

### `term/raw_mode.hpp`

> raw_mode.hpp —— 原始模式 RAII
>
> 关键约束：**即使抛异常也必须恢复终端**。因此这里只提供 RAII 一种用法，
> 不暴露裸 enable/disable 给用户——"忘记恢复"是这类 bug 的一半来源。
> 平台差异全部在 src/term/terminal_posix.cpp / terminal_win32.cpp，头文件无 #ifdef。

- `class RawMode`

### `term/signal.hpp`

> signal.hpp —— SIGWINCH 转发给主线程
>
> 铁律：**信号处理器里只做两件事**——置 atomic 标志 + 唤醒 waker。
> 其余（重新布局、重绘、QString 那样的任何分配）一律带回主线程做。
> 违反这条的后果是" resize 时偶发死锁/堆损坏"，且不可复现。
>
> 平台差异：Windows 没有 SIGWINCH（靠 ReadConsoleInput 的 WINDOW_BUFFER_SIZE_EVENT），
> 因此本头文件导出的是"安装/卸载 resize 转发"的**抽象动作**而非具体信号。

- `TERMCHART_API bool install_resize_forwarding(Waker& waker) noexcept`
- `TERMCHART_API void uninstall_resize_forwarding() noexcept`
- `TERMCHART_API bool take_resize_flag() noexcept`
- `TERMCHART_API void simulate_resize_for_test() noexcept`

### `term/size.hpp`

> size.hpp —— 终端尺寸查询与 SIGWINCH
>
> 尺寸是"终端说了算"的外部状态：任何时候都可能变（用户拉窗口）。
> 这里只提供**查询**；真正的循环怎么响应 resize 在 app/loop.hpp，
> 信号转发走 term/signal.hpp + term/waker.hpp（绝不进 signal handler 干活）。

- `struct TerminalSize`
- `TERMCHART_API TerminalSize query_size() noexcept`
- `TERMCHART_API TerminalSize size_from_env() noexcept`

### `term/suspend.hpp`

> suspend.hpp —— 把终端控制权临时还给外部程序
>
> 翻译自 Textual 的 App.suspend()：退出交替屏幕/raw/隐藏光标/鼠标模式 →
> 执行外部命令（shell、编辑器、分页器）→ 重新进入并恢复先前状态。
> C++ 侧没有全局 App/终端单例，因此显式传入持有状态的 Terminal；这与
> term/terminal.hpp 的"唯一持有终端状态"纪律一致。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `term/terminal.hpp`

> terminal.hpp —— 终端 RAII 门面
>
> 唯一"拥有"终端状态的地方：
> * 构造时不改动任何东西，调用 enter() 才真正进入；
> * 析构（含异常栈展开）必定**按相反顺序**撤销 enter() 做过的每一件事；
> * daemon_safe.hpp 负责"非 tty 时退行为"。
>
> 平台差异全部落在 src/term/terminal_posix.cpp 与 terminal_win32.cpp：
> **本头文件没有任何 #ifdef**（违反这条就是架构泄漏）。
>
> 返回值约定：只回报"成功与否"的操作返回 Status（即 ErrorCode）；
> 需要携带值的才用 Result<T>（见 core/expected.hpp）。

- `struct TerminalOptions`
- `class Terminal`

### `term/waker.hpp`

> waker.hpp —— 跨线程唤醒原语
>
> 并发模型（docs/design/concurrency.md）：
> 单线程主循环 + select/poll。后台线程**不得**触碰任何绘制对象，
> 只能通过 app/post.hpp 投递数据，然后 notify() 唤醒主线程。
> POSIX 用 self-pipe，Windows 用手动重置 event —— 差异封在实现里，头文件无 #ifdef。

- `class Waker`

## document（L8）

### `document/block.hpp`

> block.hpp —— Document 的内容块（语义单元）
>
> 一个 Block 是 Paragraph / Heading / Code / Table / Chart 之一。Chart 块持有
> Scene（矢量 IR）——于是"图表"作为文档元素不需要 backend 认识 chart 类型，
> 这正是 backend > chart 禁止边成立的前提。

- `enum class BlockKind`
- `class Block`

### `document/document.hpp`

> document.hpp —— Document：内容块容器（structured 物种的输入）
>
> Document 是 backend/structured 的输入：它只表达语义（段落/标题/表格/图表），
> 不含任何渲染或像素决策。`to_plain_text()` 是给测试与 text 导出的最小序列化，
> 真正的 HTML/Markdown 由 backend/structured/* 负责。

- `class Document`

### `document/span.hpp`

> span.hpp —— 带样式的文本片段（Document IR 的叶）
>
> Span 是"语义文本 + 样式"，不含像素/位置信息：位置由后端或上层决定。
> header-only 值类型。

- `struct Span`

### `document/table_model.hpp`

> table_model.hpp —— 表格的语义模型（行列字符串，非像素）
>
> backend/structured 负责把它排版成 HTML/Markdown；本层只表达"表头 + 若干行"。
> header-only 值类型。

- `class TableModel`

## text_shaping（L8）

### `text_shaping/builtin/basic_shaper.hpp`

> basic_shaper.hpp —— 零依赖兜底整形器（cmap + hmtx，一比一映射）
>
> 能力边界（诚实声明）：
> * 一个码点 → 一个字形，cluster 保持原码点下标；
> * 只用 cmap 与 hmtx：没有 GSUB（连写/形态）、没有 GPOS（mark 定位/字距）；
> * 组合附加符输出为**独立字形**，advance 通常为 0，靠渲染侧的"零宽叠放"
> 落到前一格上——不是完美排版，但不会吞字；
> * RTL run 输出前整体反转（视觉顺序），cluster 保留逻辑下标。
>
> coverage = 全脚本兜底：任何插件都缺席时它必须能接住，否则终端里连
> "把字原样显示出来"都做不到。要做真的阿语连写，注册一个 coverage 覆盖
> Arabic 的插件即可（registry 按 coverage 优先级选择，兜底永远排最后）。

- `class TERMCHART_API BasicShaper final : public ITextShaper`

### `text_shaping/cluster_width.hpp`

> cluster_width.hpp —— 簇宽真值（规格 1.5.7）
>
> 终端里的显示宽度**不是** per-codepoint 的 wcwidth 之和：
> * 👨‍👩‍👧 (ZWJ 家族) 是 1 个簇、2 格，不是 6 格；
> * 🇨🇳 (两个地区旗标) 是 1 个簇、2 格，不是 4 格；
> * ❤️ (U+2764 + VS16) 是 1 个簇、emoji 呈现 → 2 格；
> * 👍🏽 (基字 + 肤色) 是 1 个簇、2 格；
> * é (e + U+0301) 是 1 个簇、1 格（组合记号宽 0）。
> 所有下游（折行、对齐、命中测试、光标定位）都必须用**簇宽**，而不是码点宽。
>
> 分层：本头是纯规则表（无状态、全 inline），实现在这里而不在 util/wcwidth.cpp
> 里，因为 `util` 是最底层公共件，不该知道"终端格"这种 L08 语义；上层要码点宽
> 时仍走 util::codepoint_width。
>
> 规则优先级（1.5.7 原文顺序，数字小者胜）：
> 1 含 ZWJ           → 2 格
> 2 两个相邻地区旗标 → 2 格
> 3 含 VS16          → 2 格
> 4 含肤色修饰符     → 2 格
> 5 其余             → 簇内基字的 wcwidth
> 6 命中缺字         → 1 格（缺字不许撑宽，否则整行错位）
> 7 运行期探测值     → 覆盖以上全部（capability_probe 的实测优先于规范表）

- `struct ClusterWidth`

### `text_shaping/core/script.hpp`

> script.hpp —— 码点 → 脚本 / 方向判定（constexpr，零数据表依赖）
>
> 用紧凑区间判断而不是查 detail/unicode 表：这里只需要"能区分方向与断行策略"
> 的粗粒度分类，逐区段 if 比 256KB 区间表更快（无 cache miss）也更小。
> 判错的代价：某个冷门文字被判成 Unknown → 走默认 LTR + 通用断行，不会崩。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `text_shaping/core/script_analyzer.hpp`

> script_analyzer.hpp —— 段落 → run 切分（方向 + 脚本）
>
> 这是"整形前的分段器"，不是完整 UBA（Unicode Bidirectional Algorithm）。
> 实现的规则足以让中英混排、中英 + 数字、简单阿语/希语段落得到正确顺序：
>
> * 强 LTR 字（拉丁/希腊/西里尔/亚美尼亚/格鲁吉亚…）→ LTR；
> * 强 RTL 字（希伯来/阿拉伯/叙利亚/塔纳/曼达）→ RTL；
> * 中性（Common/Inherited/Unknown）取**两侧最近强方向**：都是 RTL 才归 RTL；
> * 数字（Common 子集）保持 LTR——这是实务里最常见的"阿语里的 123"；
> * run 内再按 script 细分，Common/Inherited 跟随前一个非 Common 脚本。
>
> 明确不做：嵌套括号的镜像、EN/AN 优先级、显式嵌入控制符（RLE/LRE/PDF）。
> 这些都是完整 UBA 才需要的，终端里的实际收益远小于复杂度；真要支持，
> 换一个 ITextShaper/分析器插件即可。

- `struct TextRun`
- `TERMCHART_API std::vector<TextRun> analyze_runs(std::span<const char32_t> text)`
- `TERMCHART_API Direction paragraph_direction(std::span<const char32_t> text)`

### `text_shaping/core/shape_cache.hpp`

> shape_cache.hpp —— 字形序列缓存（LRU）
>
> 缓存键 = 字体链指纹 + 脚本 + 方向 + 特性位 + 码点序列。
>
> **为什么键里必须有字体指纹**：文档要求"字体释放时缓存自动失效"。靠"字体
> 释放时通知缓存"是易错的（谁负责通知？释放顺序？）；把 identity 编进键，
> 字体换了键就变了，旧条目再也命中不到，最终被 LRU 挤出——失效是**结构性的**，
> 不依赖任何一方记得清理。purge_font 只是加速收敛，不是正确性前提。
>
> 值类型用 std::vector 而不是 pmr 容器：缓存是长生命周期对象，不该被某一帧的
> arena 绑定；命中时再按调用方 resource 拷出。

- `struct CachedShape`
- `class TERMCHART_API ShapeCache`

### `text_shaping/glyph_allocator.hpp`

> glyph_allocator.hpp —— 字形输出的分配器适配
>
> 文档原本建议自造 `GlyphAllocator` 虚基类 + `void* ctx`。这里改用标准库的
> `std::pmr::memory_resource`：它已经是"带 state 的分配器抽象"，Arena 只需继承
> 它，测试可以用 `std::pmr::unsynchronized_pool_resource`，不需要再发明一层。
>
> FrameArena 是唯一自造的便利类：整形/排版按帧跑，每帧几百个字形，用栈上单调
> 缓冲避免每帧 malloc。它不实现 memory_resource，而是**持有**一个
> monotonic_buffer_resource 并把指针发出去——这样调用方拿到的仍是标准接口。

- `class TERMCHART_API FrameArena`

### `text_shaping/i_text_shaper.hpp`

> i_text_shaper.hpp —— 整形器插件契约
>
> 一个 shaper 只负责"给定一个 run（方向/脚本已定）→ 字形序列"。
> 它**不**负责：切 run（ScriptAnalyzer）、缓存（ShapeCache）、回退字体选择
> （FontSet::resolve）。这三件事在管道里各有一处，插件不能越界。
>
> 为什么返回 Result 而不是裸 ShapeOutput：整形失败是真实可发生的（字体为空、
> 内存耗尽）。文档的裸返回值会让失败退化成"空 glyphs"，调用方分不清"空文本"
> 和"整形炸了"。fail-loud 取向见 docs/design/registry.md。

- `class TERMCHART_API ITextShaper`

### `text_shaping/pipeline/shape_pipeline.hpp`

> shape_pipeline.hpp —— 整形唯一执行入口（run 内整形 / 整段整形）
>
> 文档把入口定成"传入纯净 run → 吐 GlyphInfo"。真正被上层（L11 排版、L10 画布、
> L12 图表）调用的却是**整段文本**：没人愿意先自己切 Bidi、再为每个 run 造
> ShapeInput。所以这里给两个入口，职责不重叠：
>
> shape_run  ：一个 run（方向/脚本已定）→ 选 shaper → 查缓存 → 整形 → 回写缓存；
> shape_text ：整段文本 → analyze_runs 切 run → 逐 run 走 shape_run → 归并。
>
> 归并规则（也是本文件唯一有"算法"的地方）：
> * cluster 统一抬成**整段码点下标**（run 内 cluster 是 run 局部，加 begin 偏移）；
> * 基础方向为 RTL 时**倒序拼接 run**（一级重排），run 内字形顺序由 shaper 负责；
> * missing_glyphs 逐 run 或累积。
>
> 不做的事：不选字体（FontSet 覆盖解析）、不算像素（输出是 UPEM 单位）、不换行
> （L11 的 ILineBreakPolicy）。越过这三条，整形层就会开始依赖上层策略。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `text_shaping/shaper_registry.hpp`

> shaper_registry.hpp —— 整形器注册表（与全库 registry 同构）
>
> 模型与 docs/design/registry.md 一致：
> * instance() 是 function-local static；
> * 注册的唯一安全时机是"任何整形发生之前"，freeze() 之后 add() 返回 false；
> * 内置 BasicShaper 永远在链尾且 coverage = all，保证"插件全缺也能出字"；
> * 选择顺序 = 注册顺序（先注册优先级高），不是"最后注册覆盖"。
>
> 为什么不自动静态注册：C++ 的跨 TU 静态初始化顺序不确定，sparkline 那种
> 玩法会让"basic 还没构造就有人查表"。显式 add() + freeze() 是可预测的。

- `class TERMCHART_API ShaperRegistry`

### `text_shaping/types.hpp`

> @concept C-10 C-11
> types.hpp —— L08 字符整形的公共数据类型
>
> 设计要点（与"照抄文档"的区别）：
> * 度量一律是**字体单位（UPEM）**整数，不是 float 像素。整形与输出尺寸解耦，
> 换字号不需要重新整形，字形缓存可以跨 DPI 复用。
> * 输出用 std::pmr::vector，而不是自造 GlyphAllocator 虚基类：<memory_resource>
> 是标准库现成抽象，Arena 只需继承它，测试里可用栈上 pool 资源。
> * 字形 id 用 uint16_t（TTF 上限 65535）+ 独立 font 字段，而不是把字体指针
> 塞进每个字形——回退字体混合时才不会退化成"每条字形一次指针解引用"。

- `enum class Direction : std::uint8_t`
- `enum class Script : std::uint8_t`
- `struct GlyphInfo`
- `struct ShapeInput`
- `struct ClusterInfo`
- `struct ShapeOutput`

## protocol（L9）

### `protocol/detect.hpp`

> detect.hpp —— 从环境变量探测终端支持的图像协议

- `TERMCHART_API ProtocolCaps detect_protocol_caps() noexcept`

### `protocol/fallback.hpp`

> fallback.hpp —— 图像协议降级：能力 → ProtocolKind
>
> 与 raster/auto_select 同一套思路：能力以扁平布尔传入，协议层不依赖 term/。

- `struct ProtocolCaps`
- `TERMCHART_API ProtocolKind pick_protocol(const ProtocolCaps& caps) noexcept`

### `protocol/halfblock_image.hpp`

> halfblock_image.hpp —— 真彩半块字符图像（任何 24-bit 终端可用的降级）
>
> 每格塞 2 个像素：上像素当前景、下像素当背景，字符恒为 ▀（U+2580）。
> 于是 1 格 = 1×2 像素，观感接近位图，且不需要任何图形协议。

- `class HalfBlockProtocol final : public Protocol`

### `protocol/iterm2_inline.hpp`

> iterm2_inline.hpp —— iTerm2 内联图像协议（OSC 1337）
>
> iTerm2（及其兼容终端 WezTerm 等）只认 **PNG** 负载：原始 RGBA 不会被识别，
> 因此本编码器建立在内置的 media/image/png_encode 之上。
>
> 序列形状（BEL 结束）：
> ESC ] 1337 ; File = inline=1;size=<PNG字节数>;width=<w>px;height=<h>px : <base64> BEL
>
> 与 sixel/kitty 一致，编码结果不含光标定位——放哪儿由调用方决定。

- `class Iterm2Inline final : public Protocol`

### `protocol/kitty_graphics.hpp`

> kitty_graphics.hpp —— Kitty 图形协议（ESC_G，原始 RGBA/RGB + base64 分块）

- `class KittyProtocol final : public Protocol`

### `protocol/protocol.hpp`

> protocol.hpp —— 终端图形协议抽象基类
>
> protocol/ 只负责一件事：把 termchart::core::Bitmap **编码成可写入终端的字节流**。
> 它不做布局、不移动光标、不写 stdout——定位由调用方决定。于是同一张位图可以
> 用 sixel / kitty / 半块字符三种方式表达，降级链见 fallback.hpp。
>
> 注：iTerm2 内联图像只认 PNG 负载（原始 RGBA 不被识别），其编码器
> （protocol/iterm2_inline.hpp）建立在内置的 media/image/png_encode 之上。

- `enum class ProtocolKind`
- `struct ProtocolOptions`
- `class Protocol`
- `TERMCHART_API const char* protocol_name(ProtocolKind kind) noexcept`

### `protocol/sixel.hpp`

> sixel.hpp —— DEC sixel 编码器（DCS 0;0;0q … ST）

- `class SixelProtocol final : public Protocol`

## canvas（L10）

### `canvas/canvas.hpp`

> canvas.hpp —— 浮点坐标画布 → CellBuffer
>
> 终端实时路径的中段：
> Scene →（scene_renderer）→ Canvas → to_buffer() → CellBuffer → render/renderer
>
> 与 raster/ 的分工（重要）：
> * 本文件工作在**格**粒度：一个浮点坐标落到哪一格，就写那一格；
> * 子像素（一格内 2×4 盲文点、半块上下双色）是 raster/ 的事——阶段 7 接入后
> draw_line / fill_rect 会转而调用光栅器，本文件的对外接口**不变**。
> 因此填充仍是 '█'；正交折线由 draw_polyline 按邻接方向合成 ┌┐└┘├┤┬┴┼，
> 单段 draw_line 保持 '*'（调用方显式指定字符）。

- `class Canvas`

### `canvas/clip.hpp`

> clip.hpp —— 裁剪区域（矩形与凸多边形）
>
> 两种区域：
> * 矩形：最常用。线段裁剪走精确的 Liang–Barsky；多边形裁剪走 4 个半平面。
> * **凸**多边形：逐点判定 + Sutherland–Hodgman 逐边裁剪。
>
> 非凸多边形**只支持逐点判定**：多边形裁剪会原样返回，且 supports_polygon_clip()
> 报 false。这是刻意的——Sutherland–Hodgman 对非凸裁剪区会给出看似合理实则错误
> 的结果，宁可在接口上明说，也不让调用方拿到错的形状。

- `class ClipRegion`

### `canvas/connector.hpp`

> connector.hpp —— 折线在字符网格上的三种落笔方式
>
> 字符网格的斜线只能靠 `╱` / `╲` 逐格拼，45° 附近还能看，稍有偏差就成了
> 一长串台阶（状态机的 "reset" 边、地铁图的斜向线路都是这样）。这里把"一条
> 折线怎么变成像素"从各个图里抽出来，统一提供三种分辨率：
>
> Glyph      —— 一个字符一格（`─ │ ╱ ╲`），最省空间，拐角能合成 `┌┐└┘`
> Braille    —— 2×4 盲文子像素，斜率任意都平滑，线看起来最细最直
> HalfBlock  —— 1×2 半块（`▀ ▄ █`），纵向分辨率翻倍，笔画比方块更粗
>
> 三种模式下**轴对齐段一律仍用字符**（`─` / `│` 合成拐角），只有真正的斜段
> 才进子像素层——否则一条横线会被画成一排盲文点，反而比原来更难看。

- `enum class ConnectorStyle`
- `class TERMCHART_API ConnectorLayer`

### `canvas/fill.hpp`

> fill.hpp —— 多边形扫描线填充（含纵向超采样）
>
> 扫描线思路：按**格行**推进，对每条采样线求它与多边形各边的交点，排序后按
> 奇偶规则配对成若干半开区间 [x0, x1)，区间内的格才点亮。
>
> 为什么还要超采样：字符格没有灰度，边界格"点亮与否"直接决定图形边缘的观感。
> supersample = n 时每格纵向取 n 条采样线，横向用**精确重叠长度**算覆盖比例，
> 覆盖率 >= coverage 才写入 —— 边界格因此会按实际覆盖面积决定取舍，
> 比"格中心在内就点亮"稳得多（细长三角形不会被画丢）。

- `struct Span`
- `struct FillOptions`

### `canvas/layer.hpp`

> layer.hpp —— 图层合成
>
> 终端没有 alpha 通道，但有三种**真实可用**的合成语义：
> * Overlay：只写"非空白"格（空白处露出下层）—— 等价于透明，最常用；
> * Replace：连空白格一起覆盖（"这块区域归我"）；
> * Tint   ：保留字符、统一换成给定样式（高亮 / 遮罩 / 变暗）。
>
> 空白的口径：`is_blank()`（空格且无样式）。**带样式的空格会被当作内容写入**，
> 这正是"铺底色"的用法；不想铺就用默认样式留空格。
>
> 另外提供最小重绘支持：mark_clean() 记快照，dirty_bounds() 给出与快照的差异包围盒。

- `class Layer`

### `canvas/path.hpp`

> path.hpp —— 路径对象：构建 → 展平 → 描边/填充
>
> 路径只描述几何，不绑定样式与画布：先 add_* 建好，再交给 stroke()/fill()。
> 曲线（二次/三次贝塞尔、圆）统一用**自适应细分**展平成折线，容差以格为单位
> （默认 0.25 格）：容差越小越贴合，折线也越长。
>
> 圆用四段三次贝塞尔（kappa = 0.5523）表示，而不是固定分段数的多边形 ——
> 这样细分的密度由容差决定，放大缩小时都不会出现肉眼可见的多边形棱角。

- `enum class PathVerb : std::uint8_t`
- `struct PathCommand`
- `class Path`

### `canvas/primitives.hpp`

> primitives.hpp —— 图元离散化（浮点 → 格坐标序列）
>
> 纯函数层：**只产出"要写哪些格"**，不碰 Canvas，也不决定用什么字符。
> 于是光栅器（raster/）将来可以在同一份离散结果上换字符，而图元算法不变。

- `TERMCHART_API std::vector<Point> line_points(Point from, Point to) noexcept`
- `TERMCHART_API std::vector<Point> rect_outline_points(Rect rect) noexcept`
- `TERMCHART_API std::vector<Point> circle_points(Point center, double radius) noexcept`
- `TERMCHART_API std::vector<Point> arc_points(Point center, double radius, double start, double end) noexcept`

### `canvas/scene_renderer.hpp`

> scene_renderer.hpp —— Scene → Canvas，**终端路径上的唯一桥接点**
>
> 为什么只有这一处能解释 Scene 指令：
> * vector 后端（backend/vector/*）直接消费 Scene，不经过 Canvas；
> * 终端路径必须先把矢量指令离散成格，这一层转换只应存在一份。
> 若第二个文件开始 switch Command 的类别，两份实现对同一 Scene 的解释迟早分叉。

- `TERMCHART_API void render_scene(const scene::Scene& scene, Canvas& canvas) noexcept`

### `canvas/transform.hpp`

> transform.hpp —— 2D 仿射变换（含终端字符的宽高比补偿）
>
> 约定：列向量，p' = M · [x y 1]^T，元素按行主书写
> | m00 m01 m02 |
> | m10 m11 m12 |
> |  0   0   1  |
> `then(next)` 表示"先做 this、再做 next"（等价于矩阵乘法 next·this），
> 因此链式写法与阅读顺序一致：T.translation(...).then(T.rotation(...)) 先平移后旋转。
>
> 宽高比补偿：终端字符格不是正方形，宽:高通常约 1:2。几何上的正圆直接落格会显扁，
> 所以画圆/放射布局时先用 aspect_correction() 把 y 方向压缩 1/aspect，
> 渲染出来才接近正圆。这也是本模块区别于通用线性代数的唯一一点。

- `class Transform`

## layout（L11）

### `layout/annotation.hpp`

> annotation.hpp —— 参考线、区域高亮、标注
>
> 三者都是"叠在数据之上"的辅助标记，共用 `PlotArea` 的数据 ↔ 格映射，并且一律
> **裁剪在绘图区内**（不会画到轴标签上，也不会溢出画布）。
>
> 区域高亮的语义刻意做成"只改背景色"：终端里"高亮一个区间"应当是让原有数据
> 换底色，而不是把数据涂掉。需要填充字符时才用 fill_char。

- `class Canvas`
- `enum class Orientation`
- `struct ReferenceLine`
- `struct HighlightBand`
- `struct Annotation`

### `layout/auto_margin.hpp`

> auto_margin.hpp —— 由内容反推四边留白
>
> 终端图表的留白不是美学问题，而是"标签放得下吗"的问题：y 刻度标签占左边、
> x 刻度标签占下边、标题占上边、图例占右边。把这几项**显式建模**成输入再算，
> 比在 chart 里散落一堆硬编码数字（然后每次换数据就压字）可靠得多。
>
> 口径：所有留白**向上取整到整格**（字符网格上没有半格），并保证每边至少为 padding。

- `struct MarginInputs`

### `layout/axis.hpp`

> axis.hpp —— 坐标轴绘制（左 y 轴 / 下 x 轴）：轴体 + 刻度 + 数字标签 + 轴名

- `class Canvas`
- `class Sink`

### `layout/box.hpp`

> box.hpp —— 绘图区（PlotArea）：画布留白 + 数据↔格 比例尺
>
> 一个 PlotArea 把"画布尺寸 + 四边留白 + 数据域"固化成两个 LinearScale：
> * x_scale_：数据 x → [inner.left, inner.right]
> * y_scale_：数据 y → [inner.bottom, inner.top]（注意 y 反转，格坐标向下增长）
> 于是 chart 只需 cell_of(x,y) 就能把任意数据点落到正确的格。

- `class PlotArea`

### `layout/canvas_sink.hpp`

> canvas_sink.hpp —— 把布局落笔到字符格
>
> 行为与 Sink 化之前**逐字节一致**：同一对端点、同一个字符、同一个样式，
> 调的都是同一个 Canvas 方法。它存在只是为了把 layout 的布局逻辑从
> "必须持有 Canvas"里解耦出来，好让 SceneSink 复用同一份布局。

- `class CanvasSink final : public Sink`

### `layout/chart/annotation.hpp`

> @concept C-11
> chart strategy alias —— 既有图表布局头原地降级为策略，API 与文件名零破坏。
> 通用几何算法在 layout/core/；这里是图表侧的策略入口，调用方无需改 include。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `layout/chart/auto_margin.hpp`

> @concept C-11
> chart strategy alias —— 既有图表布局头原地降级为策略，API 与文件名零破坏。
> 通用几何算法在 layout/core/；这里是图表侧的策略入口，调用方无需改 include。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `layout/chart/axis.hpp`

> @concept C-11
> chart strategy alias —— 既有图表布局头原地降级为策略，API 与文件名零破坏。
> 通用几何算法在 layout/core/；这里是图表侧的策略入口，调用方无需改 include。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `layout/chart/box.hpp`

> @concept C-11
> chart strategy alias —— 既有图表布局头原地降级为策略，API 与文件名零破坏。
> 通用几何算法在 layout/core/；这里是图表侧的策略入口，调用方无需改 include。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `layout/chart/canvas_sink.hpp`

> @concept C-11
> chart strategy alias —— 既有图表布局头原地降级为策略，API 与文件名零破坏。
> 通用几何算法在 layout/core/；这里是图表侧的策略入口，调用方无需改 include。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `layout/chart/facet.hpp`

> @concept C-11
> chart strategy alias —— 既有图表布局头原地降级为策略，API 与文件名零破坏。
> 通用几何算法在 layout/core/；这里是图表侧的策略入口，调用方无需改 include。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `layout/chart/grid.hpp`

> @concept C-11
> chart strategy alias —— 既有图表布局头原地降级为策略，API 与文件名零破坏。
> 通用几何算法在 layout/core/；这里是图表侧的策略入口，调用方无需改 include。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `layout/chart/label.hpp`

> @concept C-11
> chart strategy alias —— 既有图表布局头原地降级为策略，API 与文件名零破坏。
> 通用几何算法在 layout/core/；这里是图表侧的策略入口，调用方无需改 include。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `layout/chart/label_avoid.hpp`

> @concept C-11
> chart strategy alias —— 既有图表布局头原地降级为策略，API 与文件名零破坏。
> 通用几何算法在 layout/core/；这里是图表侧的策略入口，调用方无需改 include。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `layout/chart/layout.hpp`

> @concept C-11
> chart strategy alias —— 既有图表布局头原地降级为策略，API 与文件名零破坏。
> 通用几何算法在 layout/core/；这里是图表侧的策略入口，调用方无需改 include。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `layout/chart/legend.hpp`

> @concept C-11
> chart strategy alias —— 既有图表布局头原地降级为策略，API 与文件名零破坏。
> 通用几何算法在 layout/core/；这里是图表侧的策略入口，调用方无需改 include。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `layout/chart/reference.hpp`

> @concept C-11
> chart strategy alias —— 既有图表布局头原地降级为策略，API 与文件名零破坏。
> 通用几何算法在 layout/core/；这里是图表侧的策略入口，调用方无需改 include。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `layout/chart/sink.hpp`

> @concept C-11
> chart strategy alias —— 既有图表布局头原地降级为策略，API 与文件名零破坏。
> 通用几何算法在 layout/core/；这里是图表侧的策略入口，调用方无需改 include。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `layout/chart/title.hpp`

> @concept C-11
> chart strategy alias —— 既有图表布局头原地降级为策略，API 与文件名零破坏。
> 通用几何算法在 layout/core/；这里是图表侧的策略入口，调用方无需改 include。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `layout/core/baseline_align.hpp`

> @concept C-09
> baseline_align.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：baseline_align 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class BaselineAlignComponent final : public ::termchart::core::ComponentIdentity<BaselineAlignComponent>, public ::termchart::core::NodeHandleHolder<BaselineAlignComponent>`

### `layout/core/box_model.hpp`

> @concept C-09
> box_model.hpp —— content / padding / border / margin（规格 1.17.2 / 1.18.2，header-only）
>
> 盒模型是**唯一**做 padding/border/margin 减法的地方：容器不再各写一套，
> 10 个容器 10 处算错 1 格的问题从这里根除。全程 1/64 格定点，直到 arrange 末尾才 snap。

- `struct Edges`
- `struct BoxModel`

### `layout/core/breakpoint.hpp`

> @concept C-09
> breakpoint.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：breakpoint 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class BreakpointComponent final : public ::termchart::core::ComponentIdentity<BreakpointComponent>, public ::termchart::core::NodeHandleHolder<BreakpointComponent>`

### `layout/core/constraint.hpp`

> @concept C-09
> constraint.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：constraint 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ConstraintComponent final : public ::termchart::core::ComponentIdentity<ConstraintComponent>, public ::termchart::core::NodeHandleHolder<ConstraintComponent>`

### `layout/core/constraints.hpp`

> @concept C-09
> constraints.hpp —— 向下传的四值约束与归一化（规格 1.17.2 / 1.17.9，header-only）
>
> `Extent` 直接复用 core::CellLength（1/64 格定点 int32），不新造第二套定点定义。
> 四值约束是 A 模型的骨架：min > max 时按 CSS 归一化到 min 并记 note，**不报错**。

- `enum class LayoutNote`
- `struct Constraints`

### `layout/core/container_query.hpp`

> @concept C-09
> container_query.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：container_query 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ContainerQueryComponent final : public ::termchart::core::ComponentIdentity<ContainerQueryComponent>, public ::termchart::core::NodeHandleHolder<ContainerQueryComponent>`

### `layout/core/core_axis.hpp`

> @concept C-09
> core_axis.hpp —— 主轴/交叉轴与书写模式（规格 1.18.2，header-only）
>
> 刻意叫 core_axis 而不是 axis：`layout/axis.hpp` 已被图表坐标轴占用（L11 既有 API）。
> RTL 在这里**收口**：组件一律用 inline_start / inline_end，不各自判断方向。

- `enum class Axis`
- `enum class WritingMode`

### `layout/core/flex.hpp`

> @concept C-09
> flex.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：flex 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class FlexComponent final : public ::termchart::core::ComponentIdentity<FlexComponent>, public ::termchart::core::NodeHandleHolder<FlexComponent>`

### `layout/core/intrinsic.hpp`

> @concept C-09 C-10
> intrinsic.hpp —— 固有尺寸协议与 content_version（规格 1.17.2 / 1.17.10 / 1.17.4，header-only）
>
> 这套布局能"单遍、不迭代"的地基只有一句话：intrinsic 与约束无关，所以可以
> 在第 0 趟自下而上算好、缓存，第 1 趟只读它。颜色/主题/hover 不进缓存键；
> 约束也不进（它只进 measure 的键）。

- `struct Intrinsic`
- `struct Size`

### `layout/core/intrinsic_size.hpp`

> @concept C-09
> intrinsic_size.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：intrinsic_size 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class IntrinsicSizeComponent final : public ::termchart::core::ComponentIdentity<IntrinsicSizeComponent>, public ::termchart::core::NodeHandleHolder<IntrinsicSizeComponent>`

### `layout/core/layout_cache.hpp`

> @concept C-09
> layout_cache.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：layout_cache 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class LayoutCacheComponent final : public ::termchart::core::ComponentIdentity<LayoutCacheComponent>, public ::termchart::core::NodeHandleHolder<LayoutCacheComponent>`

### `layout/core/measure.hpp`

> @concept C-09
> measure.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：measure 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class MeasureComponent final : public ::termchart::core::ComponentIdentity<MeasureComponent>, public ::termchart::core::NodeHandleHolder<MeasureComponent>`

### `layout/core/overflow.hpp`

> @concept C-09
> overflow.hpp —— 溢出三档与 contain 剪枝（规格 1.17.8 / 1.14.1，header-only）
>
> 每个容器**显式声明**，没有"默认继承父"——继承会让"某个浮层莫名被裁"变成考古题。

- `enum class OverflowMode`
- `enum class ContainPrune`
- `enum class ContainBit : std::uint8_t`

### `layout/core/solver.hpp`

> @concept C-09
> solver.hpp —— 四趟单向求解、最大余数法、百分比与缓存（规格 1.17.1–1.17.10，header-only）
>
> 依赖图只有三条正向边：内容 → intrinsic → 尺寸 → 子件 box。没有反向边，所以
> 不需要"限轮数"，也不存在"偶尔要跑两次"。`measure` 只读自身 intrinsic 与约束，
> **不读子件**——一旦允许递归，整棵树就退化成 N 轮二次测量。
>
> 全程 1/64 格定点；余数向下传不丢；snap 只在 arrange 末尾发生一次。

- `struct LayoutNode`
- `struct PlacedBox`
- `struct LayoutFrameResult`
- `class LayoutCache`

### `layout/facet.hpp`

> facet.hpp —— 纯几何的矩形划分（facet 布局）
>
> 只做一件事：把一块矩形按 rows × cols 切成带间距的小矩形。**不建图、不画图**，
> 也不认识 chart —— 调用方拿到 Rect 列表后自己决定每格画什么（这正是分面图与
> 仪表盘拼版需要的原语，也让本文件可以被 GUI/布局层无条件复用）。
>
> 两个约定：
> * 行优先：索引 row * cols + col，facet(0,0) 在左上角；
> * 尺寸除不尽时，余数按"从左到右、从上到下"逐格 +1 分配，各格尺寸最多相差
> 一格；分配后宽度或高度不足 1 格的格子返回空矩形（w 或 h 为 0），
> 由调用方跳过 —— 不产生"看起来有其实画不下"的格子。

- `struct FacetOptions`

### `layout/grid.hpp`

> grid.hpp —— 网格线（虚线），在刻度位置铺背景参照

- `class Canvas`
- `class Sink`

### `layout/label.hpp`

> label.hpp —— 轴名标签（轴下方的 x 轴名 / 轴左侧的 y 轴名）

- `class Canvas`
- `class Sink`

### `layout/label_avoid.hpp`

> label_avoid.hpp —— 标签避让（通用实现，位于 layout 层）
>
> 为什么在 layout 而不是 graph：图模块（L13）与图表模块（L12）都要用同一套避让
> 规则，而它们只能向下依赖。把唯一实现放在 layout，上层转引即可 —— 否则同一条
> "候选位顺序 + 不相交 + 不越界"的规则会各写一份，迟早分叉。
>
> 规则（与既有 graph 侧行为完全一致，gap 默认 1 即"紧贴锚点外侧一格"）：
> * 候选顺序：右、左、上、下；
> * 候选位必须不与 occupied 中任何矩形相交（半开区间，共边不算相交），
> 且不越出左/上边界与可选的整体 bounds；
> * 全部不可用时返回首选位并置 placed = false —— 调用方应**放弃绘制**，
> 而不是硬画上去覆盖别人的内容。

- `struct LabelBox`
- `struct LabelAvoidOptions`
- `struct LabelSlot`

### `layout/layout.hpp`

> layout.hpp —— 图表布局公共类型与工具
>
> layout/ 是 stage 3 的几何层：在 canvas（格粒度画布）之上做"轴/网格/图例/标题"
> 的划分与绘制，本身不碰渲染管线（render 层更高，chart 不依赖 render）。所有
> 绘制函数直接作用于 canvas::Canvas，与未来的 GUI 平行栈共用同一套几何。

- `struct Margin`
- `enum class Side`
- `enum class HAlign`
- `enum class VAlign`
- `TERMCHART_API std::string format_tick(double value) noexcept`

### `layout/legend.hpp`

> legend.hpp —— 图例：色块 + 名称，水平排布在给定矩形内

- `class Canvas`
- `struct LegendEntry`
- `struct LegendOptions`
- `class Sink`

### `layout/metrics.hpp`

> @concept C-09 C-08
> metrics.hpp —— 度量表与跨单位族换算（规格 1.5.1 / 1.5.3）
>
> 这一层存在的唯一理由：**单位层零常数**。
> `core/unit.hpp` 里没有 8、没有 16、也没有"某台机器的 cell_px"——那些数值
> 全部来自这里。于是换一台 9×18 的终端只是换一份 `Metrics`，不需要重编。
>
> 三条硬规则：
> 1. 同族换档用 `termchart::core::len_cast`（编译期、零误差）；**跨族只能过本头**。
> 2. 跨族换算的进制是**运行期数据**，结果可能不精确：返回 `Converted`，
> 用 `exact` 显式告诉调用方"这次换算有没有丢精度"，不许静默取整。
> 3. 度量缺失（`cell_px_* == 0` / `font_px == 0`）时**不塞默认值假装知道**，
> 返回 `ErrorCode::CapabilityMissing`，由调用方降级（规格 6.29）。
>
> 本头是纯头（无虚表、无状态），跨族换算全部 inline，故登记在
> `cmake/header_only.txt`。

- `struct Metrics`
- `struct Converted`
- `struct Scaled`

### `layout/reference.hpp`

> reference.hpp —— y 轴零线参考线 + 负区底色（SymLog 等跨零轴的视觉辅助）
>
> 设计：与 PlotArea 解耦——几何（inner 矩形）与映射（Scale）分开传，因此同一个
> 实现既能服务 LinearScale，也能服务 SymLogScale（只要调用方把对应的 y_scale 传
> 进来；PlotArea 当前只内置 LinearScale，SymLog 接线是另一件事）。
>
> 默认行为完全不变：这些函数只在「数据域确实含 0 / 含负数」时才落笔，且需调用方
> 显式调用——不接就不画。零线是横向参考线（数据值 = 0 处），默认加粗（Attr::Bold）；
> 负区底色给数据 < 0 的区域铺一层背景，便于在跨零轴上识别负数区。

- `class Canvas`
- `class Sink`

### `layout/sink.hpp`

> sink.hpp —— 布局落笔的抽象出口
>
> 为什么需要这层：轴、网格、标题、图例的**布局决策**（刻度落在第几列、
> 标签怎么对齐、拐角画在哪一格）只应该有一份；但"落笔"的目标有两种：
> * canvas::Canvas —— 终端字符格；
> * Scene —— 矢量 IR（svg / pdf / 未来的交互层）。
> 之前每个 draw_xxx 都直接吃 `canvas::Canvas&`，想导 Scene 就只能把布局
> 逻辑抄一遍，两份实现对同一个刻度迟早会算出不一样的列——这正是
> `canvas/scene_renderer.hpp` 开头警告的"两份解释会分叉"。
>
> 接口刻意按**语义**命名而不是按字符：
> * put()  —— 字符艺术（角、刻度钩），只能以字符形式存在；
> * text() —— 一段文本，起点是左上格；
> * line() —— "这里有一条线"，用实线还是虚线由调用方按语义指定，
> 至于最终是 ─ 还是盲文点，交给 sink 的实现决定。

- `enum class LineStyle : std::uint8_t`
- `enum class SinkChannel : std::uint8_t`
- `class Sink`
- `class ChannelScope final`

### `layout/title.hpp`

> title.hpp —— 标题（居中/左/右对齐到给定矩形）

- `class Canvas`
- `class Sink`

## animation（L12）

### `animation/easing_dispatch.hpp`

> animation/easing_dispatch.hpp —— 缓动统一入口（§14.1"组合层"）
>
> 位置依据（style-motion-linkage 设计 v0.5 §4.1 目录落点）：animation/ 只做
> 组合，不写数学——所有曲线求值都在 math/（63 条内置 + bezier.hpp 的 8 类
> 参数化），本文件只做 variant 分发与 **[0,1] 输出钳位**（§6.2 输出口径）。
>
> EasingFn 的 9 类成员 = math::Easing（63 条）+ 8 类参数化（§6.3）。
> `Easing` → `EasingFn` 隐式构造天然成立（variant），chart::AnimationTrack
> 的 easing 字段换成 EasingFn 后旧调用点不需要改（§10 接口点 2）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `animation/stagger.hpp`

> animation/stagger.hpp —— 组内交错延迟，6 策略（§8.1）
>
> 位置依据（style-motion-linkage 设计 v0.5 §4.1 目录落点）：stagger 是 L3
> 编排层的第一个交付件；落点是把 GroupProgress 展开成组内每元素的
> ElementProgress（§8.1"落点"）。Random 策略的随机源是 M8 的确定性
> hash（同一 seed 逐位可复现，R5）。

- `enum class StaggerFrom : std::uint8_t`
- `struct Stagger`

### `animation/verbs.hpp`

> animation/verbs.hpp —— 8 个几何算子的接口占位（§7.0 / M0 交付）
>
> 位置依据（style-motion-linkage 设计 v0.5 §14.3.1）：组合层的动词文件。
> §7.0：1,028 个动画归根到底只动八种东西——clip / scale / translate / alpha /
> morph / texture / path / light；"结束判定只在算子层写 8 份"（R16）。
>
> M0 口径（§12 里程碑 M0）：本文件是**接口占位**——枚举、锚点与元数据表
> 已定；几何施加在 M1 起按算子逐个填实（scale/clip 的柱生长与线截断目前
> 由 chart/scene_animation.cpp 的既有路径承担）。占位不是空壳：元数据表
> 提供每个算子的名字与结束语义（`end_restores`），供配方表与测试消费。

- `enum class VerbOp : std::uint8_t`
- `enum class Anchor : std::uint8_t`
- `enum class Phase : std::uint8_t`
- `struct VerbOpInfo`

## chart（L12）

### `chart/animation.hpp`

> animation.hpp —— 动画的两块基本件：**配置**与**运行时状态**
>
> 为什么要把它们从 chart.hpp 里拆出来：
> * `AnimationTrack` 只是"多久、多晚、怎么缓"三个数，与 Chart 无关；
> * `AnimationState` 是这些数 + 一个累加的 elapsed，可以脱离 Chart 单独用
> （GUI 帧循环、导出脚本里自己算进度都行）；
> * Chart 只负责"按名字表持有这些状态"，不再自己拿着时钟做减法。
>
> 两套时钟口径并存且**共用同一份实现**：
> * `Chart::tick(now)`  绝对时刻（首次 tick 即起点）——暂停/续播/跳转友好；
> * `AnimationState::tick(dt)` 增量步进——帧循环天然拿到的是 dt。
> Chart 内部把 `now` 差分成 dt 再喂给状态，于是两条路算出的进度逐位一致。
>
> easing 字段（接口点 2，v0.5 §14.1）：math::Easing → animation::EasingFn。
> `Easing` 对 variant 的隐式构造天然成立，旧调用点
> `add_animation("a", 1.0, Easing::Linear)` 不需要任何改动。

- `struct AnimationTrack`
- `class AnimationState`

### `chart/cartesian/area.hpp`

> area.hpp —— 笛卡尔面积图
>
> 与折线图同构：网格 → 坐标轴+刻度 → 折线轮廓 + 向 baseline 的逐列填充 →
> 图例 → 标题。填充按"列"做（每列求出曲线高度，填 [曲线, 基线) 之间的格），
> 与格粒度画布天然对齐，也直接复用 canvas 的既有原语，不自写扫描线。
>
> 单系列：面积图的堆叠/百分比/流图变体是后续扩展（见 ROADMAP），这里只做
> 最基础的"折线到基线"一档。

- `class AreaChart final : public Chart`

### `chart/cartesian/bar_chart.hpp`

> bar_chart.hpp —— 笛卡尔柱状图（单系列，垂直柱）
>
> 与 LineChart 同构：网格 → 轴 → 从基线起按值填充竖条（█）→ 图例 → 标题。
> 分组/堆叠在多系列场景才需要，作为后续扩展（见 ROADMAP）。

- `class BarChart final : public Chart`

### `chart/cartesian/boxplot.hpp`

> boxplot.hpp —— 箱线图：五数概括 + 须 + 离群点
>
> 终端字符化策略：箱体（q1–q3）画成 █ 实心块，中位线用 ─ 覆盖箱体中行，
> 上下须是 │ 竖线、须端帽是 ─ 短横，离群点用 ○ 单字符。输入直接接受
> 五数概括（min/q1/med/q3/max），不在 chart 层重复实现分位数算法；
> 违反 lo≤q1≤med≤q3≤hi 的组整体剔除。

- `class BoxPlotChart final : public Chart`

### `chart/cartesian/bubble.hpp`

> bubble.hpp —— 气泡图：散点 + 第三维（半径）
>
> 终端字符化策略：终端格没有"面积"可缩放，第三维用**点阵符号的大小阶梯**
> 表达——r 归一化到 [rmin, rmax] 后取 · → • → ● 三档，越大越显眼；
> 全体同值时取中档（此时第三维不携带信息）。

- `class BubbleChart final : public Chart`

### `chart/cartesian/bullet.hpp`

> bullet.hpp —— 子弹图：每行一条水平刻度条，定性背景带 + 实心度量条 + 目标竖线。
>
> 终端字符化策略：背景带用 ░▒▓ 三档明暗区分定性区间，度量值用 █ 实心条，目标用 │ 竖线，
> 全部信息靠字符明暗与位置表达，不依赖颜色。

- `class BulletChart final : public Chart`

### `chart/cartesian/candlestick.hpp`

> candlestick.hpp —— K 线图：OHLC → 实体 + 影线
>
> 终端字符化策略：开盘-收盘区间画成 █ 实体块（涨/跌分色），最高-最低画成
> │ 影线（先画影线再画实体，实体自然覆盖中段）；开盘=收盘（十字星）时实体
> 退化为单行 ─。x 轴是 K 线序号（第 i 根），不是连续数值。

- `class CandlestickChart final : public Chart`

### `chart/cartesian/contour.hpp`

> contour.hpp —— 等高线：标量场 → marching squares
>
> 终端字符化策略：对每条等值线跑 marching squares 提取折线段，段画成 · 连线
> （draw_line 自带裁剪与取整）。场按**行**给定且 row 0 = 最上 = ymax；等值线
> 级数缺省自动取值域内均分（不含端点），也可显式指定。

- `class ContourChart final : public Chart`

### `chart/cartesian/dumbbell.hpp`

> dumbbell.hpp —— 哑铃图：每行一个类别，同一行内两个数值之间用"线段 + 两端实心点"呈现差异。
>
> 终端字符化策略：行内差异用 • 连线、● 标两端值，一行一类别，不依赖颜色也能读出差距。

- `class DumbbellChart final : public Chart`

### `chart/cartesian/errorbar.hpp`

> errorbar.hpp —— 误差棒：中心点 + 不对称误差区间
>
> 终端字符化策略：数据点画 ●，y 误差区间是 │ 竖线 + ─ 端帽，x 误差区间是
> ─ 横线 + │ 端帽；误差上下界支持不对称（lo/hi 独立给定，lo>hi 自动交换）。

- `class ErrorBarChart final : public Chart`

### `chart/cartesian/gantt.hpp`

> gantt.hpp —— 甘特图：任务时间条 + 行标签
>
> 终端字符化策略：每个任务占一行，时间条是按 [start, end] 落在时间轴上的
> █ 条带（行内垂直居中）；行标签写在左侧留白里（按码点截断，不撕裂 UTF-8），
> 行间只画垂直时间网格线（横向网格线对任务行没有意义）。

- `class GanttChart final : public Chart`

### `chart/cartesian/heatmap.hpp`

> heatmap.hpp —— 笛卡尔热力图（二维点集 → 网格 → 计数 → 连续色表着色）
>
> 与"矩阵热力图"不同：输入是**散点坐标**而非规整矩阵，因此要先落到一个网格
> （由数据范围与单元边长决定），统计每格点数，再把计数归一化后用连续色表上色。
> 密度同时由"字符"与"颜色"两条通道编码——单一字符表达不了连续量，单一颜色在
> 低对比终端上也可能不可读；两者叠加才既可见又可比。
>
> 网格**先算后画**：先把所有点落格得到计数矩阵（索引一律 clamp，绝不出现负索引
> 折回），再把非空格画进画布、并对每个格矩形与内框求交做边界裁剪。

- `class HeatmapChart final : public Chart`

### `chart/cartesian/hist.hpp`

> hist.hpp —— 笛卡尔直方图（原始样本 → 自动分箱 → 柱）
>
> 与柱状图同构，但输入是**未聚合的原始样本**：先自动分箱并统计每箱频数，再按箱
> 画柱。分箱规则内建而非由调用方给定，是因为"箱数该随样本量增长"本身就是直方图
> 的语义（样本越多、分辨率应越细）；调用方仍可用 set_bins 覆盖。分箱结果通过
> bin_edges()/bin_counts() 暴露，便于测试与上层复用（例如叠加密度曲线）。

- `class HistChart final : public Chart`

### `chart/cartesian/line_chart.hpp`

> line_chart.hpp —— 笛卡尔折线图
>
> 把若干 Series 画进 Canvas：网格 → 坐标轴+刻度 → 折线（含数据点标记）→
> 图例 → 标题。域可自动按数据范围 + 5% 留白 + nice 对齐（scale::nice_domain）。

- `class LineChart final : public Chart`

### `chart/cartesian/mosaic.hpp`

> mosaic.hpp —— 马赛克（marimekko）：列宽∝第一变量边际、列内高度∝第二变量占比。
>
> 终端字符化策略：列内自下而上按行类别堆叠 █ 色块，列边界画 │ 分隔，
> 边际与条件分布同时靠"宽"与"高"两条几何通道编码，无需坐标轴即可比较。

- `class MosaicChart final : public Chart`

### `chart/cartesian/parallel.hpp`

> parallel.hpp —— 平行坐标：每个维度一条竖轴均分画布宽，每条观测跨轴连成折线。
>
> 终端字符化策略：各维独立 min-max 归一化到竖轴后逐段画 • 折线（颜色按观测轮换），
> 高维相关模式在二维终端上靠"线的走向"直接可读。

- `class ParallelChart final : public Chart`

### `chart/cartesian/qq.hpp`

> qq.hpp —— QQ 图：样本分位数对理论正态分位数逐点落格，附参考线判断正态性。
>
> 终端字符化策略：x 轴为理论正态分位数（Acklam 逆逼近），y 轴为排序样本值，
> 点用 ●，参考线 y=μ+σx 用 •；点贴线即正态，弯曲形态即偏差方向。

- `class QQChart final : public Chart`

### `chart/cartesian/ridgeline.hpp`

> ridgeline.hpp —— 山脊图：多组分布按行堆叠，密度轮廓用块条填充，行间部分重叠成"山脊"。
>
> 终端字符化策略：每组密度归一化后按列填充实心块（顶部分数行用下八分块），
> 后画的行覆盖先画的，天然形成前后遮挡的山脊观感。

- `class RidgelineChart final : public Chart`

### `chart/cartesian/scatter_chart.hpp`

> scatter_chart.hpp —— 散点图（可选气泡权重）
>
> 与折线图的唯一区别：**不连线**，每个点独立标记。点可以带"权重"（气泡图）：
> 权重被归一化后映射到四档标记字符（· ○ ● ◉），而不是浮点半径 —— 字符网格上
> 画不出真正的半径，硬做只会得到看起来随机的大小。

- `class ScatterChart final : public Chart`

### `chart/cartesian/sparkline.hpp`

> sparkline.hpp —— 迷你图：单行趋势线，逐列取下八分块 ▁▂▃…█。
>
> 终端字符化策略：min-max 归一化到 0..8 后逐列取下八分块字符，一行即成图，
> 可直接嵌进状态栏或表格行；末列可选 ● 标出最新值。

- `class SparklineChart final : public Chart`

### `chart/cartesian/step.hpp`

> step.hpp —— 笛卡尔阶梯图
>
> 与折线图同构，唯一区别是相邻点之间不直连，而走"横—竖—横"台阶：数据在采样
> 区间内保持某一档（前一档/后一档/中点换档），而不是线性过渡。适合表达离散
> 状态、累计量台阶、保持型信号等。三档语义见下面的 Where。

- `class StepChart final : public Chart`

### `chart/cartesian/streamgraph.hpp`

> streamgraph.hpp —— 流图：多层序列围绕居中基线上下堆叠，形成"流动的河"。
>
> 终端字符化策略：逐列从基线向上/向下堆叠各层，用 █ 实心块按层着色；
> 基线可选 silhouette（对称居中）或 wiggle（最小摆动），x 轴是观测序号。

- `class StreamgraphChart final : public Chart`

### `chart/cartesian/violin.hpp`

> violin.hpp —— 小提琴图：核密度轮廓
>
> 终端字符化策略：每组样本先做高斯核密度估计（Silverman 带宽），再沿 y 方向
> 切成若干水平带，每带的密度映射为**以组中线为轴的对称 █ 条带宽度**——
> 密度越高条带越宽，轮廓自然呈小提琴形；中位数画 ─。

- `class ViolinChart final : public Chart`

### `chart/cartesian/waterfall.hpp`

> waterfall.hpp —— 瀑布图：顺序增量/减量 + 小计
>
> 终端字符化策略：每段是**从累计基线画到新累计值**的 █ 柱（增/减/小计三色
> 区分语义，这是瀑布图区别于普通柱状图的关键）；相邻柱之间在上一段结束的
> 累计高度画 ─ 连接线，视觉上串起"流水"。x 轴是条目序号。

- `class WaterfallChart final : public Chart`

### `chart/chart.hpp`

> chart.hpp —— Chart 抽象基类
>
> chart/ 是 stage 3 的顶点：把数据系列 + 比例尺 + layout 拼成可见图表，画进
> canvas::Canvas。**不碰 render 层**（架构禁止边），于是未来 to_document()
> 通道独立存在。绘制上下文见 context.hpp。

- `class Scene`
- `class Sink`
- `void data_bounds(const std::vector<Series>& series, double& xmin, double& xmax, double& ymin, double& ymax)`
- `layout::PlotArea make_area(canvas::Canvas& canvas, const layout::Margin& margin, double xmin, double xmax, double ymin, double ymax, bool auto_domain, bool include_zero, std::optional<scale::Domain> y_override = std::nullopt)`
- `layout::PlotArea make_area(std::uint32_t width, std::uint32_t height, const layout::Margin& margin, double xmin, double xmax, double ymin, double ymax, bool auto_domain, bool include_zero, std::optional<scale::Domain> y_override = std::nullopt)`
- `void draw_legend_for(canvas::Canvas& canvas, const std::vector<Series>& series, const layout::PlotArea& area, bool show)`
- `void draw_legend_for(layout::Sink& sink, const std::vector<Series>& series, const layout::PlotArea& area, bool show)`
- `void draw_title_for(canvas::Canvas& canvas, std::string_view title, const layout::PlotArea& area)`
- `void draw_title_for(layout::Sink& sink, std::string_view title, const layout::PlotArea& area)`
- `void plot_line(layout::Sink& sink, Point a, Point b, char32_t cp, const Style& style)`
- `void plot_fill(layout::Sink& sink, const Rect& rect, char32_t cp, const Style& style)`
- `struct GroupProgress`
- `class Chart`

### `chart/context.hpp`

> context.hpp —— 图表绘制上下文（DrawContext）
>
> 从 `chart.hpp` 独立出来（一个上下文、一个基类、一个系列类型，各自成文件）：
> 上下文描述"这一次绘制用什么开关和样式"，与 `Chart` 基类解耦后，GUI 侧与
> 文档导出路径可以构造自己的上下文（例如不画轴、不画标题、只用网格），
> 而不必继承或伪造一个 Chart。
>
> 所有开关默认与既有行为一致（全开），因此老调用点只需 `DrawContext{canvas}`。

- `struct SceneOptions`
- `struct DrawContext : SceneOptions`

### `chart/dataset.hpp`

> dataset.hpp —— 数据集（系列集合 + 轴名 + 范围查询）
>
> `Dataset` 是"画图前的那份数据"：若干具名系列 + 两个轴名，并提供图表需要的
> 范围查询（自动定义域、是否含零）。它**不认识画布**，因此 GUI 侧、导出路径与
> 未来的 DSL 都能复用它作为中间表示 —— 这也是它独立成文件（而不是塞进 chart.hpp）
> 的原因。

- `struct DataRange`
- `class Dataset`

### `chart/financial/depth.hpp`

> depth.hpp —— 深度图（订单簿买卖两侧阶梯填充）
>
> 字符化策略：买盘（bid）与卖盘（ask）各自按 (price, qty) 画阶梯，
> 阶梯线下方到量基线之间填 ░，两侧同框、以中间价自然分界。

- `struct DepthOptions`
- `class DepthChart final : public Chart`

### `chart/financial/drawdown.hpp`

> drawdown.hpp —— 回撤图（水下曲线）
>
> 字符化策略：回撤线 '•' 逐点落格，线与 0 基线之间铺 '░'（水下填充）。
> 统计口径：dd_i = p_i / peak_i - 1（peak_i 为前缀最大价），恒 ≤ 0；y 域
> [min dd, 0]。非有限价格剔除，剩余不足 1 个不绘制。

- `struct DrawdownOptions`
- `class DrawdownChart final : public Chart`

### `chart/financial/indicators.hpp`

> indicators.hpp —— 金融技术指标（纯函数，与图表绘制解耦）
>
> 输入约定：收盘价序列按时间升序；所有函数输出长度与输入一致，头部不足窗口处
> 及非有限输入处填 NaN。本模块只做数值计算，不画任何东西——叠加到 candlestick
> 等图上的渲染由调用方负责。计算依赖 math::mean / math::stddev，未引入新依赖。

- `struct BollingerBands`
- `struct Macd`

### `chart/financial/kagi.hpp`

> kagi.hpp —— 卡吉图（转折摆动列，粗细表强弱）
>
> 字符化策略：按反转阈值抽出 zigzag 摆动，每个摆动占一列：竖段用
> ┃（阳：超过前一同向极值）/ │（阴），转折位用 ─ 连到下一列。
> reversal<=0 时自动取全距 5%。

- `struct KagiOptions`
- `class KagiChart final : public Chart`

### `chart/financial/point_figure.hpp`

> point_figure.hpp —— 点数图（Point & Figure）
>
> 字符化策略：价格按 box_size 量化为格档，X 列（上行情）落 'X'、O 列（下行
> 情落 'O'，每档一格、沿列纵向堆叠；方向反转需回调 reversal 格（默认 3）。
> 统计口径：box = floor(p/box_size)；上行列只抬顶、下行列只沉底；box_size
> ≤ 0 时取全距/10，全距为 0 或价格不足 2 个不绘制。列的 top/bottom 以格档
> 号给出（top ≥ bottom，单档列为 top == bottom）。

- `struct PointFigureOptions`
- `struct PfColumn`
- `class PointFigureChart final : public Chart`

### `chart/financial/renko.hpp`

> renko.hpp —— 砖形图（固定砖值的价格阶梯）
>
> 字符化策略：价格每越过一档 brick_size 生成一块砖，升砖绿、降砖红，
> 每砖 2 格宽 █、沿时间轴逐格右移并上下阶梯。brick_size<=0 时取全距/10。

- `struct RenkoOptions`
- `class RenkoChart final : public Chart`

### `chart/financial/volume.hpp`

> volume.hpp —— 成交量图（基线起柱，方向色）
>
> 字符化策略：每根柱占一个槽位、从量基线起填 █，高度 ∝ 成交量；
> 方向表（涨/跌）存在时分别用 up/down 色，缺省用中性灰。

- `struct VolumeOptions`
- `class VolumeChart final : public Chart`

### `chart/financial/yield_curve.hpp`

> yield_curve.hpp —— 收益率曲线（到期期限 → 收益率）
>
> 字符化策略：点间以 '•' 连线、每个观测点落 '●'；x = 到期期限（绘制前按
> 升序重排，重复期限取首见），y = 收益率。非有限观测剔除。

- `struct YieldCurveOptions`
- `class YieldCurveChart final : public Chart`

### `chart/flow/funnel.hpp`

> funnel.hpp —— 漏斗图（逐段居中横条）
>
> 字符化策略：每个阶段占一行，条宽 ∝ value / 最大值、水平居中，填 █；
> 行首画名称文本（可选附值）。无轴，纯条 + 文本。

- `struct FunnelStage`
- `struct FunnelOptions`
- `class FunnelChart final : public Chart`

### `chart/flow/stream.hpp`

> stream.hpp —— 流向图（ThemeRiver 语义）
>
> 规格里本文件是"转发 cartesian/streamgraph"的同层语义包装；但
> cartesian/streamgraph 属另一工作包且尚未落地，为不让本包空转，
> 这里先自给堆叠算法（各列按占比从基线向另一侧堆叠 █），待
> cartesian/streamgraph 落地后可改回纯转发。布局不依赖 graph/。

- `struct StreamOptions`
- `class StreamChart final : public Chart`

### `chart/geo/choropleth.hpp`

> choropleth.hpp —— 分级统计图（示意地图级别）
>
> **精度立场**：区域由调用方给定的**字符格集合**表达，不做真实地理投影、
> 不读取边界数据。格粒度轮廓有台阶是终端字符网格的固有限制，**不做假
> 精度**；本图只负责"值 → 分级色"这一步。分级：把区域值域均分成 bins
> 档，值越高灰阶越深（256 色灰阶段 232..255）。

- `struct GeoRegion`
- `struct ChoroplethOptions`
- `class Choropleth final : public Chart`

### `chart/geo/dot_density.hpp`

> dot_density.hpp —— 点密度（示意地图级别）
>
> **精度立场**：点只落在调用方给定的区域格集合内，不做真实投影、不做
> 随机抖动（确定性优先），**不做假精度**。每 unit 单位数值画一个点
> （'•'），一格至多一个点；点数超出格数时截断到格数。

- `struct DotDensityRegion`
- `struct DotDensityOptions`
- `class DotDensity final : public Chart`

### `chart/geo/geo_map.hpp`

> chart/geo/geo_map.hpp —— 真地图图种（GeoJSON + 投影 + 区域着色）
>
> 区别于 Choropleth：
> * Choropleth：调用方给字符格集合（cells）+ 值，本库只画"值 → 颜色"。
> * GeoMap：本库读 GeoJSON → 经纬度多边形 → 投影 → 字符格画多边形 + 按值着色。
>
> 设计选择：
> * 输入：assets/maps/*.json（GeoJSON FeatureCollection）+ 一组 "feature_id → value"
> 映射（默认按 properties.name 匹配）；feature_id 与 name 都不匹配时该多边形灰显。
> * 投影：等距矩形（默认）/ Mercator / 正射 / 兰勃特 —— enum 切换。
> * 输出有三条，分辨率从低到高（共用同一份投影几何，不重复实现投影）：
> 1. to_scene(...)         —— 矢量描边（StrokeOp），经 scene_renderer 落成字符图（最低清）
> 2. rasterize(cols, rows) —— 子像素栅格化：盲文 2×4 / 象限 2×2 / 半块 1×2，
> 逐格保留分级色（一次出图即有 8× 分辨率与颜色）
> 3. render_bitmap(w, h)   —— 真彩色位图任意像素尺寸（GUI / PNG / sixel 的数据源）
> 高分辨率仍走 rasterize / render_bitmap：地图是"经纬度 ↔ 目标网格"的强契约，
> 归一化坐标会丢掉栅格化时的子像素归属。

- `enum class GeoProjection : std::uint8_t`
- `struct GeoMapOptions`
- `enum class GeoRasterStyle : std::uint8_t`
- `struct GeoRasterOptions`
- `struct GeoBitmapOptions`
- `class GeoMap final : public Chart`

### `chart/geo/hexbin.hpp`

> hexbin.hpp —— 六边形分箱（示意地图级别）
>
> **精度立场**：偏移网格近似六边形铺排（奇数行右移半径一半），不是几何
> 精确的正六边形，也不做真实投影，**不做假精度**。输入点 (x, y) 落进最近
> 的六边形桶，桶内计数再按 bins 档分级着色（计数越多越深）。

- `struct HexbinOptions`
- `class Hexbin final : public Chart`

### `chart/geo/tile_grid.hpp`

> tile_grid.hpp —— 瓦片网格（示意地图级别）
>
> **精度立场**：每个区域一个瓦片（1 格），不做真实地理投影，**不做假
> 精度**——这是"一个区域一格"的示意图（类似 tile grid map），不适合
> 面积/形状读数。瓦片字符取区域名的首簇（空名用 █），颜色按值分级
> （灰阶 232..255，值越高越深）。

- `struct GeoTile`
- `struct TileGridOptions`
- `class TileGrid final : public Chart`

### `chart/hierarchical/dendrogram.hpp`

> dendrogram.hpp —— 树状图（叶均布底线、父节点横杠连接）
>
> 字符化策略：叶子沿底线均布并画 ●，父节点 x = 子节点均值、row = 深度，
> 连接件用 ─（横杠）与 │（垂线）拼 U 形。布局自给（chart > graph 禁止边）。

- `struct DendrogramOptions`
- `class Dendrogram final : public Chart`

### `chart/hierarchical/icicle.hpp`

> icicle.hpp —— 冰柱图（每层一行、宽度 ∝ value 的嵌套分段）
>
> 字符化策略：深度 → 行（自上而下一层一行），子节点按 value 比例分割父节点
> 的水平区间；每段填 █，段宽 ≥2 时段首放名称首字符。布局自给（chart > graph
> 禁止边）。

- `struct IcicleOptions`
- `class Icicle final : public Chart`

### `chart/hierarchical/node.hpp`

> node.hpp —— hierarchical/ 共享的树节点与布局辅助（自给，不依赖 graph/）
>
> chart 是 L12、graph 是 L13，`chart > graph` 是禁止边（cmake/TermchartModules.cmake），
> 因此层次图的数据输入（HierNode）与"聚合 / 配色 / 首码点"等小工具都在这里自给，
> 不 include graph/ 的任何布局器。规格表（结构.md 附二）只列了 6 个图种头，
> 本文件是为避免 6 处重复而增设的子目录内共享头，随 6 个图种一起交付。

- `struct HierNode`
- `TERMCHART_API double aggregate_values(HierNode& node)`
- `TERMCHART_API Color hier_palette(std::size_t branch) noexcept`
- `TERMCHART_API void assign_colors(HierNode& node, std::size_t branch = 0, std::size_t depth = 0)`
- `TERMCHART_API char32_t first_codepoint(const std::string& text)`

### `chart/hierarchical/pack.hpp`

> pack.hpp —— 圆堆积（bubble pack）
>
> 字符化策略：半径 ∝ √value 的圆，行式贪心排布（放不下换行）；圆周用 ●
> 描边、内部填 ·，半径足够时圆心放名称首字符。布局自给（chart > graph 禁止边）。

- `struct PackOptions`
- `class PackChart final : public Chart`

### `chart/hierarchical/sunburst.hpp`

> sunburst.hpp —— 旭日图（径向环 + 角向扇区）
>
> 字符化策略：极坐标逐格采样——修正终端 1:2 宽高比后，环号 = 深度、
> 角向按聚合 value 比例分扇区，命中的格填 █。布局自给（同 treemap 的理由，
> chart > graph 是禁止边）。

- `struct SunburstOptions`
- `class Sunburst final : public Chart`

### `chart/hierarchical/tree_view.hpp`

> tree_view.hpp —— 树形视图（缩进树）
>
> 字符化策略：一行一节点，├─ / └─ / │ 缩进前缀 + 名称文本（可选后缀值），
> 纯文本绘制走 draw_text，超出画布由裁剪兜底。布局自给（chart > graph 禁止边）。

- `struct TreeViewOptions`
- `class TreeView final : public Chart`

### `chart/hierarchical/treemap.hpp`

> treemap.hpp —— 树图（矩形切片）
>
> 字符化策略：slice-and-dice 递归切片，面积 ∝ 聚合 value（沿较长边切分，
> 让格子尽量偏方）；叶子格块填 █，块足够大时在左上角放名称首字符。
> 布局自给：chart 是 L12、graph 是 L13 且 `chart > graph` 为禁止边，
> 层次布局由本文件内 ~30 行递归完成，不 include graph/。

- `struct TreemapOptions`
- `class Treemap final : public Chart`

### `chart/hit_region.hpp`

> hit_region.hpp —— 通用命中区域（chart → interaction 的唯一契约）
>
> 交互层要能判断"点到了哪个图元"，但不能认识任何具体图表类型。解决办法：
> chart 侧登记若干 HitRegion（形状 + 几何 + **不透明 payload id**），交互层只
> 按形状做几何判定并回报 id。于是 interaction 不需要 switch 图表名——这正是
> ROADMAP 约束"hit_test 只 switch HitRegion::Shape，禁图表名"的落点。

- `enum class HitShape`
- `class HitRegion`

### `chart/indicator/gauge_kpi.hpp`

> gauge_kpi.hpp —— KPI 卡片：紧凑数字面板
>
> 卡片 = 边框 + 标签（上）+ 主值（中）+ 变化量（下，▲/▼）。
> 主值是**预格式化文本**——数字格式化策略（千分位、单位缩写）留给调用方，
> 库不替用户做决定。与 progress_ring 的分工：KPI 强调"读数"，不做弧形。

- `struct GaugeKpiOptions`
- `class GaugeKpi final : public Chart`

### `chart/indicator/progress_ring.hpp`

> progress_ring.hpp —— 进度环：单值环形
>
> **与 text/progress 的区分**（规格注明，勿混）：本图是**单值环形**读数
> （圆弧从顶部顺时针扫过 fraction 圈），text/progress 是横向条形组。
> 环在字符格粒度上用椭圆采样近似，格粒度有台阶，**不做假精度**。

- `struct ProgressRingOptions`
- `class ProgressRing final : public Chart`

### `chart/indicator/star_rating.hpp`

> star_rating.hpp —— 星级评分
>
> 满星 ★ / 半星 ◐（评分四舍五入到半星）/ 空星 ☆，一行排开。
> 评分收敛到 [0, max_stars]，非有限按 0。

- `struct StarRatingOptions`
- `class StarRating final : public Chart`

### `chart/indicator/status_light.hpp`

> status_light.hpp —— 状态灯
>
> 一个 ● 按状态着色（Ok 绿 / Warning 黄 / Error 红 / Unknown 灰），
> 可带标签。是全部 indicator 里最轻的读数件：一格即语义。

- `enum class LightState : std::uint8_t`
- `struct StatusLightOptions`
- `class StatusLight final : public Chart`

### `chart/indicator/thermometer.hpp`

> thermometer.hpp —— 温度计
>
> 竖管 + 底部球泡 + 右侧刻度。液柱高度按 (value - vmin) / (vmax - vmin)
> 线性映射，液色随填充比例分档（青→绿→黄→红）。值收敛到域内，非有限
> 值只画空管不画液柱，不崩溃。

- `struct ThermometerOptions`
- `class Thermometer final : public Chart`

### `chart/polar/donut.hpp`

> donut.hpp —— 环形图（带中心孔的饼图）
>
> 字符化策略：在饼图的格粒度解析填充上加一道**环带判定**——归一化半径
> rnorm ≤ 1（外缘）且 rnorm ≥ hole_ratio（内孔）的格才落笔；内孔刻意留空，
> 中心读数与背景因此可见。扇区仍用专属字符阶梯区分（█▓▒░■●▲◆○ 循环），
> 角度约定与 pie 一致（start_angle 度、clockwise 扫角）。

- `struct DonutOptions`
- `class DonutChart final : public Chart`

### `chart/polar/gauge.hpp`

> gauge.hpp —— 仪表盘（弧形刻度带 + 指针，含刻度）
>
> 字符化策略：弧 = 沿数学角**按角度采样**落格（与 canvas::arc_points 同法，
> 步长约每周 4·(rx+ry) 格保证连续；格粒度下必有台阶，不做假精度）。弧体用
> '●'，主刻度用 '+' 压在弧体与内侧（rnorm 0.88）两处，指针是从圆心到
> rnorm 0.72 的 DDA 线段（'*'），圆心一粒 '●' 作轴帽。数值域 [value_min,
> value_max] 线性映射到 [start_angle, end_angle] 的顺时针扫角（默认 225°→
> -45°，即经典 270° 开口朝下的表盘）。

- `struct GaugeOptions`
- `class GaugeChart final : public Chart`

### `chart/polar/pie.hpp`

> pie.hpp —— 饼图
>
> 字符化策略：圆盘 = 绘图区内切椭圆的**格粒度解析填充**——逐格算归一化半径
> （≤ 1 才落笔），与 graph/shape 的 Ellipse 同一哲学：曲线在格粒度下必然有台阶，
> 不做假精度。扇区不依赖颜色区分（单色终端仍可读）：每个扇区从阶梯表取**专属
> 填充字符**（█▓▒░■●▲◆○ 循环），扇区边界即字符边界。角度从 start_angle（度，
> 数学方向，90 = 正上）起按 clockwise 方向扫过，格的归属角 = 起始方向起扫过的角。

- `struct PieOptions`
- `class PieChart final : public Chart`

### `chart/polar/polar_bar.hpp`

> polar_bar.hpp —— 极坐标柱状图（圆形排布的径向柱）
>
> 字符化策略：柱 = 角域 × 半径域的格粒度解析填充——格落在第 i 个槽位
> （等角 2π/n 的中央 bar_width 比例）且 rnorm ≤ value_i/vmax 才写 '█'，
> 与 graph/shape 的椭圆同一哲学：格粒度下必有台阶，不做假精度。参考环
> （0.25/0.5/0.75/1.0 半径）与槽位射线用 '·' 沿角度采样画（DrawContext::
> draw_grid 开关控制）；没有直角坐标轴，DrawContext::draw_axes 被忽略。

- `struct PolarBarOptions`
- `class PolarBarChart final : public Chart`

### `chart/polar/polar_heat.hpp`

> polar_heat.hpp —— 极坐标热力图（角向 × 径向分箱的密度上色）
>
> 字符化策略：把 (角度°, 半径) 点落入 angle_bins × radial_bins 的极坐标分箱，
> 填充仍是格粒度解析判定——格落在盘内（rnorm ≤ 1）即按其归属角/环查计数；
> 无数据的格留空（保留参考环），有数据的格用 4 级阴影字符（░▒▓█，计数越多
> 越实，最低档非空格以便与"无数据"区分）+ colormap 颜色。参考环/槽位射线
> 用 '·'（DrawContext::draw_grid 开关）；色标画在内框上方（沿用笛卡尔
> heatmap 的做法）。

- `struct PolarHeatOptions`
- `class PolarHeatChart final : public Chart`

### `chart/polar/polar_line.hpp`

> polar_line.hpp —— 极坐标折线（角度 × 半径的数据序列连成线）
>
> 字符化策略：数据点 (角度°, 半径) 先映射到格坐标（角度从 start_angle 起沿
> clockwise 方向扫、半径除以 rmax 归一化成 rnorm），相邻点之间走 DDA 线段
> 离散（canvas::line_points）写 '•'，数据点本身压 '●'；外圈参考环用 '·'
> 沿角度采样（DrawContext::draw_grid 开关）。格粒度下线必有台阶，不做假精度。

- `struct PolarLineOptions`
- `class PolarLineChart final : public Chart`

### `chart/polar/radar.hpp`

> radar.hpp —— 雷达图（多轴蛛网 + 数据多边形）
>
> 字符化策略：蛛网的射线与环全部走 DDA 线段离散（canvas::line_points，与
> graph/shape 六边形同法）——**环是缩小的多边形**（连接各轴在 1/3、2/3、1
> 半径处的点），不是圆；数据多边形用 '•' 描边、'●' 标顶点，蛛网用 '·'，
> 三种字符互不相同，单色终端也能分层读。轴标签画在外顶点外推 1.15 半径处
> （越界由 canvas 裁剪）。DrawContext::draw_grid 关掉时不画蛛网。

- `struct RadarOptions`
- `class RadarChart final : public Chart`

### `chart/polar/rose.hpp`

> rose.hpp —— 南丁格尔玫瑰（等角扇区，半径编码数值）
>
> 字符化策略：与饼图同款的格粒度解析填充，差别在半径——各扇区等角（2π/n），
> 扇区 i 的落笔判据是 rnorm ≤ value_i / vmax（半径 ∝ 数值，面积夸大是本图种
> 的表达意图）。扇区用专属字符阶梯（█▓▒░■●▲◆○ 循环）+ 调色板色区分；
> DrawContext::draw_grid 关掉时连外圈参考环也不画。

- `struct RoseOptions`
- `class RoseChart final : public Chart`

### `chart/registry.hpp`

> registry.hpp —— 图表注册表（RAII 友好、构造期冻结）
>
> 与 RasterRegistry 同一套契约：instance() 是 function-local static，构造后只读。
> 注册的是工厂而非原型，避免 clone 语义；create() 每次给新实例。
> 全仓六个注册表（chart / scale / raster / plugin / dsl / tls）统一提供
> names()/size()/empty() 枚举三件套——"已注册了什么"必须可列举，
> AutoViz 路由、CLI --help、诊断都靠它，不许各表口径不一。

- `class ChartRegistry`

### `chart/scene_animation.hpp`

> scene_animation.hpp —— 动画**后处理拦截器**：按进度改写一份已经生成的 Scene
>
> 两代做法，这一代是后者：
> 1. 源端（第一代）：`LineChart::to_scene` 里读 `progress_of`，边生成边截断。
> 缺点是"动画"散在每个图种的绘制代码里——加一个图种就要重写一遍，且
> Scene 无法缓存（同一份数据每个进度都要重新生成整张图，轴/刻度/文本全重算）。
> 2. 后处理（本文件）：`to_scene` 只出**完整几何**，进度由这里统一施加。
> 一份基准 Scene 可以反复生成多帧，动画逻辑只有一个实现点。
>
> 纯几何改写，Scene 里没有数据语义，所以只认两条通用不变式：
> * **组内才是数据**：轴/网格/标题/图例都在 GroupOp 之外，天然不动；
> * **柱的基线是组内共享的那条边**：垂直柱从它长出去。
>
> 代价也要写明：截断发生在**屏幕空间**（Scene 只有格坐标），非线性比例尺下
> "等比例揭开"与在数据坐标插值的结果会差一点点。视觉上是擦除，不是重投影，
> 对入场动画足够；要严格的按数据插值，仍可用源端那条路（draw）。

- `struct SceneAnimationOptions`
- `struct ElementProgress`
- `struct ElementSpec`
- `struct AnimationSpec`
- `TERMCHART_API void apply_animation(scene::Scene& scene, const AnimationSpec& spec, std::span<const GroupProgress> progress)`

### `chart/scene_sink.hpp`

> scene_sink.hpp —— 把 layout 的落笔语义翻译成**真实的 Scene 指令**
>
> 与"把 Canvas 逐格录成 TextOp"（那种只是把位图换了个容器）的区别：
> * Solid 线 → MoveTo/LineTo + StrokeOp，是矢量。终端侧由 render_scene
> 光栅成盲文/半块，信息量比逐格 • 更高；导出侧就是真正的 <line>。
> * Dashed 线 → 逐格 TextOp。原因是盲文光栅器会把虚线画成实线，语义会丢；
> 虚线本来就是字符艺术，保留字符才是忠实的。
> * 文本/角/刻度钩 → TextOp，它们本来就只能是字符。
>
> 分组：调用方用 begin_group()/end_group() 把一段指令包起来（见 SceneBuilder）。
> 分组不改变任何像素，只让交互层能把 HitRegion 成组收拢。
>
> 开关：`SceneOptions` 的四个"画不画"在这里消费，按 layout 的通道整段丢弃。
> 这是"只保留 to_scene 一条通路"之后，DrawContext 仍然生效的实现点——
> 开关知识只此一份，不需要 71 个图种各写一遍 if。

- `class SceneSink final : public layout::Sink`

### `chart/series.hpp`

> series.hpp —— 数据系列（值类型，header-only）
>
> 顺带放**默认配色的唯一真源**：它在本文件而不是 chart.hpp，是因为 chart.hpp
> include 了本文件，反过来会成环。

- `enum class DefaultColor`
- `struct Series`

### `chart/sparkline.hpp`

> sparkline.hpp —— 迷你折线（无轴、无网格、无标签）
>
> 用途：表格单元格里的一格趋势、仪表盘上的小趋势线。整块画布就是数据区，
> 因此它**不是** Chart 的子类（没有标题/边距/图例这些概念），只接受一个画布。
>
> 定域口径：默认按数据 min/max 自适应；`set_zero_baseline(true)` 时把 0 纳入域，
> 用于"涨跌是否越过基准线"的读数场景。

- `class Canvas`
- `class Sparkline`

### `chart/spatial3d/annotation.hpp`

> annotation.hpp —— 3D 标注：引线、气泡、局部放大

- `struct Annotation3`
- `struct AnnotationOpts : ViewOptions`
- `class Annotation`

### `chart/spatial3d/axis.hpp`

> axis.hpp —— 三轴、刻度、地面网格与包围盒框（投影后送 RasterTarget）
>
> 轴刻度只做投影送 Scene，不碰 layout（结构文档 7）；刻度间距由调用方给定，
> 保证线性轴相邻差恒定。所有几何都带深度，参与 zbuffer。

- `struct AxisOptions`

### `chart/spatial3d/band.hpp`

> band.hpp —— 置信带 / 误差带：上下界张成并缝合

- `struct BandOpts : ViewOptions`
- `class Band`

### `chart/spatial3d/bar.hpp`

> bar.hpp —— 三维柱：基座 + 四侧面 + 顶面，底面不写深度

- `struct BarOpts : ViewOptions`
- `struct Bar3`
- `class Bar`

### `chart/spatial3d/billboard.hpp`

> billboard.hpp —— 面向视点的精灵：屏幕对齐的小方块，点/标签/图标恒朝向相机

- （无命名空间级声明，或为纯宏 / 伞形头）

### `chart/spatial3d/box.hpp`

> box.hpp —— 三维箱线：四分位盒 + 须 + 离群点

- `struct Box3`
- `struct BoxOpts : ViewOptions`
- `class Box`

### `chart/spatial3d/camera_path.hpp`

> camera_path.hpp —— 相机关键帧：位置线性、朝向 slerp；匀速需按弧长重参数化

- `struct CameraKey`

### `chart/spatial3d/clipbox.hpp`

> clipbox.hpp —— 剖切盒：六面裁剪（线段参数裁剪）+ 截面封盖
>
> 只裁几何，不做投影；被完全裁掉的图元由调用方跳过，截面封盖返回四个角点。

- `struct ClipBox`

### `chart/spatial3d/common.hpp`

> common.hpp —— chart/spatial3d 共享的 3D 着色/取景辅助（header-only）
>
> scatter3d 与 surface3d 都用得到：深度→颜色着色（shade）与按包围盒自动取景
> （make_camera）。抽到独立头，保证 scatter.hpp / surface.hpp 都能独立 include。

- `struct Notes`
- `struct ChartOutput`

### `chart/spatial3d/compare3.hpp`

> compare3.hpp —— 多曲面错位对比（小倍数 + 共享坐标）

- `struct CompareOpts : ViewOptions`
- `class Compare3`

### `chart/spatial3d/compass.hpp`

> compass.hpp —— 朝向罗盘：把视点变换后的三轴画成角标（2D 覆盖层）

- `struct CompassOpts : ViewOptions`
- `class Compass`

### `chart/spatial3d/contour.hpp`

> contour.hpp —— 切片等值线 + 吊帘：marching squares 逐层提取，最后画吊帘

- `struct ContourOpts : ViewOptions`
- `class Contour`

### `chart/spatial3d/density3.hpp`

> density3.hpp —— 3D 核密度体：KDE → 体数据 → 半透明体素点阵（不做光线步进）

- `struct Density3Opts : ViewOptions`
- `class Density3`

### `chart/spatial3d/depth_sort.hpp`

> depth_sort.hpp —— 画家算法（保底路径）：稳定远→近排序 + 背面剔除
>
> 只用于半透明混合与深度缓冲超预算后的保底；不透明相交面必须走 zbuffer（5.5）。
> 排序稳定：面心深度相同按插入序，保证逐字节可复现。

- `struct Face3`

### `chart/spatial3d/error_bar.hpp`

> error_bar.hpp —— 三维误差棒：主轴 + 三向端帽

- `struct ErrorBar3`
- `struct ErrorBarOpts : ViewOptions`
- `class ErrorBar`

### `chart/spatial3d/exploded.hpp`

> exploded.hpp —— 爆炸视图：质心方向投影到主导轴离散化 + 包围盒归一位移 + 虚线引导

- `struct Part3`
- `struct ExplodedOpts : ViewOptions`
- `class Exploded`

### `chart/spatial3d/fog.hpp`

> fog.hpp —— 深度雾：线性/指数衰减；4D 复用本文件，把 w 距离当深度键传入
>
> 明度是审美（本层），与 math 的法向-光照标量（物理）严格分开。

- `enum class FogMode`

### `chart/spatial3d/ghost.hpp`

> ghost.hpp —— 幽灵参照：半透明背景轮廓/对照层（depth_write=false）

- `struct GhostOpts : ViewOptions`
- `class Ghost`

### `chart/spatial3d/ghost_trail.hpp`

> ghost_trail.hpp —— 残影/多重曝光：历史 N 帧按衰减叠加（帧数 ≤ 8）

- `struct GhostTrailOpts : ViewOptions`
- `class GhostTrail`

### `chart/spatial3d/glyph.hpp`

> glyph.hpp —— 张量字形：按特征值定形的超二次椭球线框

- `struct TensorGlyph`
- `struct GlyphOpts : ViewOptions`
- `class Glyph`

### `chart/spatial3d/hedgehog.hpp`

> hedgehog.hpp —— 刺猬图：逐点短刺，只看方向不编码长度

- `struct HedgehogOpts : ViewOptions`
- `class Hedgehog`

### `chart/spatial3d/hist_surface.hpp`

> hist_surface.hpp —— 双变量密度曲面：2D 分箱 → 高度即频数，底面投等高阴影

- `struct Point2`
- `struct HistSurfaceOpts : ViewOptions`
- `class HistSurface`

### `chart/spatial3d/histogram3.hpp`

> histogram3.hpp —— 3D 直方/体素柱阵：线性分箱后复用 bar 几何

- `struct Histogram3Opts : ViewOptions`
- `class Histogram3`

### `chart/spatial3d/hlr.hpp`

> hlr.hpp —— 隐藏线（默认关闭）：深度测试 + run-length + 深度偏移 + 迟滞 k=2
>
> 不做线段-面几何求交；输出单位是子线段，不是子像素。打开前必须由调用方
> 显式把 enabled=true 并填好深度缓冲（线框默认 depth_write=false，不消隐）。

- `struct HlrOpts : ViewOptions`
- `class Hlr`

### `chart/spatial3d/implicit.hpp`

> implicit.hpp —— 隐式曲面 F(x,y,z)=0 直接求面（局部 SDF 网格，不建全局体）

- `struct ImplicitOpts : ViewOptions`
- `class Implicit`

### `chart/spatial3d/iso_stack.hpp`

> iso_stack.hpp —— 嵌套等值面堆叠：阈值层序 = 数据序 = 绘制序

- `struct IsoStackOpts : ViewOptions`
- `class IsoStack`

### `chart/spatial3d/isosurface_view.hpp`

> isosurface_view.hpp —— 等值面呈现：几何来自 math::marching_*，本图种只着色/排序/投影

- `struct IsoSurfaceOpts : ViewOptions`
- `class IsosurfaceView`

### `chart/spatial3d/label.hpp`

> label.hpp —— 3D 标签避让：按屏幕格位分桶，按深度优先保留近处标签
>
> 2D 的 label_avoid 直接套投影后的 3D 标签会「避让后指向错误的点」，故自带一份。

- `struct Label3`

### `chart/spatial3d/legend.hpp`

> legend.hpp —— 维值色标与图例：颜色按整数级量化，保证逐字节确定性

- `struct LegendOptions`

### `chart/spatial3d/lic.hpp`

> lic.hpp —— 线积分卷积切片：Sobol 噪声 + Hanning 核 + 场强调制对比度

- `struct LicOpts : ViewOptions`
- `class Lic`

### `chart/spatial3d/mesh.hpp`

> mesh.hpp —— 三角网格绘制：几何来自调用方，只做着色、排序、投影与深度

- `struct MeshOpts : ViewOptions`
- `class Mesh`

### `chart/spatial3d/particle.hpp`

> particle.hpp —— 粒子云：逐帧位置 + 速度着色 + 拖尾长度

- `struct Velocity`
- `struct ParticleOpts : ViewOptions`
- `class Particle`

### `chart/spatial3d/polar3.hpp`

> polar3.hpp —— 径向三维柱 / 玫瑰曲面：极坐标 (θ,r) + 高度

- `struct Polar3Value`
- `struct Polar3Opts : ViewOptions`
- `class Polar3`

### `chart/spatial3d/projector.hpp`

> projector.hpp —— chart/spatial3d 的投影缝：3D 世界坐标 → 画布坐标的多态接口
>
> 为什么抽接口：scatter3d / surface3d 原先直接持有 spatial3d::Camera（Mat4
> 视图×投影），把"怎么看"焊死在"画什么"里。抽 IProjector 之后：
> * Projector3D：Camera 的薄封装（默认实现，行为逐字节不变）；
> * Projector4D：4D→3D 投影产出 Vec3 序列，再经本接口完成 3D→2D——
> 两阶段各自可替换，scatter/surface 与 chart/spatial4d 都不用改；
> * 其他投影算法（正交 / 弱透视 / 自定义相机）同样只实现本接口即可注入。
>
> 注入方式：scatter3d / surface3d 的可选尾参数 `projector`，nullptr =
> 按 opts 的 azimuth/elevation/fovy 现算 Projector3D（既有调用方零改动，
> opts 里的视角参数在注入投影器时被忽略——视图归投影器所有）。

- `class TERMCHART_API IProjector`
- `class TERMCHART_API Projector3D final : public IProjector`

### `chart/spatial3d/quiver.hpp`

> quiver.hpp —— 矢量场箭头：长度/颜色双编码，箭头几何按索引升序固定

- `struct Vector3`
- `struct QuiverOpts : ViewOptions`
- `class Quiver`

### `chart/spatial3d/raster_target.hpp`

> raster_target.hpp —— 3D 渲染目标：深度 + 覆盖率 + 属性 + 图层，图种只往里灌几何
>
> 唯一出口仍是 scene::Scene（2D 指令）：线/三角形在子像素栅格上做深度测试，
> 连续的可见样本合并成一条子线段再发进 Scene（run-length，不做逐子像素图元）。
> 深度缓冲尺寸不变时不清零重分配；图层用 depth_test/depth_write 两个布尔表达。

- `struct LayerOptions`
- `struct ViewOptions`
- `struct View3`
- `class RasterTarget`

### `chart/spatial3d/ribbon.hpp`

> ribbon.hpp —— 流带 / 时间带：两条边界张成，逐段缝合

- `struct RibbonOpts : ViewOptions`
- `class Ribbon`

### `chart/spatial3d/ribbon_sankey.hpp`

> ribbon_sankey.hpp —— 三维桑基带：带宽 = 流量，带体带扭曲与明暗

- `struct SankeyLink`
- `struct RibbonSankeyOpts : ViewOptions`
- `class RibbonSankey`

### `chart/spatial3d/scatter.hpp`

> scatter.hpp —— 3D 散点图：把三维点云投影成 Scene（header-only）
>
> 不做终端专属渲染：产出的是与 2D 图表同构的 scene::Scene，交给已有的
> render_scene → Canvas → Renderer 管线，复用 braille/halfblock 光栅化。深度只用于
> 着色（近亮远暗），立体感由此而来，无需自造 z-buffer。

- `struct Scatter3dOpts`
- `class Scatter`

### `chart/spatial3d/scene3d.hpp`

> scene3d.hpp —— 3D 场景容器：图层、合成顺序、缓冲按需分配与复用
>
> 图层顺序 = 数据序 = 绘制序；depth_test/depth_write 两个布尔表达全部组合。
> 尺寸不变时复用同一 RasterTarget（深度缓冲不清零重分配），动画帧才跑得动。

- `class Scene3D`

### `chart/spatial3d/slice_view.hpp`

> slice_view.hpp —— 三向切片（axial/coronal/sagittal），只采样不重算几何

- `enum class SliceAxis`
- `struct SliceViewOpts : ViewOptions`
- `class SliceView`

### `chart/spatial3d/stem.hpp`

> stem.hpp —— 三维针状图：基座到顶点的针 + 顶端标记

- `struct StemOpts : ViewOptions`
- `class Stem`

### `chart/spatial3d/stream.hpp`

> stream.hpp —— 流线：RK4 自适应步长 + 四条终止条件（含回环检测）+ 弧长重采样

- `struct StreamOpts : ViewOptions`
- `class Stream`

### `chart/spatial3d/stream_surface.hpp`

> stream_surface.hpp —— 曲面测地流线：切向积分，每步投影回曲面

- `struct StreamSurfaceOpts : ViewOptions`
- `class StreamSurface`

### `chart/spatial3d/surface.hpp`

> surface.hpp —— 3D 曲面/网格图：把 z=f(x,y) 投影成 Scene 线框（header-only）
>
> 与 scatter 同构：只产出 scene::Scene，复用现有终端光栅管线。曲面以**线框**呈现
> （每行/每列相邻的网格点连线），连线颜色按平均深度着色；这也是 3D 曲面最易辨识、
> 最稳的画法，避免在终端上赌多边形填充的清晰度。

- `struct Surface3dOpts`
- `class Surface`

### `chart/spatial3d/surface_param.hpp`

> surface_param.hpp —— 参数曲面 (u,v)→(x,y,z)，支持闭合方向与法线可选

- `struct SurfaceParamOpts : ViewOptions`
- `class SurfaceParam`

### `chart/spatial3d/terrain.hpp`

> terrain.hpp —— 地形：高度场 → 网格 → 法向光照 × 分层设色 → 最后画等高线
>
> 四层顺序不可换（结构文档 3.9）：分层色 × 光照、等高线最后且带深度偏移、
> 底面投影不写深度。这里把光照后的颜色写进分层色标，等高线走 depth_bias。

- `struct TerrainOpts : ViewOptions`
- `class Terrain`

### `chart/spatial3d/trajectory.hpp`

> trajectory.hpp —— 3D 轨迹：位置序列 + 时间渐变 + 尾迹衰减

- `struct TrajectoryOpts : ViewOptions`
- `class Trajectory`

### `chart/spatial3d/tree_map3.hpp`

> tree_map3.hpp —— 三维矩形树：面积 = 占比，高度 = 值，父子层级用高度带区分

- `struct TreeValue`
- `struct TreeMap3Opts : ViewOptions`
- `class TreeMap3`

### `chart/spatial3d/tube.hpp`

> tube.hpp —— 沿曲线扫掠圆截面：逐段法向用相邻切线叉乘构建，顶点复用

- `struct TubeOpts : ViewOptions`
- `class Tube`

### `chart/spatial3d/vector_surface.hpp`

> vector_surface.hpp —— 曲面上的切向矢量：把 3D 场投影到曲面切平面后画箭头

- `struct VectorSurfaceOpts : ViewOptions`
- `class VectorSurface`

### `chart/spatial3d/violin.hpp`

> violin.hpp —— 三维小提琴：核密度轮廓（高斯核，逐样本累加，索引升序固定）

- `struct Violin3`
- `struct ViolinOpts : ViewOptions`
- `class Violin`

### `chart/spatial3d/volume_view.hpp`

> volume_view.hpp —— 体渲染：emission-absorption 前向累积，三线性采样 + 半格偏移
>
> 顺序钉死：C += (1-α)T·c；T *= (1-α)；T<0.01 提前终止；步数上限写进 notes。

- `struct VolumeGrid3`
- `struct VolumeViewOpts : ViewOptions`
- `class VolumeView`

### `chart/spatial3d/voxel_view.hpp`

> voxel_view.hpp —— 体素：半块/密度字符两路；体素对齐按半格偏移

- `enum class VoxelStyle`
- `struct VoxelViewOpts : ViewOptions`
- `class VoxelView`

### `chart/spatial3d/waterfall.hpp`

> waterfall.hpp —— 瀑布图：等距错位的一列剖面，层序 = 数据序 = 绘制序

- `struct WaterfallOpts : ViewOptions`
- `class Waterfall`

### `chart/spatial3d/wire.hpp`

> wire.hpp —— 线框曲面 / 网格线：按 rows×cols 线性布局，或按显式边表绘制

- `struct WireOpts : ViewOptions`
- `class Wire`

### `chart/spatial3d/zbuffer.hpp`

> zbuffer.hpp —— 子像素深度缓冲：2×4 盲文格点阵 + 16.16 定点坐标 + 16 位深度键
>
> 可见性主路径（结构文档 5.5/8.5）：一格拆成 2×4 子像素；投影后立刻量化到
> 16.16 定点，深度归一化到 [0,65535] 整数。严格 less：同深度保留先写入者。
> 尺寸不变时 clear() 不重新分配，动画帧之间可复用。

- `class ZBuffer`

### `chart/spatial4d/bubble4.hpp`

> bubble4.hpp —— 4D 气泡：xyz 定位，尺寸与颜色各编一列

- `struct Bubble4`
- `struct Bubble4Opts : View4Options`
- `class Bubble4View`

### `chart/spatial4d/cell_shade.hpp`

> cell_shade.hpp —— 4D 单元着色：w 距离 + 面法线 → 明度（整数级量化）

- （无命名空间级声明，或为纯宏 / 伞形头）

### `chart/spatial4d/cloud.hpp`

> cloud.hpp —— 4D 点云：w → 颜色与尺寸，两阶段投影后送 3D 深度缓冲

- `struct CloudOpts : View4Options`
- `class Cloud`

### `chart/spatial4d/contour4.hpp`

> contour4.hpp —— 4D 等值体切片轮廓族：等值 × 切片两层遍历

- `struct Contour4Opts : View4Options`
- `class Contour4`

### `chart/spatial4d/density.hpp`

> density.hpp —— 4D 密度投影：沿 w 求和/取最大，落到 3D 点阵

- `enum class Density4Reduce`
- `struct Density4Opts : View4Options`
- `class Density4`

### `chart/spatial4d/depth.hpp`

> depth.hpp —— 4D 深度键：先按 w 分层，层内按 z；稳定排序保底路径

- `struct DepthKey`
- `struct Face4`

### `chart/spatial4d/hopf_view.hpp`

> hopf_view.hpp —— Hopf 纤维化视图：S³→S² 的纤维族（4D 招牌呈现）
>
> 步骤固定（结构文档 3.9）：取 S² 基点 → hopf_fiber 得 S³ 纤维圆周 →
> 球极投影（保角，纤维仍是圆）→ 常规 3D projector → 按基点纬度着色。
> 4D 阶段不再做透视除 W，因此不能复用 Projector4D 的第一阶段。

- `struct HopfViewOpts : spatial3d::ViewOptions`
- `class HopfView`

### `chart/spatial4d/hull_view.hpp`

> hull_view.hpp —— 4D 凸包呈现：几何来自 math::spatial4d::hull4，本图种只投影

- `struct HullViewOpts : View4Options`
- `class HullView`

### `chart/spatial4d/hyperplane_arrangement.hpp`

> hyperplane_arrangement.hpp —— 超平面分割的 4D 胞腔：采样符号模式去重后投影

- `struct HyperplaneArrangementOpts : View4Options`
- `class HyperplaneArrangement`

### `chart/spatial4d/hypersurface.hpp`

> hypersurface.hpp —— w=f(x,y,z) 超曲面：切片族 + 时间轴展开

- `struct HypersurfaceOpts : View4Options`
- `class Hypersurface`

### `chart/spatial4d/interference4.hpp`

> interference4.hpp —— 4D 波干涉：相位场切片 + 强度着色

- `struct Interference4Opts : View4Options`
- `class Interference4`

### `chart/spatial4d/isovolume.hpp`

> isovolume.hpp —— 4D 等值体：几何来自 math::spatial4d::marching4，本图种只投影着色

- `struct IsoVolumeOpts : View4Options`
- `class Isovolume`

### `chart/spatial4d/lattice.hpp`

> lattice.hpp —— 4D 点阵 / 超立方网格（w 层错位堆叠）

- `struct LatticeOpts : View4Options`
- `class Lattice`

### `chart/spatial4d/legend.hpp`

> legend.hpp —— 第 4 维色标与刻度（w → 整数级颜色）

- `struct Legend4Opts`

### `chart/spatial4d/montage.hpp`

> montage.hpp —— 切片矩阵墙：w 序列排成网格小图（≤ 1e5 格）

- `struct MontageOpts : View4Options`
- `class Montage`

### `chart/spatial4d/pairplot4.hpp`

> pairplot4.hpp —— 4D 成对散点矩阵：6 对投影的小多图

- `struct PairPlot4Opts : View4Options`
- `class PairPlot4`

### `chart/spatial4d/parallel.hpp`

> parallel.hpp —— 真·四轴平行坐标：4 条轴 + 折线束

- `struct Parallel4Opts : View4Options`
- `class Parallel4`

### `chart/spatial4d/polytope_view.hpp`

> polytope_view.hpp —— 正多胞体线框（8/16/24/120/600-cell）

- `enum class PolytopeKind`
- `struct PolytopeViewOpts : View4Options`
- `class PolytopeView`

### `chart/spatial4d/projector.hpp`

> projector.hpp —— 4D 投影器：实现 chart::spatial3d::IProjector，串起两阶段 4D→2D
>
> 数据流（用户口径："Vec4 -> Projector4D -> Vec3 -> Projector3D -> Vec2"）：
> 阶段一（math::spatial4d，本类持有）：Vec4 经 4D 旋转（6 平面组合）→ 透视除以 W → Vec3；
> 阶段二（内层 IProjector，通常是 chart::spatial3d::Projector3D）：Vec3 → 画布 Projected。
> 两个阶段各自可替换：换旋转/换 4D 相机只动阶段一；换 3D 视图（正交、弱透视、
> 自定义轨道相机）只换内层 IProjector。
>
> 为什么继承 IProjector 却又多一个 Vec4 入口：IProjector::project 的入参是
> Vec3（3D 缝），4D 点无法穿过它。故本类：
> * project(const Vec4&, ...) —— 真正的两阶段 4D 入口（线框/超立方体走这条）；
> * 覆写 project(const Vec3&, ...) —— 满足 IProjector：喂 3D 点时等价于内层
> 投影器（4D 旋转/透视不参与），使本类也能直接插进 scatter3d/surface3d。

- `class TERMCHART_API Projector4D final : public spatial3d::IProjector`

### `chart/spatial4d/quiver.hpp`

> quiver.hpp —— 4D 矢量场：w 分量参与长度修正，投影后画箭头

- `struct Vector4`
- `struct Quiver4Opts : View4Options`
- `class Quiver4`

### `chart/spatial4d/rotation_anim.hpp`

> rotation_anim.hpp —— 6 平面旋转驱动；默认 double_rotation（XY 与 ZW 同转）

- `enum class Plane4`

### `chart/spatial4d/scene4d.hpp`

> scene4d.hpp —— 4D 场景容器：投影器装配 + 图层 + 缓冲复用 + 共用发射器
>
> spatial4d 只依赖 spatial3d 的 common/projector/zbuffer（经 raster_target 间接），
> 不新开 canvas 旁路；所有图种最终都产出 2D scene::Scene。

- `struct View4Options : spatial3d::ViewOptions`
- `struct View4`
- `class Scene4D`

### `chart/spatial4d/schlegel.hpp`

> schlegel.hpp —— 施莱格尔图：把一个胞腔投到 3D 内部，其余胞腔环绕

- `struct SchlegelOpts : View4Options`
- `class Schlegel`

### `chart/spatial4d/slice_view.hpp`

> slice_view.hpp —— 4D 切片 → 3D 呈现：几何由调用方给定，本图种只投影与着色

- `struct Slice4Opts : View4Options`
- `class SliceView4`

### `chart/spatial4d/so4_orbit.hpp`

> so4_orbit.hpp —— SO(4) 轨道族：同一形体沿双旋转的 N 个位姿同时呈现

- `struct So4OrbitOpts : View4Options`
- `class So4Orbit`

### `chart/spatial4d/spherechart.hpp`

> spherechart.hpp —— 超球面片参数化：S³ 上的函数分布投影

- `struct SphereChartOpts : View4Options`
- `class SphereChart`

### `chart/spatial4d/stream.hpp`

> stream.hpp —— 4D 流线：4D 积分后走两阶段投影；回环检测与步数上限

- `struct Stream4Opts : View4Options`
- `class Stream4`

### `chart/spatial4d/trajectory.hpp`

> trajectory.hpp —— 4D 轨迹：w 作时间轴，尾迹按时间衰减

- `struct Trajectory4Opts : View4Options`
- `class Trajectory4`

### `chart/spatial4d/volume4.hpp`

> volume4.hpp —— 4D 体渲染：沿 w 光线累积（w 当深度方向，屏幕为投影面）

- `struct Volume4Grid`
- `struct Volume4Opts : View4Options`
- `class Volume4`

### `chart/spatial4d/wire.hpp`

> wire.hpp —— 4D 线框/点云 → scene::Scene（header-only，chart/spatial3d 的 4D 对应物）
>
> 与 chart/spatial3d/scatter.hpp 同构：发射器只管几何与图元，视图全权委托
> Projector4D（两阶段 4D→2D）。每条边的两端经投影器落到画布，两端均可见才画；
> 顶点可选画成按深度着色的小方块。边按两端平均深度着色，给旋转中的 4D 形体以
> 深度提示。

- `struct Wire4dOpts`

### `chart/spatial4d/zbuffer4.hpp`

> zbuffer4.hpp —— 4D 分层深度缓冲：按 w 分桶，桶内做 z 测试
>
> 复用 spatial3d::zbuffer（2×4 子像素 + 16 位深度键）；w 只是桶号，
> 桶内深度仍用 Projected.depth（0 近 1 远）。

- `class ZBuffer4`

### `chart/statistical/autocorr.hpp`

> autocorr.hpp —— 自相关函数（ACF）
>
> 字符化策略：每个滞后期一根棒棒糖——零线到 r_k 的竖线 '│'、顶端 '●'；
> ±1.96/√n 置信带画水平 '·' 参考线。统计口径：r_k = Σ(x_i-x̄)(x_{i-k}-x̄) /
> Σ(x_i-x̄)²，k = 1..max_lag（clamp 到 n-1），样本方差为 0（常数序列）或
> n < 2 时不绘制。

- `struct AutocorrOptions`
- `class AutocorrChart final : public Chart`

### `chart/statistical/bland_altman.hpp`

> bland_altman.hpp —— 一致性图（Bland-Altman）
>
> 字符化策略：每对方法画一点 '●'，横轴为两法均值、纵轴为差值；mean 差画
> '─' 实线，mean ± 1.96·SD 一致性界限画 '·' 虚线。统计口径：对有限且成对
> 的样本计算 d_i = a_i - b_i、m_i = (a_i + b_i)/2，mean = avg(d)、
> SD = 样本标准差（除以 n-1）；有效对 < 2 不绘制。

- `struct BlandAltmanOptions`
- `class BlandAltmanChart final : public Chart`

### `chart/statistical/corr.hpp`

> corr.hpp —— 相关矩阵（Pearson r → 字符色阶）
>
> 字符化策略：|r| 量化为 5 档映射到 '·'/'░'/'▒'/'▓'/'█'（阈值 0.15/0.40/
> 0.65/0.85），符号用前景色区分——正相关青、负相关红、近零暗灰；统计口径：
> Pearson 积差相关 r = cov/(σa·σb)，任一方差为 0（常数列）或长度不符的
> 部分按 r = 0（无相关）处理。

- `struct CorrMatrixOptions`
- `class CorrMatrixChart final : public Chart`

### `chart/statistical/distribution.hpp`

> distribution.hpp —— 分布曲线（高斯核密度估计 KDE）
>
> 字符化策略：KDE 曲线逐点落 '•'，曲线下方按列铺浅色 '▒'；统计口径：带宽
> h = 0.9·min(样本标准差, IQR/1.34)·n^(-1/5)（Silverman 经验法则，退化时取
> 单位带宽），曲线在 [min-3h, max+3h] 上等距评估 grid_points 个点，y 为
> 归一化密度。非有限样本剔除。

- `struct DistributionOptions`
- `class DistributionChart final : public Chart`

### `chart/statistical/ecdf.hpp`

> ecdf.hpp —— 经验分布函数（ECDF）
>
> 字符化策略：升序样本逐级"跳台阶"——水平段用 '─'、垂直抬升用 '│'、每个
> 样本在 (x_i, i/n) 处落 '●'；统计口径：F̂(x) = #{x_i ≤ x}/n，n 为有限样本
> 数，重复值合并为一次完整抬升。y 域固定 [0, 1]。

- `struct EcdfOptions`
- `class EcdfChart final : public Chart`

### `chart/statistical/forest.hpp`

> forest.hpp —— 森林图（各研究点估计 + 置信区间横线）
>
> 字符化策略：每行一条研究——CI 用 '─' 横线、点估计落 '●'、合计行落 '◆'；
> x = 0 处画竖直 '·' 参考线（无效应基线）。统计口径：CI 直接按给定
> [lower, upper] 画，不做再计算；x 域自动并入 0，保证参考线在场。

- `struct ForestStudy`
- `struct ForestOptions`
- `class ForestChart final : public Chart`

### `chart/statistical/pca.hpp`

> pca.hpp —— 主成分投影（协方差与特征分解在 math::numeric::pca）
>
> 字符化策略：样本经 top-2 主成分投影后以 '●' 落格，轴即 PC1/PC2。统计口径
> 由 math/numeric/pca.hpp 统一给出（协方差 + 对称特征分解 + 符号规范化），
> 本图只做"展平样本 → 取前两个主方向 → 投影落格"。投影退化（单点）时给
> 单位跨度；有效样本 <2 或维度 0 时不绘制。

- `struct PcaOptions`
- `class PcaChart final : public Chart`

### `chart/statistical/regression.hpp`

> regression.hpp —— 线性回归 + 残差
>
> 字符化策略：样本落 '●'、拟合线 '─'、残差竖线 '·'（点到拟合线的竖直偏差）。
> 统计口径：普通最小二乘 y = a + b·x，只对有限样本拟合，n ≥ 2 且 x 方差 > 0
> 才成立；R² = 1 - SSres/SStot。拟合失败时 slope/intercept/R² 为 0、
> fitted() 为 false，绘制退化为纯散点。

- `struct RegressionOptions`
- `class RegressionChart final : public Chart`

### `chart/statistical/roc.hpp`

> roc.hpp —— ROC/PR 曲线 + AUC
>
> 字符化策略：曲线逐点落 '•'，ROC 模式叠对角参考线 '·'（随机分类器基线）。
> 统计口径：按分数降序扫描阈值（同分合并为同一阈值），累积 (FPR, TPR) 得
> ROC、(recall, precision) 得 PR；AUC 用梯形积分。正类 = label > 0。正负
> 样本不同时缺（无法定义两指标）不绘制。

- `enum class RocMode : std::uint8_t`
- `struct RocOptions`
- `class RocChart final : public Chart`

### `chart/statistical/seasonal.hpp`

> seasonal.hpp —— 季节分解（趋势 + 季节 + 余项）
>
> 字符化策略：内区纵向三分带（trend/season/remainder），自上而下各画一条
> 曲线 '•'，带名写在左侧留白区。统计口径：period = m（≥2，不足两个周期不
> 绘制）；trend 为窗口 m 的居中移动平均（边缘不足半窗为 NaN）；season[j]
> = 按 i mod m 相位平均去趋势残差；remainder = x - trend - season[相位]。

- `struct SeasonalOptions`
- `class SeasonalChart final : public Chart`

### `chart/statistical/survival.hpp`

> survival.hpp —— 生存曲线（Kaplan-Meier 估计）
>
> 字符化策略：KM 阶梯自 1 递降——水平段 '─'、事件处垂直抬升（下降）'│'、
> 删失（censored）时刻落 '+' 刻度。统计口径：S(t) = ∏(1 - d_i/n_i)，d_i 为
> 事件数、n_i 为处于风险的个体数（time ≥ t_i），同刻事件合并一步；times 与
> events 按较短者取齐，非有限时间剔除。y 域固定 [0, 1]。

- `struct SurvivalOptions`
- `class SurvivalChart final : public Chart`

### `chart/text/progress.hpp`

> progress.hpp —— 进度条组（横向条形，多值并列）
>
> **与 indicator/progress_ring 的区分**（规格注明，勿混）：本图是**横向
> 条形组**（多个 0..1 值并列，行式读数），progress_ring 是**单值环形**
> 读数。二者服务不同场景，不互相替代。
>
> 每行：标签 + 液条（█ 已完成 / ░ 未完成）+ 百分比。fraction 收敛到
> [0,1]，非有限值按 0 处理，不崩溃。

- `struct ProgressOptions`
- `class Progress final : public Chart`

### `chart/text/table.hpp`

> table.hpp —— 数据表格
>
> 列宽 = 表头与该列所有单元格的最大**显示宽度**（util/wcwidth.hpp，CJK 宽
> 2 列）。总宽超出画布时整列裁掉（从右往左丢弃，至少保一列），单元格文本
> 超列宽按显示宽度截断（绝不切在组合记号中间）。表头加粗，表头下画一条
> ├─┤ 风格的分隔线。

- `class Table final : public Chart`

### `chart/text/tag_cloud.hpp`

> tag_cloud.hpp —— 标签云：流式排版
>
> 与 wordcloud 的分工：wordcloud 用螺线做二维自由布局，本图是**一维流式**
> 排版（像文本换行：从左到右，放不下换行）。标签宽度按**显示宽度**计算
> （util/wcwidth.hpp：CJK 宽 2 列）；权重决定顺序（降序）与醒目程度
> （前若干词加粗、按排名分档配色）。

- `struct TagCloudOptions`
- `class TagCloud final : public Chart`

### `chart/text/wordcloud.hpp`

> wordcloud.hpp —— 词云：螺旋布局
>
> 布局策略：词按权重降序，从画布中心沿阿基米德螺线找第一个无碰撞的落点。
> 碰撞检测按**显示宽度**逐格判定（util/wcwidth.hpp：中日韩全宽字符占 2 列），
> 因此中文词不会互相覆盖；螺线纵坐标除以 2 补偿字符格约 1:2 的宽高比。
> 布局是字符格粒度的（坐标按格吸附），不做子像素，不做假精度。
> "字号"用属性位与颜色表达：权重最高的若干词加粗、按排名分档配色。

- `struct WordcloudOptions`
- `class Wordcloud final : public Chart`

## graph（L13）

### `graph/arrow.hpp`

> arrow.hpp —— 箭头头部（字符与占格几何）

- （无命名空间级声明，或为纯宏 / 伞形头）

### `graph/attributes.hpp`

> attributes.hpp —— 节点/边的键值元数据（header-only 值类型）
>
> 图元数据是开放的（label、color、shape、rank、weight 等由各层约定），因此
> 这里用字符串键值袋而不是固定字段：新增元数据不需要改图的数据结构。
> 用透明比较器，查找可直接接受 std::string_view，避免临时构造 std::string。

- `class Attributes`

### `graph/crossing.hpp`

> crossing.hpp —— 边交叉计数（布局质量度量）

- （无命名空间级声明，或为纯宏 / 伞形头）

### `graph/diagrams/adjacency_matrix.hpp`

> adjacency_matrix.hpp —— 邻接矩阵（行列标尺 + 值分级的块字符）
>
> 字符化策略：首行放列名标尺、每行行首放行名（均按显示宽度截断对齐），格子
> 按值相对最大值的比例分级为 █（强）▓（中）░（弱），零值画 ·——格粒度下
> "深浅"只有离散三档，不做假精度。

- `class Canvas`
- `struct AdjacencyMatrixOptions`

### `graph/diagrams/arc_diagram.hpp`

> arc_diagram.hpp —— 弧线图（节点一排 + 跨度定高的弧）
>
> 字符化策略：节点按登记顺序沿底行一字排开（标签居中于各自的列），连接画成
> 底行上方的二次贝塞尔弧——跨度（两端列距）越大弧顶越高，高度封顶防出界；
> 弧体逐格按走向取 ─ │ ╱ ╲。同一节点的自连接画成小拱。

- `class Canvas`
- `struct ArcNode`
- `struct ArcLink`
- `struct ArcDiagramOptions`

### `graph/diagrams/chord.hpp`

> chord.hpp —— 和弦图（实体环形排布 + 弧带连接，值定带宽）
>
> 字符化策略：实体沿椭圆环等分排布（横向半径按字符格 1:2 宽高比放大为纵向的
> 两倍，环本身复用 graph/shape 的 Ellipse 轮廓——格粒度台阶不做假精度）；弦
> 画成弯向圆心的二次贝塞尔弧，逐格按走向取 ─ │ ╱ ╲；连接值越大带越宽，做法
> 是把锚点沿环的切向展开成若干条平行弧。

- `class Canvas`
- `struct ChordEntity`
- `struct ChordLink`
- `struct ChordOptions`

### `graph/diagrams/circuit.hpp`

> circuit.hpp —— 电路图（元件字符符号 + 引脚正交连线）
>
> 字符化策略：元件画成固定尺寸的字符符号——电阻是带内标的矩形框、电容是两块
> 平行板（─│ │─，板间断开）、电池是长板+短板、地是逐级收窄的横杠（│ + ─── +
> ─ + ·）；引脚连线走正交走线，转折收口成 ┌ ┐ └ ┘，中段逐格避让元件框
> （找不到空档才按 L 形直连，宁可直穿也不消失——与 route/ 的退化口径一致）。

- `class Canvas`
- `enum class ComponentKind`
- `struct CircuitComponent`
- `struct CircuitPin`
- `struct CircuitWire`
- `struct CircuitOptions`

### `graph/diagrams/dag.hpp`

> dag.hpp —— 有向无环图渲染入口
>
> 入口先做环检测（Kahn 拓扑排序，见 is_acyclic），渲染策略：
> * 无环：分层布局（层 = 拓扑深度，所有边一律从左往右跨层）+ 正交路由。
> * 有环：**不报错、不丢边**——退化为普通分层布局（layout_layered 自带破环，
> 环上节点挂到已定层前驱的下一层），环的回边照常画出并带箭头。调用方可先
> 用 is_acyclic() 自行决定是否提示用户。

- `class Canvas`
- `struct DagOptions`

### `graph/diagrams/dependency.hpp`

> dependency.hpp —— 依赖图渲染入口（建在 dag 之上）
>
> 约定：边 A→B 表示"A 依赖 B"。布局与 dag 相同（分层 + 依赖方向一致：所有边
> 从左往右跨层推进，被依赖者位于更右的层）。在 dag 的基础上多一件事：
> **依赖环标记**——mark_cycles 打开时，处于环上的边（两端在同一强连通分量，
> 自环也算）被改写 ArrowStyle::Both（两端箭头，⇄ 观感）以提示互相依赖；
> 这是会改写图的绘制状态的操作，关闭选项则不碰任何 ArrowStyle。
> 环判定用"逐边反向 BFS"（边数 * (V+E)），终端图规模下足够；不引入 Tarjan。

- `class Canvas`
- `struct DependencyOptions`

### `graph/diagrams/er_diagram.hpp`

> er_diagram.hpp —— ER 图（实体表框 + 鸭掌记号基数 + 关系名标签）
>
> 字符化策略：实体画成**表框**——实体名居中一行、├─┤ 分隔、字段左对齐（关系
> 模式即"表"）；关系按正交折线绘制，两端用**鸭掌记号**（crow's foot）标注基数，
> 记号画在紧贴实体边框的那段线上：
> * 恰一（One）     → 两道垂直短杠 `││`
> * 多（Many）      → 鸭掌 `<` `>` `∧` `∨`（按进框方向选）
> * 零或一（0..1）  → 圆圈 `○` + 一道短杠 `│`
> 关系名作边标签，用 label_place 避让实体框（放不下宁可不画）。
>
> 模型约定（沿用 graph::Graph）：
> * Node::label() 是实体名；Node::attributes() 的 "fields" 是字段清单，
> 多行以 '\n' 连接；
> * Edge::label() 是关系名；Edge::attributes() 的 "card_from" / "card_to"
> 是两端基数，取值 "1"（恰一）、"N"/"many"/"*"（多）、"0..1"（零或一），
> 缺省按恰一处理。

- `class Canvas`
- `enum class ErCardinality : std::uint8_t`
- `struct ErDiagramOptions`

### `graph/diagrams/flowchart.hpp`

> flowchart.hpp —— 流程图（图 --> 画布 的一步到位入口）
>
> 组合关系固定为：分层布局 -> 路由（正交/直线）-> 绘制形状、标签、箭头。
> 需要单独控制某一步时，直接调用 graph/layout、graph/route、graph/shape。

- `class Canvas`
- `struct FlowchartOptions`

### `graph/diagrams/knowledge_graph.hpp`

> knowledge_graph.hpp —— 知识图谱（实体-关系网络）
>
> 字符化策略：实体画带边框的盒子并居中标名，关系画直线连线（可带箭头与
> 关系标签）；布局复用力导向（layout_force），绘制复用节点-连线视图
> （render_node_link）。本层只做"布局 + 视图"的选项组合，不新增绘制逻辑。

- `class Canvas`
- `struct KnowledgeGraphOptions`

### `graph/diagrams/metro_map.hpp`

> metro_map.hpp —— 地铁线路图（线路 = 有序站点序列 + 线色）
>
> 字符化策略：站点画带边框的小盒并居中标名（同名站点合并为换乘站），线路
> 沿 45° 走线并按线色着色（复用 layout_metro + route_metro，不画箭头）。

- `class Canvas`
- `struct MetroLine`
- `struct MetroMapOptions`

### `graph/diagrams/mindmap.hpp`

> mindmap.hpp —— 思维导图 + 通用"节点-连线"视图
>
> render_node_link 是**不做布局**的通用渲染：调用方先自行布局（layout_force /
> layout_grid / ...），它只负责把节点与边画出来。放在本头文件，是因为思维导图
> 正是这类视图的典型形态；力导向图（`examples/20_force_graph`）复用它。
>
> render_mindmap = layout_tree(left_right) + render_node_link（默认不画边框，
> 标签直接作为节点，连线即分支）。

- `class Canvas`
- `struct NodeLinkOptions`
- `struct MindmapOptions`

### `graph/diagrams/orgchart.hpp`

> orgchart.hpp —— 组织架构图（层级树 + 共享树干 + ├/└ 接点）
>
> 与思维导图的区别（两者都用树）：
> * 思维导图把根摆在中间、子树左右分列，连线按序号错开成"扇形"；
> * 组织架构图是**单向层级**：深度沿 x 向右增长，同父的兄弟共用一条**树干**
> （一条竖线），每个子节点从树干上"分叉"出去，接点画成 `├` / `└` / `┌`
> 而不是把直角拆成两个独立字符 —— 这正是终端里 `tree` 类工具的形状，
> 在字符网格上比逐条正交路由（互相穿插的 Z 形）好读得多。
>
> 节点内容就是 `Node::label()`（居中一行）。要显示"姓名 + 职务"这类两行内容，
> 请把职务并进标签（例如 "CTO / 平台"）——本图刻意不做第二行，避免与边框争夺行数。

- `class Canvas`
- `struct OrgChartOptions`

### `graph/diagrams/petri_net.hpp`

> petri_net.hpp —— Petri 网（库所 / 变迁 / 有向弧 + token）
>
> 字符化策略：库所画椭圆、token 画 ●（超过上限改画数字），变迁画窄高矩形，
> 弧走正交折线带箭头；节点按弧可达深度分列（库所偶数列、变迁奇数列），
> 名称画在形状下方。

- `class Canvas`
- `struct PetriNet`
- `struct PetriNetOptions`

### `graph/diagrams/sankey.hpp`

> sankey.hpp —— 桑基图（节点 + 流，按 value 定横条高度、按阶段分层）
>
> 字符化策略：节点画 █ 实心竖条（高 ∝ 流量合计），流画 ░ 丝带（源条右缘到
> 目标条左缘，上下沿线性过渡）；阶段按流的可达深度分列，可按内置调色板
> 着色（节点取调色板色，丝带继承源节点色）。

- `class Canvas`
- `struct SankeyNode`
- `struct SankeyFlow`
- `struct SankeyOptions`

### `graph/diagrams/social_network.hpp`

> social_network.hpp —— 社交网络图（环形布局的节点-连线视图）
>
> 字符化策略：人画成带边框的盒子并居中标名，按注册顺序均分圆环摆位，
> 关系画直线连线（社交关系无向，默认不带箭头）。环形布局在本层内联实现
> （等弦间隔防重叠），绘制复用 diagrams 的共享骨架。

- `class Canvas`
- `struct SocialNetworkOptions`

### `graph/diagrams/state_machine.hpp`

> state_machine.hpp —— 状态机图（分层布局 + 转移标签）
>
> 与流程图的差别：状态画圆角框、**转移事件名画在边上**（复用 label_place 避让），
> 并按节点属性标注起止状态：
> attributes["initial"] == "1" → 左侧画 ● 与引入短线
> attributes["final"]   == "1" → 右侧画 ◎

- `class Canvas`
- `struct StateMachineOptions`

### `graph/diagrams/syntax_tree.hpp`

> syntax_tree.hpp —— 语法树（(label, children) 递归节点 + tree 风格连接线）
>
> 字符化策略：根在左、深度沿列向右增长，逐层用 ├ └ ─ 画连接、祖先未完的层画
> │ 延续——即终端 tree 命令的形态；一行一个节点，超宽标签由画布裁剪。遍历用
> 显式栈（深树不会爆调用栈）。

- `class Canvas`
- `struct SyntaxNode`
- `struct SyntaxTreeOptions`

### `graph/diagrams/uml_activity.hpp`

> uml_activity.hpp —— UML 活动图（圆角动作框 + 菱形判定 + ●/◎ 起止标记）
>
> 字符化策略：动作 = 圆角框；判定节点 = **菱形**（节点属性 "kind" == "decision"，
> 守卫条件走边标签，如 "[yes]"）；起止不占整框——没有显式 "initial"/"final"
> 属性时，自动把**首个人度 0 的节点**标为起点（框外左侧 `●` + 引入线）、
> **首个出度 0 的节点**标为终点（框外右侧 `◎`），标记方案与 state_machine 一致。
>
> 模型约定（沿用 graph::Graph）：Node::label() 是动作/判定名；节点属性
> "kind" == "decision" 判定，其余为动作；"initial"/"final" == "1" 显式指定起止。

- `class Canvas`
- `struct UmlActivityOptions`

### `graph/diagrams/uml_class.hpp`

> uml_class.hpp —— UML 类图（三栏类框 + 空心三角泛化 + 正交连线）
>
> 字符化策略：类框画成**三栏矩形**——类名居中、属性/操作左对齐，两栏之间用
> ├─┤ 分隔线（UML 分类格在字符网格上的等价表达，画法同 examples/17_uml_class）；
> 泛化边（默认）按正交折线绘制，并在**基类（from）端的边框格**上画空心三角
> `◁`（UML ▷ 语义指向基类）；边属性 "kind" == "assoc" 的边退化为普通箭头。
>
> 模型约定（沿用 graph::Graph，无需新容器）：
> * Node::label() 是类名；
> * Node::attributes() 的 "attrs" / "ops" 分别是属性栏与操作栏内容，
> 多行以 '\n' 连接，每行自带 UML 可见性前缀（+ 公开 / - 私有 / # 保护）。

- `class Canvas`
- `struct UmlClassOptions`

### `graph/diagrams/uml_sequence.hpp`

> uml_sequence.hpp —— UML 时序图（参与者头框 + 生命线 + 消息箭头 + 便签 + 激活条）
>
> 字符化策略：参与者画成顶部一排**头框**（矩形 + 居中名），框中心列向下引
> `│` 生命线；消息画在两条生命线之间的水平线上——实线 `─` / 虚线 `┄`，箭头按
> 语义选形：实心 ▶/◀、开口 ▷/◁、叉 ×（丢失消息）；Note 按 left/right/over
> 落在生命线旁或跨在两条生命线之间，整段用 [方括号] 包住与消息文本区分；
> 激活条画成生命线上的 `█` 段。
>
> 本层自持模型（graph(13) 不得 include dsl(17)，故不复用 AstSequence；
> dsl/mermaid_sequence 的 AstSequence 可机械映射到本模型，由上层适配：
> SequenceParticipant/SequenceMessage/SequenceNote 的字段一一对应）。
> 参与者按 key（字符串）引用；渲染时未知 key 的消息跳过、便签退化为 over 单人。

- `class Canvas`
- `enum class SeqArrowKind : std::uint8_t`
- `struct SeqParticipant`
- `struct SeqMessage`
- `struct SeqNote`
- `struct SeqModel`
- `struct UmlSequenceOptions`

### `graph/diagrams/uml_usecase.hpp`

> uml_usecase.hpp —— UML 用例图（参与者小人 + 椭圆用例 + 无箭头关联线）
>
> 字符化策略：参与者画成三行**小人**（O 头 / /|\ 身 / / \ 腿，名字在下），
> 用例画成**椭圆**（ShapeKind::Ellipse + 居中名）；参与者—用例之间连**无箭头**
> 直线（关联）。参与者站两翼：节点属性 "side" == "left"/"right" 显式指定，
> 缺省按边方向判（只作为 from → 左；只作为 to → 右；混合 → 左）。
>
> 模型约定（沿用 graph::Graph）：Node::attributes() 的 "kind" == "actor" 为
> 参与者，其余节点一律按用例画椭圆。

- `class Canvas`
- `struct UmlUsecaseOptions`

### `graph/edge.hpp`

> edge.hpp —— 图的有向边（端点 + 标签 + 元数据 + 路由折线）

- `enum class ArrowStyle`
- `class Edge`

### `graph/graph.hpp`

> graph.hpp —— 图容器（节点 + 有向边 + 邻接查询）
>
> Graph 是图可视化的语义层：只管"有哪些节点、怎么连"，不管布局与绘制。
> 布局（graph/layout）、路由（graph/route）、形状（graph/shape）与图元
> （graph/diagrams）都在这之上构建，因此同一张 Graph 可以被多种渲染消费。
>
> 增操作的返回类型**刻意不对称**（2026-11-13 复核后定稿，不做破坏性统一）：
> add_node 不会失败 ⇒ Node&；add_edge 端点可能不存在 ⇒ Edge*（失败 = nullptr）。
> 统一成引用会丢掉失败通道，统一成 Id 则要改动 195 处调用点且无功能收益。
> 真正统一的是使用约定：**返回值仅供即时使用**，两者都可能因后续插入失效；
> 长期持有一律走身份查询 find(NodeId) / find_edge(from, to)。

- `class Graph`

### `graph/label_place.hpp`

> label_place.hpp —— 标签避让（在锚点周围挑一个不与已有矩形相交的位置）

- `struct LabelPlacement`

### `graph/layout/circular.hpp`

> circular.hpp —— 圆周布局（所有节点均匀分布在一个圆上）
>
> 与 radial 的“按父子关系分环”不同，圆周布局不看边，只按**节点登记顺序**把
> 全部节点均匀摆在一个圆上：第 i 个节点的角度为 θ_i = start_angle + 2π·i/n。
> 它适合“没有层次、只想看一圈并列节点”的场景（如维度环、雷达式清单）。
>
> 半径由节点数与节点尺寸推出，保证相邻节点框不重叠：
> 相邻中心在格坐标系里的最小距离为 d_min = 2·(R/aspect)·sin(π/n)
> （y 方向被压缩了 1/aspect，最紧的方向在 x 轴附近，故分母带 aspect）。
> 以节点框的外接圆半径 ρ_i = √(w²+h²)/2 作为“两框不重叠”的**充分**判据：
> d_min ≥ ρ_i + ρ_j + gap  ⇒  外接圆互不相交  ⇒  矩形互不相交。
> 于是 R = aspect·(max 相邻 ρ_i+ρ_j + gap) / (2·sin(π/n))，再用 min_radius 兜底。
> · 用外接圆是刻意取保守（“推一个足够的半径”）：它忽略矩形朝向，绝不会算小；
> · gap 还额外吸收落格取整带来的约 ±1 格误差，默认 2 足够。
> n = 1 时半径取 0（单节点落在圆心）；n ≥ 2 时半径才由上式与 min_radius 共同决定。

- `struct CircularOptions`

### `graph/layout/cluster.hpp`

> cluster.hpp —— 聚类布局（按组内聚、组间分离地摆放节点）
>
> 分组规则：节点带 attributes["cluster"]（字符串）时按属性值分组；没带属性的
> 节点按**无向连通分量**自动归组。每个聚类内部用网格（列数取 ceil(√n)）摆放，
> 整个聚类的包围盒再按网格排布（列数取 ceil(√k)），聚类之间留 cluster_gap。
> 返回所有节点外框的并集；不同聚类的包围盒保证互不重叠。

- `struct ClusterOptions`

### `graph/layout/force.hpp`

> force.hpp —— 力导向布局（Fruchterman-Reingold 简化版）
>
> 两条力：节点两两斥力 k^2/d，边方向弹簧引力 d^2/k。每轮按"温度"限制单步
> 位移并逐步降温，收敛后取整落格。
>
> 确定性：初始摆放固定为圆环（不用随机数），迭代与浮点运算顺序固定，因此同一
> 张图两次布局结果完全一致——这样布局才能进 golden 与回归测试。

- `struct ForceOptions`

### `graph/layout/kamada_kawai.hpp`

> kamada_kawai.hpp —— KK 全局能量布局（弹簧模型）
>
> 以图的最短路径（跳数）为目标距离做弹簧能量最小化：每轮选能量残差最大的节点
> 对，对其一端做 Newton 迭代解局部能量极小，直到所有残差低于 tolerance 或迭代
> 耗尽。初始摆放固定为圆环（不用随机数），同一张图两次布局结果完全一致。
>
> 退化口径：N=0 返回空矩形；N=1 只落一个节点框；N=2 直接按目标距离水平对放，
> 不进迭代；非连通图按连通分量各自独立布局后从左到右并排摆放（分量间无弹簧
> 约束，最短路径距离不存在）。

- `struct KamadaKawaiOptions`

### `graph/layout/layout.hpp`

> layout.hpp —— 图布局（把节点摆到画布格上，写入 Node::set_box）
>
> 布局只做几何：给定图与选项，为每个节点算出外框。它不画任何东西，也不
> 关心节点形状与连线，因此同一份布局结果可以被字符画、SVG 或 GUI 复用。

- `struct LayoutOptions`

### `graph/layout/metro.hpp`

> metro.hpp —— 地铁布局（线网 45° 走线）
>
> 真实地铁路网的画法约定：站点吸附到八线栅格（0°/45°/90°/135°），线路沿
> 45° 斜线与轴对齐段走线。本文件的实现分两层：
>
> **layout_metro（布局）**：把图按无向邻接贪心分解成若干条"线"（链，覆盖全部
> 节点，孤立节点是长度 1 的链），每条线在自己的水平带内沿 45° 之字排列——
> 链上相邻节点的外框原点恰好相差 (step, ±step)（换向处相差 (step, 0)），
> 因此锚点直连天然就是 45° 斜线或水平段。step 会被抬到不小于最大节点框的
> 宽与高，保证相邻框不相交：45° 段只在框外空档里走，**链内走线不穿框**由
> 几何直接保证，不依赖栅格检查。
>
> **route_metro（路由）**：与布局配套的 45° 走线。每条边先试锚点直连（仅当
> 恰为 45° 或轴对齐），再试 45° 步进走线（斜着走到对齐、再轴对齐直进），逐步
> 在栅格上查障碍；不通则退化为正交路由（复用 route_edges 的 Z 形策略），最后
> 退化为直线。跨线边（链与链之间）没有布局层的几何保证，靠这里的栅格检查兜底。

- `struct MetroOptions`
- `struct MetroRouteOptions`

### `graph/layout/radial.hpp`

> radial.hpp —— 径向树布局（极坐标 + 子树扇区均分）
>
> 思路与经典“径向树（radial tree）”一致：先把有向图按 BFS 摊成一棵根树（与
> tree_layout 同法：入度为 0 的第一个节点为根，全有入边时取第一个节点；只沿出边、
> 首次访问为准，因此有环图也能摆），再给每个节点分配一个角扇区：
> · 根独占整圆 [start_angle, start_angle + 2π)；
> · 父节点把自己的扇区**按子节点数均分**给每个孩子（每个孩子再继续细分）。
> 于是同一父下的兄弟角度间隔相等；兄弟的扇区互不相交 → 以兄弟为根的子树占据
> 互不相交的角度范围，子树之间天然不交叉。
>
> 半径只由层号决定：radius(level) = ring_start + level * ring_step。
> 为什么半径按层线性取：径向树的“环”本就是等距同心圆，层号相同 → 半径相同、
> 一眼能看出层次；层号越大 → 离根越远。ring_step 取“节点高 + 间距”量级即可，
> 默认 12：竖直方向经宽高比压缩后为 12/2 = 6 ≥ 节点最小高 4 + 2，相邻环不挤。
>
> 字符格不是正方形（宽 ≈ 高的 2 倍），正圆直接落格会显扁。落格时按
> canvas/transform.hpp::aspect_correction 的同一口径把 y 压缩 1/aspect：
> gx = cx + r·cos θ，gy = cy + r·sin θ / aspect。
> 因此在格坐标里量到的距离要按同口径还原（dx、dy·aspect）才等于几何半径 r，
> 本布局的“层半径”指的就是这个还原后的真实半径。
>
> 重叠：同一层里角度极近的两个节点，取整落格后可能落在同一格。本布局**允许**
> 这种重叠，但保证**确定**——纯几何、无随机，同输入逐格一致。要减少重叠可把
> min_angle 调大：它给同一父的相邻子扇区之间留出最小角间隙。

- `struct RadialOptions`

### `graph/layout/sugiyama.hpp`

> sugiyama.hpp —— 四步分层布局（Sugiyama 框架）
>
> 在 layout_layered 的"分层 + 坐标分配"之上补上第二步"同层顺序交叉最小化"
> （median / barycenter 启发式），让复杂 DAG 的同层节点不再按登记顺序简单堆叠
> 而交叉凌乱。四步：(1) 最长路径分层（含破环）(2) 同层交叉最小化 (3) 坐标分配
> (4) 边路由（由调用方在布局后调用 route，本函数只做几何）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `graph/layout/tree_layout.hpp`

> tree_layout.hpp —— 根树布局（层级 + 兄弟子树行槽）
>
> 做法：从根开始 BFS 建树（首次访问为准，回边与重复边忽略，因此有环图也能摆），
> 后序分配"行槽"——叶子各占一行，父节点的行取子树中心；列由深度决定。
> left_right 模式把根的子树按登记顺序分成两半，一半向右生长、一半镜像向左，
> 根落在中间，用于思维导图。

- `struct TreeOptions`

### `graph/node.hpp`

> node.hpp —— 图节点（标识 + 标签 + 元数据 + 布局外框）
>
> Node 只持有"语义"与"布局结果"两类信息：语义（id/label/attributes）由调用方
> 填写，外框（box）由 graph/layout 写入，供 route/ 与渲染消费。节点不持有任何
> 绘制状态，因此同一张图可以用字符画、SVG 或 GUI 三种方式渲染。

- `class Node`

### `graph/port.hpp`

> port.hpp —— 节点外框上的连接端口（连线路由的锚点）

- `enum class PortSide`

### `graph/route/arc.hpp`

> arc.hpp —— 弧线边路由（含自环）
>
> 输出与其它路由一致：格坐标折线，且是 **8 连通格序列**（相邻格只差一行/一列/一格
> 对角），斜向步由既有 segment_char 渲染成 ╱ ╲，因此这里只产出几何、不产出字符。
>
> 两种形态：
> * 普通边（两端是不同节点）：三次贝塞尔弧——控制点沿弦方向外推一格距（保证离开
> 锚点时先朝框**外**走，不会先贴着边框列切进节点）、再按垂直于弦的方向隆起，
> 隆起量约为弦长的一半（"跨列半圆"的观感）。
> * 自环边（起终点同一节点）：绕到节点框**外侧**的一圈。锚点取在同一个节点相邻
> 两条边上（高框取东侧上下两个锚点，矮框取东侧 + 南侧绕右下角），先水平离框，
> 再把外侧折角用二次贝塞尔抹圆；因为整圈都在框外，节点标签（画在框内）不会被
> 覆盖。
>
> 退化策略（刻意，且可从"不穿框"反推）：候选弧一旦压到任何节点框内部或已占用栅格
> 就作废，依次尝试更小的隆起量 / 两侧方向；都不通则退化为直线（放不下时宁可直连，
> 也不让弧线斜穿节点）。自环放不下时退化为未抹圆的正交外形，再不行退化为锚点直连。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `graph/route/bundling.hpp`

> bundling.hpp —— 边捆绑（共享目标节点的边在末段并束）
>
> 逐边独立路由时，多条边各占一条走廊涌入目标节点，观感杂乱。边捆绑把
> **共享同一目标节点**的边分成一组：组内先在目标锚点外侧 bundle_gap 格处定一个
> 公共"并束点"，每条边先以正交 Z 形走到并束点，再共享从并束点到锚点的**末段**
> 进框。整组只占用目标的一个锚点与一条末段走廊。
>
> 并束方向：从目标中心指向组内各源点中心的质心，取主轴侧作为进入侧；
> 并束点必须落在所有节点框之外，否则逐步加大距离重试，仍不行则该组放弃捆绑，
> 逐边按普通正交路由。自环边不参与捆绑（锚点重合，没有"末段"可言）。

- `struct BundlingOptions`

### `graph/route/junction.hpp`

> junction.hpp —— 轴对齐折线的交汇口字符
>
> 为什么把它抽成公共件：这套"按这一格有上/下/左/右哪几个方向来选方块字符"的规则
> 原先在 `src/graph/diagrams/orgchart.cpp` 与 `examples/17_uml_class.cpp` 里**各有一份**
> （各写一张 switch 表）。地铁线路图会是第三个消费者 —— 三份复制必然漂移，所以在
> 第三个出现之前把它收到这里，规则只留一份。
>
> 与 `segment_char` 的分工：`segment_char`（diagrams 骨架内部）判的是**单段线**该用
> `─`/`│`/`╱`/`╲`；本函数判的是**交汇口**（横竖相接处）该用哪个 T 形/十字字符，
> 否则折角会渲染成两个独立字符拼出的"断角"。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `graph/route/obstacle.hpp`

> obstacle.hpp —— 障碍避让路由（外部矩形障碍绕行）
>
> 画布上常有不属于图的元素（图例、表格、已画好的面板），连线必须绕开。
> 把"外部障碍"（std::vector<Rect>，画布坐标系）登记进 WireGrid，再走
> route_edges 的正交路由（Z 形逐级绕行，失败退化为直线）。
>
> 约定：障碍四周外扩 clearance 格禁行；负坐标障碍裁剪到 0（WireGrid 是
> 无符号栅格）；grid 为空时自建覆盖全部节点、障碍与绕行余量的栅格。

- `struct ObstacleOptions`

### `graph/route/route.hpp`

> route.hpp —— 连线路由（为每条边算出折线）
>
> 路由的输入是"已布局"的图（节点外框已就位）；输出写进 Edge::set_route。
> 直线是最小实现；正交路由走"Z 形"，并可借助 WireGrid 避让已有连线（先是
> 中点，其次向两侧逐格绕行；全部失败则退化为直线，不占用栅格）。
> 端点在同一行/同一列时，Z 形的共线中间点会被化简掉，结果是一条轴对齐直线段
> （这本身就是正交路由的合法退化，不是错误）。
> 两条约定：同侧多条边按 (节点, 侧) 分组均匀分配锚点，避免共用同一格；锚点
> 吸附到整数格（字符网格上没有半格），绕行中点同样取整。

- `enum class RouteStyle`
- `struct RouteOptions`

### `graph/route/spline.hpp`

> spline.hpp —— 平滑曲线边路由（Catmull-Rom 穿过正交途经点）
>
> 与 route.hpp 的直线/正交一样，输出仍是"格坐标折线"，只是把折线换成平滑曲线：
> 以锚点之间的正交途经点当控制多边形，按弦长自适应采样 Catmull-Rom 曲线，再逐格
> 取整成 **8 连通格序列**（相邻格只差一行/一列/一格对角）。斜向步由既有
> graph/diagrams/internal.hpp 的 segment_char 渲染成 ╱ ╲，横向/纵向渲染成 ─ │，
> 因此本文件只产出几何、不产出字符（与 primitives.hpp 的分工一致）。
>
> 三条刻意约定：
> * **宁可折线也不穿框**：曲线一旦压到任何节点框内部（或已占用栅格），该候选直接
> 作废，回退到同一控制多边形对应的正交折线；正交也不通时回退直线。曲线在格粒度
> 下必然有台阶，回退折线比斜穿节点好。
> * 首末点严格等于锚点：控制多边形以锚点起止，采样后又显式钉死首末格，取整漂移
> 不会传到端点。
> * grid 为空时自建障碍栅格：不穿框是硬约定，不能因为调用方没给栅格就放弃避让
> （这点与 route_edges 不同）。
>
> 自环边（A→A）的锚点会重合，spline 不处理自环，请改用 graph/route/arc.hpp。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `graph/shape/shape.hpp`

> shape.hpp —— 节点形状（字符单元格粒度的轮廓）
>
> 形状只描述"哪些格构成边框、用什么字符"，不含填充与样式决策；绘制由 draw_shape
> 完成。轮廓格同时服务于两件事：绘制，以及占用/命中判定。
>
> 精度说明：这里全部是**字符格粒度**的解析轮廓（逐行算左右边界），不是子像素
> 光栅化。曲线（椭圆/胶囊端）在格粒度下必然有台阶，这是终端字符网格的固有限制，
> 不做假精度；需要更平滑的曲线请走 raster/（盲文/象限）那条路径。

- `class Canvas`
- `enum class ShapeKind`
- `TERMCHART_API void draw_shape(canvas::Canvas& canvas, ShapeKind kind, Rect box, const Style& style)`

### `graph/wiregrid.hpp`

> wiregrid.hpp —— 连线占位栅格（避免路由互相压线）
>
> 路由算法把候选线段先放进 WireGrid 探测：整段可用才真正占用。占用是
> **原子**的——中途碰到已占用的格，整段都不占用并返回 0，便于调用方直接换
> 下一条候选路径重试，不会留下半截占用。

- `class WireGrid`

## render（L14）

### `render/compositor.hpp`

> compositor.hpp —— 多图层合成（把若干 CellBuffer 按偏移叠加成最终帧）
>
> GUI / 重叠元素 / 多 Pass 渲染都需要"图层"概念：本组件把任意数量的图层
> （每个是一个 CellBuffer + 左上角偏移）合成到一张目标缓冲。后绘制的图层覆盖
> 先绘制的；transparent 时，空格单元不覆盖下层（透出底色）。

- `struct Layer`
- `class Compositor`

### `render/damage.hpp`

> damage.hpp —— 脏区域跟踪
>
> 与 diff.hpp 的分工：
> * diff.hpp 回答"两个 buffer 之间哪里变了"（纯函数，可测）；
> * 本文件维护"本帧累计的脏区"（有状态），供 renderer 决定重绘范围与
> 将来 canvas 的部分重绘。
> 存储形态：每行若干条**已合并**的半开区间 [begin, end)。

- `class DamageTracker`

### `render/diff.hpp`

> diff.hpp —— 差分重绘
>
> 纯函数层：输入两个 CellBuffer，输出"变化的连续段"。
> 合并规则：同一行内相邻/重叠的变化段合并成一段（多写一个字节的跳转序列
> 比多写十个字节的样式重置便宜得多）。

- `struct DiffRegion`
- `TERMCHART_API bool identical(const CellBuffer& previous, const CellBuffer& current) noexcept`
- `TERMCHART_API std::vector<DiffRegion> diff(const CellBuffer& previous, const CellBuffer& current, std::uint32_t merge_gap = 4) noexcept`

### `render/present.hpp`

> @concept C-11
> present.hpp —— 呈现单入口与 diff/damage 两策略（规格 1.8.1–1.8.11 / 1.14.7 / 1.27.5，header-only）
>
> 所有呈现都走 present(surface, root, strategy)，函数级特化只允许在 detail::present_impl。
> 光标不是 patch 的一部分——它单独发序列，否则每次移动光标都会污染 diff。

- `enum class PresentStrategy : std::uint8_t`
- `struct DirtyFlags`
- `enum class ForceFullReason : std::uint8_t`
- `class DamageVerifier`
- `struct CursorUpdate`

### `render/renderer.hpp`

> renderer.hpp —— 终端实时渲染管线（输出点）
>
> 终端实时路径的最后一环：CellBuffer → 增量字节流。
> * 持有 prev 状态与 damage 跟踪，因此**一帧只输出变化的部分**；
> * 与 snapshot 导出（backend/snapshot/*）的区别就在"有 prev 状态、有 diff"；
> * 本类只生成字节，不写 stdout —— 写由 api/print.hpp 或调用方负责，
> 于是渲染在 CI / headless / 单元测试里完全可用。

- `class Renderer`

### `render/sgr.hpp`

> sgr.hpp —— SGR（颜色 / 属性）序列的**唯一生成点**
>
> 阶段 1 的硬决策（ROADMAP R2）：所有 SGR 只从这里出去。
> * 终端实时路径（render/renderer.hpp）用它；
> * snapshot 导出（backend/snapshot/ansi_backend.hpp）也用它 —— 为此登记了
> 唯一收窄边 `backend/snapshot/ansi_backend > render/sgr`（见 cmake/TermchartModules.cmake）。
> 后果：改序列化规则只需改本文件，所有路径同步生效，不会出现"两套 SGR"。

- `TERMCHART_API void append_style(std::string& out, const Style& style, ColorDepth depth) noexcept`
- `TERMCHART_API std::string style_sequence(const Style& style, ColorDepth depth) noexcept`
- `TERMCHART_API void append_style_delta(std::string& out, const Style& from, const Style& to, ColorDepth depth) noexcept`
- `TERMCHART_API std::string reset() noexcept`
- `TERMCHART_API void append_attr_off(std::string& out, AttrMask off_bits) noexcept`
- `TERMCHART_API void append_attr_on(std::string& out, AttrMask on_bits) noexcept`
- `TERMCHART_API void append_color_params(std::string& out, const Color& color, bool foreground, ColorDepth depth) noexcept`

## interaction（L15）

### `interaction/brush.hpp`

> brush.hpp —— 刷选（数据点集的"笔刷式"吸附多选）
>
> 职责切分（为什么单开一个文件）：
> * 只做"指针途经了哪些点"这一件事：给定 (数据坐标, payload) 点集，按吸附
> 半径把落笔/拖动途经的点收进选中集。不碰终端、不碰渲染、不认识图表类型，
> 只依赖 L0 的 Point —— 与 zoom/pan/select 同族的纯几何交互组件。
> * "事件 → 手势"的路由（按下/拖动/松开映射到 begin/stroke/end）由上层或
> immediate.hpp 完成；本类只吃几何量，可在无终端的单测里完整驱动。
>
> 手势模型（三段：落笔 → 途经 → 提笔）：
> * begin(p)    进入刷选态，并按 p 吸附一次；
> * stroke(p)   仅刷选态有效：途经吸附（未 begin 时是 no-op，防呆）；
> * end()       退出刷选态；选中集**保留**供查询（像画笔提笔，画不擦）。
>
> 不变量（构造后与每次状态变更后都维持）：
> * selected() 的顺序 = 各 payload 的**首次吸附顺序**，且无重复：同一
> payload 对应的多个点、或同一点被反复途经，都只记一次；
> * 选中集只增不减（begin 不清空上一笔——"刷"是累积语义，多笔画选多个
> 区域后统一读出），唯一的减少途径是 clear()；
> * set_items() 随时可换点集，不改变当前选中集与手势状态（选中集按
> payload 记录，与点集解耦；被移除点的 payload 仍留在选中集里）。
>
> 退化输入（明确不吸附、不改选中集；无需特判，比较语义天然给出）：
> * radius 非有限（NaN/Inf）：半径平方为 NaN，所有距离比较为 false，
> 永不吸附；
> * radius = 0：仅与点精确重合时吸附（精确拾取）；radius < 0：平方后与
> |radius| 等价；
> * 指针坐标或点坐标非有限：距离比较为 false，不吸附、不崩溃。

- `struct BrushOptions`
- `class Brush`

### `interaction/chord_timeout.hpp`

> @concept C-03 C-07
> chord_timeout.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：chord_timeout 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ChordTimeoutComponent final : public ::termchart::core::ComponentIdentity<ChordTimeoutComponent>, public ::termchart::core::NodeHandleHolder<ChordTimeoutComponent>`

### `interaction/crosshair.hpp`

> crosshair.hpp —— 十字准线（悬停读数覆盖层）
>
> 职责：把一次"悬停/定位"落成画布上的水平 + 垂直准线（可选轴侧读数），并在
> 下一次绘制或 clear() 时**精确还原**被改写的格 —— 否则悬停一次就永久污染画布
> （覆盖层必须能在撤销时把原字符与样式逐格放回去）。这是本类唯一的核心不变量。
>
> 与既有模块的关系：
> * 只依赖 L0/L10（core + canvas），不碰 render / term / 终端；
> * 不拥有画布，只在调用方传入的 Canvas 上叠加，故可在无终端单测里完整驱动。
>
> 叠加口径（默认"保留数据字符、只改样式/背景"）：
> * preserve_data == true（默认）：准线经过的格**保留 cp**，只把样式换成
> "原样式叠加 line_style"（line_style 里未指定的前景/背景保持原值，属性位按
> 或并入）。于是折线/柱状的数据字符不会被准线吃掉，只被高亮。
> * preserve_data == false：写入连接字符（交叉点 cross_cp，横线 horizontal_cp，
> 竖线 vertical_cp），整格换成 line_style。
>
> 裁剪与退化口径：
> * 准线**严格**裁剪在 plot_rect 内（半开区间 [x, x+w) × [y, y+h)）：区外一格不写；
> * at 落在 plot_rect 外，或 plot_rect 任一方向不足 2 格（退化成点/线段，失去
> "十字"语义）→ 明确不画、返回 false（对应"绘图区只有 1 格"的退化输入）；
> * readout 是**唯一**允许落在绘图区外的元素（画在轴侧，即绘图区下边框的下方），
> 仍由画布裁剪兜底；默认 show_readout == false，需要读数时显式打开——
> 这样"draw 只改绘图区内的格"在默认配置下是硬不变量。

- `struct CrosshairOptions`
- `class Crosshair`

### `interaction/data_zoom.hpp`

> data_zoom.hpp —— 数据轴范围滑块（DataZoom，纯几何 1D 组件）
>
> 终端图里"缩略窗口滑块"的本质：在数据轴 [data_min, data_max] 上开一个可见窗口
> [window_min, window_max]，并在一条屏幕"轨道"（Rect）上把它画成可拖拽的手柄盒。
> 用户拖左/右端点改窗口宽度、拖窗体内平移窗口；本类只吃几何量，不碰终端、不碰
> 渲染、不认识图表类型，依赖 L0 的 Point/Rect，与 zoom/pan/brush 同族——
> 可在无终端的单测里完整驱动，GUI/TUI 共用。
>
> 谁把窗口接到图上：调用方拿到 window_min()/window_max() 后，去改对应比例尺的
> domain（或 interaction::Viewport 的可见矩形）；本类不替你改任何下游状态。
>
> 不变量（构造后与每次状态变更后都维持）：
> * 窗口始终完全落在数据界内：data_min <= window_min <= window_max <= data_max；
> * 窗口跨度 >= min_window（数据量纲），且恒 <= 数据界跨度；
> * 退化输入（数据界零跨度 / NaN·Inf / 轨道零长度）明确不改状态或取恒等值。

- `enum class ZoomAxis : std::uint8_t`
- `struct DataZoomOptions`
- `class DataZoom`

### `interaction/detail/overlay_cells.hpp`

> overlay_cells.hpp —— 覆盖层的"改写格簿记"共享实现（interaction 模块私有 detail）
>
> 为什么单独抽出来：crosshair 与 tooltip 都要"记住被覆盖的格 → 精确还原"，此前
> 各自复制了一份（~25 行）。还原口径一旦分叉，就会出现"某个覆盖层悬浮一次永久污染
> 画布"的隐形 bug，且很难被单测发现。把唯一一份算法放这里，两个覆盖层共用。
>
> 为什么用模板而不是具体类型：两个覆盖层各自持有**私有嵌套**的 Patch 结构体
> （仅存 x/y/原格），以 Patch 作模板参数即可在**不改动各自公开头**的前提下复用；
> 本头从而不引入任何具体类型、不产生外部符号（纯模板 + inline）。
>
> 物理布局：本头位于 include/.../detail/，按仓库约定 header-only、无同名 .cpp。
> tools/check_header_only.py 只豁免**顶层** detail/，故本头已登记在 cmake/header_only.txt。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `interaction/dispatcher.hpp`

> dispatcher.hpp —— 事件分发（订阅顺序即优先级，被消费即停）

- `class Dispatcher`

### `interaction/event.hpp`

> event.hpp —— 输入事件变体（header-only）
>
> Event 用 std::variant 表达"按键 / 鼠标 / 尺寸 / 焦点 / 粘贴"五类事件；
> variant 的 index() 即 EventKind，与 EventKind 的枚举顺序一一对应。

- `struct ResizeEvent`
- `struct FocusEvent`
- `struct PasteEvent`
- `enum class EventKind : std::uint8_t`

### `interaction/focus.hpp`

> focus.hpp —— 焦点管理（在给定的可聚焦顺序上前后移动）
>
> S0 改动：焦点身份从 `uint32_t` 改为 64 位代际句柄 `core::NodeHandle`。
> 理由是焦点链**跨帧持有身份**——32 位槽位在虚拟化列表里每秒被复用数百次，
> 焦点会"悄悄跳到另一个节点上"。句柄带代际，槽回收后旧句柄自然失配。
>
> 本文件仍不遍历控件树：谁来给顺序由调用方决定（widget 层收 `TabStop` 后
> 用 widget/focus_order.hpp 排序，再交给这里）。

- `class FocusChain`

### `interaction/highlight.hpp`

> highlight.hpp —— 悬停高亮 + 锚点放大（纯状态，不吃 Event）
>
> 职责切分（为什么单开一个文件）：
> * "悬停到哪个数据点 + 以该点为中心看多大范围"是纯几何/纯状态问题，与终端、
> 渲染管线、具体图表类型统统无关，只依赖 L0 的 Point/Rect。
> * 本文件不直接消费 Event：由上层（immediate/调用方）把鼠标事件翻译成
> set_hover/clear 调用。payload 是**不透明 id**（同 chart::HitRegion 的
> 契约），本文件只原样存取，不解释含义。
>
> 不变量（每次状态变更后都维持）：
> * active() == true 当且仅当最近一次 set_hover 之后未 clear；
> * active() == false 时 payload() 恒为 0（悬停无对象即无 id）；
> * options().magnify **原样保存**，不归一化——"<=1 或非有限视为不放大"
> 是 magnified_around 的判定规则，不是存储规则。
>
> 退化输入（明确不改状态）：
> * set_hover 传入非有限坐标：视为无效悬停，**不改任何状态**
> （此前的悬停保持有效，不会因一条坏事件被清掉）；
> * magnified_around：magnify <= 1 / 非有限、visible 为空矩形、或当前未
> 悬停（无锚点即无放大中心）时，**原样返回 visible**。

- `struct HighlightOptions`
- `class Highlight`

### `interaction/hit_test.hpp`

> hit_test.hpp —— 命中测试（只做几何，禁图表名）
>
> 约束（ROADMAP 阶段 3）：本文件**不得出现任何图表类型名**。它只调用
> chart::HitRegion 的几何接口（形状判定封装在 HitRegion::contains 内），
> 因此新增图表类型不需要改这里——这正是"通用 HitRegion"的意义。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `interaction/immediate.hpp`

> immediate.hpp —— 即时模式绑定（Event 流 → 交互组件的最小路由层）
>
> 职责切分（为什么单开一个文件）：
> * 只做路由与簿记：维护最近鼠标位置与按键按下集合，把 Event 流翻译成
> Viewport（滚轮缩放 + 拖拽平移）与 BoxSelect（框选三段）的状态变更。
> 不持有终端、不绘制、不认识图表类型；组件状态都在调用方手里
> （参照 Dear ImGui 的"每帧重放"：本类自身不沉淀任何图表状态）。
> * 复用既有组件而非重写：平移语义交给 PanGesture（drag_into 的
> "内容跟随指针"与未拖拽 no-op 被原样尊重），框选三段交给
> BoxSelect（select.hpp，begin/update/end），本文件只补"按键归属
> 哪个手势"的判定。
>
> 滚轮策略（为什么用滚轮动作而不是 Key '+'/'-'）：
> MouseEvent 没有 wheel 数值字段，但有 MouseAction::ScrollUp/ScrollDown
> —— 它们就是滚轮事件本身，比 Key 事件 '+'/'-' 更贴近 wheel_step
> "滚轮缩放因子"的语义，故采用滚轮动作：
> * ScrollUp   → zoom_at(+wheel_step, 鼠标位置)   （放大，看得更细）
> * ScrollDown → zoom_at(1/wheel_step, 鼠标位置)  （缩小，回看全局）
>
> 按键编号：以 mouse.hpp 的 MouseButton 为准（None=0/Left=1/Middle=2/
> Right=3）。bindings 的缺省值是刻意的：pan_button=1（左键拖拽平移），
> select_button=0（= None，即**缺省不启用框选**）——两者都缺省到左键会
> 让拖拽与框选互相打架，调用方要框选须显式给 select_button 分配按键
> （通常右键 3）。button == None 的 Press/Release 事件被整体忽略。
>
> 坐标系约定：feed() 不做"终端格坐标 → 数据坐标"换算，鼠标格坐标被原样
> 当作数据坐标喂给 Viewport/BoxSelect（与 pan.hpp 的纯几何约定一致）；
> 两者尺度不同时由调用方先行换算。
>
> 不变量：
> * mouse() 是最近一次鼠标事件的坐标（未收到过为 {0,0}）；
> * 按键按下集合只由 Press/Release 翻转，Move/Scroll 不改变按键状态；
> * 非鼠标事件（Key/Resize/Focus/Paste）不改变任何状态。
>
> 退化输入：
> * wheel_step 非有限或 <= 0：滚轮事件被整体忽略（不调用 zoom_at，
> 即使 zoom_at 自身也能拒绝这些值——双保险，见契约"非有限值不调用"）；
> * 未按下对应按键时，Move 不驱动视口/框选（PanGesture::drag_to 返回
> nullopt、BoxSelect::update no-op 的语义被尊重）。

- `struct ImmediateBindings`
- `class ImmediateContext`

### `interaction/input.hpp`

> input.hpp —— 原始输入字节缓冲（攒字节，解析交给 InputParser）

- `class Input`

### `interaction/input_parser.hpp`

> input_parser.hpp —— 字节流状态机：终端输入字节 → Event
>
> 解析 ASCII、UTF-8、CSI（方向键/功能键/Home/End/PageUp…）、SS3（F1–F4）、
> SGR 鼠标（ESC [ < b ; x ; y M/m）、OSC（跳过）、Alt+字符、Ctrl+字母。
> 不完整序列留在内部缓冲，等后续字节——这是流式解析的必备性质（read() 可能
> 把一条序列切成两半）。
>
> 但缓冲是**有上限的**（`kMaxPendingBytes`）：积压超过上限说明收到的不是"还没收完
> 的一条序列"，而是垃圾或恶意输入（例如 `ESC ]` 之后跟着无穷多个字节，永远等不到
> OSC 终止符）。此时**丢弃缓冲并跳到下一个 ESC 重新同步**，避免内存无界增长，也避免
> 把被丢弃序列的中段当成按键产出伪事件。
>
> 代价要说清楚：超过上限的**合法**长序列也会被丢弃（例如 iTerm2 内联图像的 base64
> 负载本身就可能大于 256 KiB）。本库的解析器本来就不产出 OSC 内容事件，所以常规用法
> 不受影响；若你的应用需要接收这种超长 OSC，请在应用层单独处理，或调大这个常量。

- `class InputParser`

### `interaction/key.hpp`

> key.hpp —— 按键定义（header-only 值类型）

- `enum class Key`
- `struct KeyEvent`

### `interaction/key_chord.hpp`

> @concept C-03 C-07
> key_chord.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：key_chord 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class KeyChordComponent final : public ::termchart::core::ComponentIdentity<KeyChordComponent>, public ::termchart::core::NodeHandleHolder<KeyChordComponent>`

### `interaction/keymap.hpp`

> @concept C-03 C-07
> keymap.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：keymap 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class KeymapComponent final : public ::termchart::core::ComponentIdentity<KeymapComponent>, public ::termchart::core::NodeHandleHolder<KeymapComponent>`

### `interaction/keymap_presets.hpp`

> @concept C-03 C-07
> keymap_presets.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：keymap_presets 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class KeymapPresetsComponent final : public ::termchart::core::ComponentIdentity<KeymapPresetsComponent>, public ::termchart::core::NodeHandleHolder<KeymapPresetsComponent>`

### `interaction/legend_toggle.hpp`

> legend_toggle.hpp —— 图例点击切换
>
> 职责切分：图例的**画**归渲染侧（chart/backend 想怎么画都行），本文件只管
> "点了图例之后系列可见性怎么变"。交互层不知道"系列"是什么——它只维护
> id → 可见性 的映射，而 id 的语义由登记方（把图例项的 HitRegion payload
> 设成 series id 的人）决定。这与 hit_test 的"不透明 payload"约定一致。
>
> 不变量：
> * 未登记的 id 视为可见（visible() 返回 true）——这样新增系列不需要先登记；
> * click() 只在 id 已登记且状态真的翻转时返回 true（供调用方决定要不要重绘）；
> * hidden() 的顺序与登记顺序一致（渲染侧可以稳定地画"已隐藏"角标）。
>
> 退化输入：payload == 0 是 HitRegion 的默认值，**不**当作合法系列 id
> （登记时 id 为 0 会被拒绝），避免"点中了没登记的图元却切掉了某个系列"。

- `class LegendToggle`

### `interaction/mouse.hpp`

> mouse.hpp —— 鼠标事件（header-only 值类型）

- `enum class MouseButton`
- `enum class MouseAction`
- `struct MouseEvent`

### `interaction/pan.hpp`

> pan.hpp —— 平移手势（纯几何拖拽状态机）
>
> 为什么与 zoom.hpp 分开：缩放是"换视口"的状态变换，拖拽是"把指针运动折算成位移"
> 的输入状态机，两者生命周期与依赖都不同（拖拽要记按下/释放）。
>
> 只吃几何量：本文件不碰终端、不碰渲染，也不做"终端格坐标 → 数据坐标"换算——
> 那步由上层用 Viewport 的映射函数完成。这样手势可在无终端的单测里完整驱动。
>
> 方向约定：拖拽采用"内容跟随指针"（像抓住地图拖动）。指针位移 (dx,dy) 对应视口
> 平移 (-dx,-dy)；drag_to() 返回**原始指针增量**，drag_into() 已封装这个取反。

- `class PanGesture`

### `interaction/repeat_last.hpp`

> @concept C-03 C-07
> repeat_last.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：repeat_last 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class RepeatLastComponent final : public ::termchart::core::ComponentIdentity<RepeatLastComponent>, public ::termchart::core::NodeHandleHolder<RepeatLastComponent>`

### `interaction/route.hpp`

> route.hpp —— 两阶段事件路由（捕获向下 → 目标 → 冒泡向上）
>
> Textual 的 message pump 有 capture/bubble 两趟；termchart 的 Dispatcher 是
> 单阶段"订阅顺序 + 消费即停"。本文件补一个不依赖 widget(L18) 的纯路由接口：
> interaction(L15) 只认识路径上的节点，Widget 在 L18 实现该接口。
> 路径由调用方给出（根 → 叶），本文件不负责控件树遍历。

- `class RouteNode`

### `interaction/select.hpp`

> select.hpp —— 框选状态机（按下 → 拖动 → 松开/取消，纯几何，不吃 Event）
>
> 职责切分（为什么单开一个文件）：
> * "拖出一个正矩形并回报框内数据点的 id"与终端、渲染管线、具体图表类型
> 统统无关，只依赖 L0 的 Point/Rect 与不透明 payload id。
> * 本文件不直接消费 Event：由上层（immediate/调用方）把鼠标事件翻译成
> begin/update/end/cancel 调用。
>
> 状态机（两态：空闲 / 拖拽中）：
> * begin(start)      空闲 → 拖拽中；**拖拽中重复 begin 视为重新起笔**，
> 起点重置、已积累的矩形作废；
> * update(current)   仅拖拽中有效：更新当前点并使矩形可查询；
> 空闲时是 **no-op**（防呆：不允许凭空"继续拖"）；
> * end()             拖拽中 → 空闲；矩形**保留**供查询（松开后仍要高亮框内点）；
> 空闲时是 no-op；
> * cancel()          任何态 → 空闲并**清空矩形**（ESC 语义：什么都别选）。
>
> 不变量：
> * has_rect() == true 当且仅当"拖拽中发生过至少一次 update"且此后未 cancel
> （纯点击、只 begin 未拖动不算矩形——零面积矩形没有框选意义）；
> * rect() 始终是归一化正矩形（x/y 为左上角、宽高非负），与 Rect 约定一致；
> * active() == true 时 has_rect() 可以为 false（刚 begin 还没动）。
>
> 边界判定：payloads_inside 与 Rect::contains 的闭-开语义一致
> （含左/上边界，不含右/下边界），从而与 HitRegion 的矩形命中可互推。

- `class BoxSelect`

### `interaction/selection.hpp`

> selection.hpp —— 终端格矩形文本选区 + OSC52 复制
>
> Textual 的拖选/双击选词在 C++ 侧翻译为"格坐标矩形选区"：按下起点、拖拽
> 更新终点、松手定稿；提取按行拼接（含空格、跳过宽字符续接格 U'\0'）。
> 复制只生成 OSC52 序列（term::clipboard 已有写/读原语），是否生效由终端决定。

- `struct TextSelection`
- `void begin_selection(TextSelection& selection, Point at) noexcept`
- `void update_selection(TextSelection& selection, Point at) noexcept`
- `void end_selection(TextSelection& selection) noexcept`

### `interaction/spatial_index.hpp`

> spatial_index.hpp —— 命中区域的空间哈希索引（"建一次、查多次"场景）
>
> 与 hit_test.hpp 的一次性线性扫描互补：当同一批 HitRegion 要被反复查询
> （GUI 悬停、鼠标连续移动、大散点图），先把区域装进 HitIndex，查询从 O(N)
> 降为近似 O(1)。现有 topmost_hit/hit_payloads 完全不改，调用方可按需 opt-in。
>
> 语义与 hit_test.hpp **逐位一致**：topmost 取最后登记者，payloads 自下而上。
> 索引内部持有 regions 的快照（不借用调用方 vector），因此不会因调用方
> 重建区域而悬垂；需要更新时显式 reset()。

- `class HitIndex`

### `interaction/tooltip.hpp`

> tooltip.hpp —— 悬停数据标签（带边框的小浮层）
>
> 职责：给定锚点格 + 文本，在画布上画一个带边框、可多行的浮层；并在 clear() 或
> 下一次 draw() 时**精确还原**被改写的格（否则悬浮一次就永久污染画布）。
>
> 定位规则（复用 layout/label_avoid 的既有思路/实现）：
> * 候选顺序：右上 → 左上 → 右下 → 左下（角位，而非 label_avoid 的边位）；
> * "可用"的判定**直接调用** layout::place_label_avoiding —— 把候选矩形反推成它
> 的"右"候选来做探测，因此重叠判定、gap、半开区间与越界规则完全复用，不另写一套；
> * 锚点格恒计入占用集，故浮层**永不覆盖锚点**；
> * 四角都不可用 → 返回 placed=false 且**不改画布**（对应"宽度不足以放任何浮层"
> 与"锚点在画布外"的退化输入），而不是硬塞。
>
> 宽度：按 util::display_width（宽字符算 2 列）计算；超过 max_width 时按显示宽度
> 截断并追加省略号（用 prefix_by_width，绝不切在组合记号中间），既有边框也不会被撑破。

- `struct TooltipOptions`
- `struct TooltipPlacement`
- `class Tooltip`

### `interaction/zoom.hpp`

> zoom.hpp —— 视口（数据坐标里的可见矩形）与缩放
>
> 职责切分（为什么单开一个文件）：
> * 图表的"缩放"本质是"在数据坐标里换一个更小/更大的可见矩形"，这与终端、
> 渲染管线、具体图表类型统统无关，故只依赖 L0 的 Point/Rect，谁都能用。
> * 平移（含拖拽手势）另见 pan.hpp；本文件只负责"视口 + 缩放"这一半。
>
> 不变量（构造后与每次状态变更后都维持）：
> * visible() 始终完全落在 data_bounds 内 —— 不会露出界外空白；
> * 任一方向的可见跨度 ∈ [min(min_span, data 该方向跨度), data 该方向跨度]。
> 即 data_bounds 比 min_span 还窄时以 data_bounds 为准（数据界优先于最小跨度）。

- `struct ViewportOptions`
- `class Viewport`

## backend（L16）

### `backend/adapter/ansi/alter_screen.hpp`

> @concept C-08 C-09
> alter_screen.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：alter_screen 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class AlterScreenComponent final : public ::termchart::core::ComponentIdentity<AlterScreenComponent>, public ::termchart::core::NodeHandleHolder<AlterScreenComponent>`

### `backend/adapter/ansi/box_drawing.hpp`

> @concept C-08 C-09
> box_drawing.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：box_drawing 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class BoxDrawingComponent final : public ::termchart::core::ComponentIdentity<BoxDrawingComponent>, public ::termchart::core::NodeHandleHolder<BoxDrawingComponent>`

### `backend/adapter/ansi/braille_canvas.hpp`

> @concept C-08 C-09
> braille_canvas.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：braille_canvas 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class BrailleCanvasComponent final : public ::termchart::core::ComponentIdentity<BrailleCanvasComponent>, public ::termchart::core::NodeHandleHolder<BrailleCanvasComponent>`

### `backend/adapter/ansi/char_frame.hpp`

> @concept C-08 C-09
> char_frame.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：char_frame 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class CharFrameComponent final : public ::termchart::core::ComponentIdentity<CharFrameComponent>, public ::termchart::core::NodeHandleHolder<CharFrameComponent>`

### `backend/adapter/ansi/color_quantize.hpp`

> @concept C-08 C-09
> color_quantize.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：color_quantize 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ColorQuantizeComponent final : public ::termchart::core::ComponentIdentity<ColorQuantizeComponent>, public ::termchart::core::NodeHandleHolder<ColorQuantizeComponent>`

### `backend/adapter/ansi/cursor.hpp`

> @concept C-08 C-09
> cursor.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：cursor 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class CursorComponent final : public ::termchart::core::ComponentIdentity<CursorComponent>, public ::termchart::core::NodeHandleHolder<CursorComponent>`

### `backend/adapter/ansi/damage_flush.hpp`

> @concept C-08 C-09
> damage_flush.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：damage_flush 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class DamageFlushComponent final : public ::termchart::core::ComponentIdentity<DamageFlushComponent>, public ::termchart::core::NodeHandleHolder<DamageFlushComponent>`

### `backend/adapter/ansi/double_buffer.hpp`

> @concept C-08 C-09
> double_buffer.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：double_buffer 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class DoubleBufferComponent final : public ::termchart::core::ComponentIdentity<DoubleBufferComponent>, public ::termchart::core::NodeHandleHolder<DoubleBufferComponent>`

### `backend/adapter/ansi/draw_fill.hpp`

> @concept C-08 C-09
> draw_fill.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：draw_fill 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class DrawFillComponent final : public ::termchart::core::ComponentIdentity<DrawFillComponent>, public ::termchart::core::NodeHandleHolder<DrawFillComponent>`

### `backend/adapter/ansi/draw_line.hpp`

> @concept C-08 C-09
> draw_line.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：draw_line 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class DrawLineComponent final : public ::termchart::core::ComponentIdentity<DrawLineComponent>, public ::termchart::core::NodeHandleHolder<DrawLineComponent>`

### `backend/adapter/ansi/draw_text.hpp`

> @concept C-08 C-09
> draw_text.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：draw_text 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class DrawTextComponent final : public ::termchart::core::ComponentIdentity<DrawTextComponent>, public ::termchart::core::NodeHandleHolder<DrawTextComponent>`

### `backend/adapter/ansi/focus_report.hpp`

> @concept C-08 C-09
> focus_report.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：focus_report 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class FocusReportComponent final : public ::termchart::core::ComponentIdentity<FocusReportComponent>, public ::termchart::core::NodeHandleHolder<FocusReportComponent>`

### `backend/adapter/ansi/image_fallback.hpp`

> @concept C-08 C-09
> image_fallback.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：image_fallback 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ImageFallbackComponent final : public ::termchart::core::ComponentIdentity<ImageFallbackComponent>, public ::termchart::core::NodeHandleHolder<ImageFallbackComponent>`

### `backend/adapter/ansi/keymap_ansi.hpp`

> @concept C-08 C-09
> keymap_ansi.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：keymap_ansi 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class KeymapAnsiComponent final : public ::termchart::core::ComponentIdentity<KeymapAnsiComponent>, public ::termchart::core::NodeHandleHolder<KeymapAnsiComponent>`

### `backend/adapter/ansi/mouse_report.hpp`

> @concept C-08 C-09
> mouse_report.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：mouse_report 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class MouseReportComponent final : public ::termchart::core::ComponentIdentity<MouseReportComponent>, public ::termchart::core::NodeHandleHolder<MouseReportComponent>`

### `backend/adapter/ansi/paste_bracket.hpp`

> @concept C-08 C-09
> paste_bracket.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：paste_bracket 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class PasteBracketComponent final : public ::termchart::core::ComponentIdentity<PasteBracketComponent>, public ::termchart::core::NodeHandleHolder<PasteBracketComponent>`

### `backend/adapter/ansi/refresh_policy.hpp`

> @concept C-08 C-09
> refresh_policy.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：refresh_policy 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class RefreshPolicyComponent final : public ::termchart::core::ComponentIdentity<RefreshPolicyComponent>, public ::termchart::core::NodeHandleHolder<RefreshPolicyComponent>`

### `backend/adapter/ansi/resize_handler.hpp`

> @concept C-08 C-09
> resize_handler.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：resize_handler 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ResizeHandlerComponent final : public ::termchart::core::ComponentIdentity<ResizeHandlerComponent>, public ::termchart::core::NodeHandleHolder<ResizeHandlerComponent>`

### `backend/adapter/ansi/size_probe.hpp`

> @concept C-08 C-09
> size_probe.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：size_probe 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class SizeProbeComponent final : public ::termchart::core::ComponentIdentity<SizeProbeComponent>, public ::termchart::core::NodeHandleHolder<SizeProbeComponent>`

### `backend/adapter/ansi/surface.hpp`

> @concept C-08 C-09
> surface.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：surface 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class SurfaceComponent final : public ::termchart::core::ComponentIdentity<SurfaceComponent>, public ::termchart::core::NodeHandleHolder<SurfaceComponent>`

### `backend/adapter/ansi/title.hpp`

> @concept C-08 C-09
> title.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：title 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TitleComponent final : public ::termchart::core::ComponentIdentity<TitleComponent>, public ::termchart::core::NodeHandleHolder<TitleComponent>`

### `backend/adapter/headless/assert_hooks.hpp`

> @concept C-08
> assert_hooks.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：assert_hooks 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class AssertHooksComponent final : public ::termchart::core::ComponentIdentity<AssertHooksComponent>, public ::termchart::core::NodeHandleHolder<AssertHooksComponent>`

### `backend/adapter/headless/caps_override.hpp`

> @concept C-08
> caps_override.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：caps_override 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class CapsOverrideComponent final : public ::termchart::core::ComponentIdentity<CapsOverrideComponent>, public ::termchart::core::NodeHandleHolder<CapsOverrideComponent>`

### `backend/adapter/headless/diff_hook.hpp`

> @concept C-08
> diff_hook.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：diff_hook 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class DiffHookComponent final : public ::termchart::core::ComponentIdentity<DiffHookComponent>, public ::termchart::core::NodeHandleHolder<DiffHookComponent>`

### `backend/adapter/headless/fake_clock_bridge.hpp`

> @concept C-08
> fake_clock_bridge.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：fake_clock_bridge 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class FakeClockBridgeComponent final : public ::termchart::core::ComponentIdentity<FakeClockBridgeComponent>, public ::termchart::core::NodeHandleHolder<FakeClockBridgeComponent>`

### `backend/adapter/headless/fake_input.hpp`

> @concept C-08
> fake_input.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：fake_input 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class FakeInputComponent final : public ::termchart::core::ComponentIdentity<FakeInputComponent>, public ::termchart::core::NodeHandleHolder<FakeInputComponent>`

### `backend/adapter/headless/frame_capture.hpp`

> @concept C-08
> frame_capture.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：frame_capture 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class FrameCaptureComponent final : public ::termchart::core::ComponentIdentity<FrameCaptureComponent>, public ::termchart::core::NodeHandleHolder<FrameCaptureComponent>`

### `backend/adapter/headless/golden_writer.hpp`

> @concept C-08
> golden_writer.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：golden_writer 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class GoldenWriterComponent final : public ::termchart::core::ComponentIdentity<GoldenWriterComponent>, public ::termchart::core::NodeHandleHolder<GoldenWriterComponent>`

### `backend/adapter/headless/locale_fix.hpp`

> @concept C-08
> locale_fix.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：locale_fix 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class LocaleFixComponent final : public ::termchart::core::ComponentIdentity<LocaleFixComponent>, public ::termchart::core::NodeHandleHolder<LocaleFixComponent>`

### `backend/adapter/headless/matrix_runner.hpp`

> @concept C-08
> matrix_runner.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：matrix_runner 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class MatrixRunnerComponent final : public ::termchart::core::ComponentIdentity<MatrixRunnerComponent>, public ::termchart::core::NodeHandleHolder<MatrixRunnerComponent>`

### `backend/adapter/headless/report.hpp`

> @concept C-08
> report.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：report 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ReportComponent final : public ::termchart::core::ComponentIdentity<ReportComponent>, public ::termchart::core::NodeHandleHolder<ReportComponent>`

### `backend/adapter/headless/seed_fix.hpp`

> @concept C-08
> seed_fix.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：seed_fix 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class SeedFixComponent final : public ::termchart::core::ComponentIdentity<SeedFixComponent>, public ::termchart::core::NodeHandleHolder<SeedFixComponent>`

### `backend/adapter/headless/surface.hpp`

> @concept C-08
> surface.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：surface 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class SurfaceComponent final : public ::termchart::core::ComponentIdentity<SurfaceComponent>, public ::termchart::core::NodeHandleHolder<SurfaceComponent>`

### `backend/adapter/png/antialias.hpp`

> @concept C-08 C-11
> antialias.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：antialias 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class AntialiasComponent final : public ::termchart::core::ComponentIdentity<AntialiasComponent>, public ::termchart::core::NodeHandleHolder<AntialiasComponent>`

### `backend/adapter/png/blend.hpp`

> @concept C-08 C-11
> blend.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：blend 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class BlendComponent final : public ::termchart::core::ComponentIdentity<BlendComponent>, public ::termchart::core::NodeHandleHolder<BlendComponent>`

### `backend/adapter/png/clip_mask.hpp`

> @concept C-08 C-11
> clip_mask.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：clip_mask 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ClipMaskComponent final : public ::termchart::core::ComponentIdentity<ClipMaskComponent>, public ::termchart::core::NodeHandleHolder<ClipMaskComponent>`

### `backend/adapter/png/dither.hpp`

> @concept C-08 C-11
> dither.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：dither 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class DitherComponent final : public ::termchart::core::ComponentIdentity<DitherComponent>, public ::termchart::core::NodeHandleHolder<DitherComponent>`

### `backend/adapter/png/dpi.hpp`

> @concept C-08 C-11
> dpi.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：dpi 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class DpiComponent final : public ::termchart::core::ComponentIdentity<DpiComponent>, public ::termchart::core::NodeHandleHolder<DpiComponent>`

### `backend/adapter/png/font_resolve.hpp`

> @concept C-08 C-11
> font_resolve.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：font_resolve 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class FontResolveComponent final : public ::termchart::core::ComponentIdentity<FontResolveComponent>, public ::termchart::core::NodeHandleHolder<FontResolveComponent>`

### `backend/adapter/png/gamma.hpp`

> @concept C-08 C-11
> gamma.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：gamma 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class GammaComponent final : public ::termchart::core::ComponentIdentity<GammaComponent>, public ::termchart::core::NodeHandleHolder<GammaComponent>`

### `backend/adapter/png/glyph_raster.hpp`

> @concept C-08 C-11
> glyph_raster.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：glyph_raster 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class GlyphRasterComponent final : public ::termchart::core::ComponentIdentity<GlyphRasterComponent>, public ::termchart::core::NodeHandleHolder<GlyphRasterComponent>`

### `backend/adapter/png/hinting.hpp`

> @concept C-08 C-11
> hinting.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：hinting 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class HintingComponent final : public ::termchart::core::ComponentIdentity<HintingComponent>, public ::termchart::core::NodeHandleHolder<HintingComponent>`

### `backend/adapter/png/line_raster.hpp`

> @concept C-08 C-11
> line_raster.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：line_raster 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class LineRasterComponent final : public ::termchart::core::ComponentIdentity<LineRasterComponent>, public ::termchart::core::NodeHandleHolder<LineRasterComponent>`

### `backend/adapter/png/painter.hpp`

> @concept C-08 C-11
> painter.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：painter 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class PainterComponent final : public ::termchart::core::ComponentIdentity<PainterComponent>, public ::termchart::core::NodeHandleHolder<PainterComponent>`

### `backend/adapter/png/path_fill.hpp`

> @concept C-08 C-11
> path_fill.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：path_fill 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class PathFillComponent final : public ::termchart::core::ComponentIdentity<PathFillComponent>, public ::termchart::core::NodeHandleHolder<PathFillComponent>`

### `backend/adapter/png/png_colormap.hpp`

> @concept C-08 C-11
> png_colormap.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：png_colormap 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class PngColormapComponent final : public ::termchart::core::ComponentIdentity<PngColormapComponent>, public ::termchart::core::NodeHandleHolder<PngColormapComponent>`

### `backend/adapter/png/png_scale.hpp`

> @concept C-08 C-11
> png_scale.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：png_scale 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class PngScaleComponent final : public ::termchart::core::ComponentIdentity<PngScaleComponent>, public ::termchart::core::NodeHandleHolder<PngScaleComponent>`

### `backend/adapter/png/snapshot_hook.hpp`

> @concept C-08 C-11
> snapshot_hook.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：snapshot_hook 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class SnapshotHookComponent final : public ::termchart::core::ComponentIdentity<SnapshotHookComponent>, public ::termchart::core::NodeHandleHolder<SnapshotHookComponent>`

### `backend/adapter/png/surface.hpp`

> @concept C-08 C-11
> surface.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：surface 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class SurfaceComponent final : public ::termchart::core::ComponentIdentity<SurfaceComponent>, public ::termchart::core::NodeHandleHolder<SurfaceComponent>`

### `backend/adapter/png/text_layout.hpp`

> @concept C-08 C-11
> text_layout.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：text_layout 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TextLayoutComponent final : public ::termchart::core::ComponentIdentity<TextLayoutComponent>, public ::termchart::core::NodeHandleHolder<TextLayoutComponent>`

### `backend/adapter/tk/native_surface.hpp`

> @concept C-08 C-09
> native_surface.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：native_surface 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class NativeSurfaceComponent final : public ::termchart::core::ComponentIdentity<NativeSurfaceComponent>, public ::termchart::core::NodeHandleHolder<NativeSurfaceComponent>`

### `backend/adapter/tk/surface.hpp`

> @concept C-08 C-09
> surface.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：surface 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class SurfaceComponent final : public ::termchart::core::ComponentIdentity<SurfaceComponent>, public ::termchart::core::NodeHandleHolder<SurfaceComponent>`

### `backend/adapter/tk/tk_canvas.hpp`

> @concept C-08 C-09
> tk_canvas.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_canvas 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkCanvasComponent final : public ::termchart::core::ComponentIdentity<TkCanvasComponent>, public ::termchart::core::NodeHandleHolder<TkCanvasComponent>`

### `backend/adapter/tk/tk_clipboard.hpp`

> @concept C-08 C-09
> tk_clipboard.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_clipboard 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkClipboardComponent final : public ::termchart::core::ComponentIdentity<TkClipboardComponent>, public ::termchart::core::NodeHandleHolder<TkClipboardComponent>`

### `backend/adapter/tk/tk_cursor.hpp`

> @concept C-08 C-09
> tk_cursor.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_cursor 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkCursorComponent final : public ::termchart::core::ComponentIdentity<TkCursorComponent>, public ::termchart::core::NodeHandleHolder<TkCursorComponent>`

### `backend/adapter/tk/tk_dialog.hpp`

> @concept C-08 C-09
> tk_dialog.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_dialog 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkDialogComponent final : public ::termchart::core::ComponentIdentity<TkDialogComponent>, public ::termchart::core::NodeHandleHolder<TkDialogComponent>`

### `backend/adapter/tk/tk_dispatch.hpp`

> @concept C-08 C-09
> tk_dispatch.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_dispatch 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkDispatchComponent final : public ::termchart::core::ComponentIdentity<TkDispatchComponent>, public ::termchart::core::NodeHandleHolder<TkDispatchComponent>`

### `backend/adapter/tk/tk_dnd.hpp`

> @concept C-08 C-09
> tk_dnd.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_dnd 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkDndComponent final : public ::termchart::core::ComponentIdentity<TkDndComponent>, public ::termchart::core::NodeHandleHolder<TkDndComponent>`

### `backend/adapter/tk/tk_dpi.hpp`

> @concept C-08 C-09
> tk_dpi.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_dpi 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkDpiComponent final : public ::termchart::core::ComponentIdentity<TkDpiComponent>, public ::termchart::core::NodeHandleHolder<TkDpiComponent>`

### `backend/adapter/tk/tk_draw.hpp`

> @concept C-08 C-09
> tk_draw.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_draw 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkDrawComponent final : public ::termchart::core::ComponentIdentity<TkDrawComponent>, public ::termchart::core::NodeHandleHolder<TkDrawComponent>`

### `backend/adapter/tk/tk_event_map.hpp`

> @concept C-08 C-09
> tk_event_map.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_event_map 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkEventMapComponent final : public ::termchart::core::ComponentIdentity<TkEventMapComponent>, public ::termchart::core::NodeHandleHolder<TkEventMapComponent>`

### `backend/adapter/tk/tk_focus.hpp`

> @concept C-08 C-09
> tk_focus.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_focus 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkFocusComponent final : public ::termchart::core::ComponentIdentity<TkFocusComponent>, public ::termchart::core::NodeHandleHolder<TkFocusComponent>`

### `backend/adapter/tk/tk_font.hpp`

> @concept C-08 C-09
> tk_font.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_font 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkFontComponent final : public ::termchart::core::ComponentIdentity<TkFontComponent>, public ::termchart::core::NodeHandleHolder<TkFontComponent>`

### `backend/adapter/tk/tk_graphics.hpp`

> @concept C-08 C-09
> tk_graphics.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_graphics 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkGraphicsComponent final : public ::termchart::core::ComponentIdentity<TkGraphicsComponent>, public ::termchart::core::NodeHandleHolder<TkGraphicsComponent>`

### `backend/adapter/tk/tk_icon.hpp`

> @concept C-08 C-09
> tk_icon.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_icon 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkIconComponent final : public ::termchart::core::ComponentIdentity<TkIconComponent>, public ::termchart::core::NodeHandleHolder<TkIconComponent>`

### `backend/adapter/tk/tk_idle.hpp`

> @concept C-08 C-09
> tk_idle.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_idle 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkIdleComponent final : public ::termchart::core::ComponentIdentity<TkIdleComponent>, public ::termchart::core::NodeHandleHolder<TkIdleComponent>`

### `backend/adapter/tk/tk_image.hpp`

> @concept C-08 C-09
> tk_image.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_image 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkImageComponent final : public ::termchart::core::ComponentIdentity<TkImageComponent>, public ::termchart::core::NodeHandleHolder<TkImageComponent>`

### `backend/adapter/tk/tk_ime.hpp`

> @concept C-08 C-09
> tk_ime.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_ime 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkImeComponent final : public ::termchart::core::ComponentIdentity<TkImeComponent>, public ::termchart::core::NodeHandleHolder<TkImeComponent>`

### `backend/adapter/tk/tk_key.hpp`

> @concept C-08 C-09
> tk_key.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_key 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkKeyComponent final : public ::termchart::core::ComponentIdentity<TkKeyComponent>, public ::termchart::core::NodeHandleHolder<TkKeyComponent>`

### `backend/adapter/tk/tk_layout.hpp`

> @concept C-08 C-09
> tk_layout.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_layout 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkLayoutComponent final : public ::termchart::core::ComponentIdentity<TkLayoutComponent>, public ::termchart::core::NodeHandleHolder<TkLayoutComponent>`

### `backend/adapter/tk/tk_loop.hpp`

> @concept C-08 C-09
> tk_loop.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_loop 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkLoopComponent final : public ::termchart::core::ComponentIdentity<TkLoopComponent>, public ::termchart::core::NodeHandleHolder<TkLoopComponent>`

### `backend/adapter/tk/tk_measure.hpp`

> @concept C-08 C-09
> tk_measure.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_measure 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkMeasureComponent final : public ::termchart::core::ComponentIdentity<TkMeasureComponent>, public ::termchart::core::NodeHandleHolder<TkMeasureComponent>`

### `backend/adapter/tk/tk_menu.hpp`

> @concept C-08 C-09
> tk_menu.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_menu 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkMenuComponent final : public ::termchart::core::ComponentIdentity<TkMenuComponent>, public ::termchart::core::NodeHandleHolder<TkMenuComponent>`

### `backend/adapter/tk/tk_notify.hpp`

> @concept C-08 C-09
> tk_notify.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_notify 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkNotifyComponent final : public ::termchart::core::ComponentIdentity<TkNotifyComponent>, public ::termchart::core::NodeHandleHolder<TkNotifyComponent>`

### `backend/adapter/tk/tk_pixmap.hpp`

> @concept C-08 C-09
> tk_pixmap.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_pixmap 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkPixmapComponent final : public ::termchart::core::ComponentIdentity<TkPixmapComponent>, public ::termchart::core::NodeHandleHolder<TkPixmapComponent>`

### `backend/adapter/tk/tk_pointer.hpp`

> @concept C-08 C-09
> tk_pointer.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_pointer 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkPointerComponent final : public ::termchart::core::ComponentIdentity<TkPointerComponent>, public ::termchart::core::NodeHandleHolder<TkPointerComponent>`

### `backend/adapter/tk/tk_scrollbar.hpp`

> @concept C-08 C-09
> tk_scrollbar.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_scrollbar 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkScrollbarComponent final : public ::termchart::core::ComponentIdentity<TkScrollbarComponent>, public ::termchart::core::NodeHandleHolder<TkScrollbarComponent>`

### `backend/adapter/tk/tk_session.hpp`

> @concept C-08 C-09
> tk_session.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_session 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkSessionComponent final : public ::termchart::core::ComponentIdentity<TkSessionComponent>, public ::termchart::core::NodeHandleHolder<TkSessionComponent>`

### `backend/adapter/tk/tk_shortcut.hpp`

> @concept C-08 C-09
> tk_shortcut.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_shortcut 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkShortcutComponent final : public ::termchart::core::ComponentIdentity<TkShortcutComponent>, public ::termchart::core::NodeHandleHolder<TkShortcutComponent>`

### `backend/adapter/tk/tk_style.hpp`

> @concept C-08 C-09
> tk_style.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_style 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkStyleComponent final : public ::termchart::core::ComponentIdentity<TkStyleComponent>, public ::termchart::core::NodeHandleHolder<TkStyleComponent>`

### `backend/adapter/tk/tk_text.hpp`

> @concept C-08 C-09
> tk_text.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_text 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkTextComponent final : public ::termchart::core::ComponentIdentity<TkTextComponent>, public ::termchart::core::NodeHandleHolder<TkTextComponent>`

### `backend/adapter/tk/tk_theme.hpp`

> @concept C-08 C-09
> tk_theme.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_theme 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkThemeComponent final : public ::termchart::core::ComponentIdentity<TkThemeComponent>, public ::termchart::core::NodeHandleHolder<TkThemeComponent>`

### `backend/adapter/tk/tk_timer.hpp`

> @concept C-08 C-09
> tk_timer.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_timer 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkTimerComponent final : public ::termchart::core::ComponentIdentity<TkTimerComponent>, public ::termchart::core::NodeHandleHolder<TkTimerComponent>`

### `backend/adapter/tk/tk_titlebar.hpp`

> @concept C-08 C-09
> tk_titlebar.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_titlebar 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkTitlebarComponent final : public ::termchart::core::ComponentIdentity<TkTitlebarComponent>, public ::termchart::core::NodeHandleHolder<TkTitlebarComponent>`

### `backend/adapter/tk/tk_tray.hpp`

> @concept C-08 C-09
> tk_tray.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_tray 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkTrayComponent final : public ::termchart::core::ComponentIdentity<TkTrayComponent>, public ::termchart::core::NodeHandleHolder<TkTrayComponent>`

### `backend/adapter/tk/tk_wheel.hpp`

> @concept C-08 C-09
> tk_wheel.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_wheel 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkWheelComponent final : public ::termchart::core::ComponentIdentity<TkWheelComponent>, public ::termchart::core::NodeHandleHolder<TkWheelComponent>`

### `backend/adapter/tk/tk_widget.hpp`

> @concept C-08 C-09
> tk_widget.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tk_widget 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TkWidgetComponent final : public ::termchart::core::ComponentIdentity<TkWidgetComponent>, public ::termchart::core::NodeHandleHolder<TkWidgetComponent>`

### `backend/adapter/tk/window.hpp`

> @concept C-08 C-09
> window.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：window 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class WindowComponent final : public ::termchart::core::ComponentIdentity<WindowComponent>, public ::termchart::core::NodeHandleHolder<WindowComponent>`

### `backend/adapter/web/a11y_inject.hpp`

> @concept C-08 C-09
> a11y_inject.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：a11y_inject 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class A11yInjectComponent final : public ::termchart::core::ComponentIdentity<A11yInjectComponent>, public ::termchart::core::NodeHandleHolder<A11yInjectComponent>`

### `backend/adapter/web/animation_frame.hpp`

> @concept C-08 C-09
> animation_frame.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：animation_frame 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class AnimationFrameComponent final : public ::termchart::core::ComponentIdentity<AnimationFrameComponent>, public ::termchart::core::NodeHandleHolder<AnimationFrameComponent>`

### `backend/adapter/web/aria_map.hpp`

> @concept C-08 C-09
> aria_map.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：aria_map 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class AriaMapComponent final : public ::termchart::core::ComponentIdentity<AriaMapComponent>, public ::termchart::core::NodeHandleHolder<AriaMapComponent>`

### `backend/adapter/web/canvas_paint.hpp`

> @concept C-08 C-09
> canvas_paint.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：canvas_paint 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class CanvasPaintComponent final : public ::termchart::core::ComponentIdentity<CanvasPaintComponent>, public ::termchart::core::NodeHandleHolder<CanvasPaintComponent>`

### `backend/adapter/web/clipboard.hpp`

> @concept C-08 C-09
> clipboard.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：clipboard 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ClipboardComponent final : public ::termchart::core::ComponentIdentity<ClipboardComponent>, public ::termchart::core::NodeHandleHolder<ClipboardComponent>`

### `backend/adapter/web/console_bridge.hpp`

> @concept C-08 C-09
> console_bridge.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：console_bridge 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ConsoleBridgeComponent final : public ::termchart::core::ComponentIdentity<ConsoleBridgeComponent>, public ::termchart::core::NodeHandleHolder<ConsoleBridgeComponent>`

### `backend/adapter/web/css_vars.hpp`

> @concept C-08 C-09
> css_vars.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：css_vars 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class CssVarsComponent final : public ::termchart::core::ComponentIdentity<CssVarsComponent>, public ::termchart::core::NodeHandleHolder<CssVarsComponent>`

### `backend/adapter/web/cursor_style.hpp`

> @concept C-08 C-09
> cursor_style.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：cursor_style 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class CursorStyleComponent final : public ::termchart::core::ComponentIdentity<CursorStyleComponent>, public ::termchart::core::NodeHandleHolder<CursorStyleComponent>`

### `backend/adapter/web/deeplink.hpp`

> @concept C-08 C-09
> deeplink.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：deeplink 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class DeeplinkComponent final : public ::termchart::core::ComponentIdentity<DeeplinkComponent>, public ::termchart::core::NodeHandleHolder<DeeplinkComponent>`

### `backend/adapter/web/dom_patch.hpp`

> @concept C-08 C-09
> dom_patch.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：dom_patch 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class DomPatchComponent final : public ::termchart::core::ComponentIdentity<DomPatchComponent>, public ::termchart::core::NodeHandleHolder<DomPatchComponent>`

### `backend/adapter/web/drag.hpp`

> @concept C-08 C-09
> drag.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：drag 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class DragComponent final : public ::termchart::core::ComponentIdentity<DragComponent>, public ::termchart::core::NodeHandleHolder<DragComponent>`

### `backend/adapter/web/drop.hpp`

> @concept C-08 C-09
> drop.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：drop 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class DropComponent final : public ::termchart::core::ComponentIdentity<DropComponent>, public ::termchart::core::NodeHandleHolder<DropComponent>`

### `backend/adapter/web/error_overlay.hpp`

> @concept C-08 C-09
> error_overlay.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：error_overlay 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ErrorOverlayComponent final : public ::termchart::core::ComponentIdentity<ErrorOverlayComponent>, public ::termchart::core::NodeHandleHolder<ErrorOverlayComponent>`

### `backend/adapter/web/export_hooks.hpp`

> @concept C-08 C-09
> export_hooks.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：export_hooks 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ExportHooksComponent final : public ::termchart::core::ComponentIdentity<ExportHooksComponent>, public ::termchart::core::NodeHandleHolder<ExportHooksComponent>`

### `backend/adapter/web/focus.hpp`

> @concept C-08 C-09
> focus.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：focus 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class FocusComponent final : public ::termchart::core::ComponentIdentity<FocusComponent>, public ::termchart::core::NodeHandleHolder<FocusComponent>`

### `backend/adapter/web/font_metrics.hpp`

> @concept C-08 C-09
> font_metrics.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：font_metrics 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class FontMetricsComponent final : public ::termchart::core::ComponentIdentity<FontMetricsComponent>, public ::termchart::core::NodeHandleHolder<FontMetricsComponent>`

### `backend/adapter/web/grapheme_map.hpp`

> @concept C-08 C-09
> grapheme_map.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：grapheme_map 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class GraphemeMapComponent final : public ::termchart::core::ComponentIdentity<GraphemeMapComponent>, public ::termchart::core::NodeHandleHolder<GraphemeMapComponent>`

### `backend/adapter/web/history_sync.hpp`

> @concept C-08 C-09
> history_sync.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：history_sync 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class HistorySyncComponent final : public ::termchart::core::ComponentIdentity<HistorySyncComponent>, public ::termchart::core::NodeHandleHolder<HistorySyncComponent>`

### `backend/adapter/web/hit_test.hpp`

> @concept C-08 C-09
> hit_test.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：hit_test 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class HitTestComponent final : public ::termchart::core::ComponentIdentity<HitTestComponent>, public ::termchart::core::NodeHandleHolder<HitTestComponent>`

### `backend/adapter/web/hydration.hpp`

> @concept C-08 C-09
> hydration.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：hydration 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class HydrationComponent final : public ::termchart::core::ComponentIdentity<HydrationComponent>, public ::termchart::core::NodeHandleHolder<HydrationComponent>`

### `backend/adapter/web/idle.hpp`

> @concept C-08 C-09
> idle.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：idle 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class IdleComponent final : public ::termchart::core::ComponentIdentity<IdleComponent>, public ::termchart::core::NodeHandleHolder<IdleComponent>`

### `backend/adapter/web/ime.hpp`

> @concept C-08 C-09
> ime.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：ime 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ImeComponent final : public ::termchart::core::ComponentIdentity<ImeComponent>, public ::termchart::core::NodeHandleHolder<ImeComponent>`

### `backend/adapter/web/intersection.hpp`

> @concept C-08 C-09
> intersection.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：intersection 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class IntersectionComponent final : public ::termchart::core::ComponentIdentity<IntersectionComponent>, public ::termchart::core::NodeHandleHolder<IntersectionComponent>`

### `backend/adapter/web/keyboard.hpp`

> @concept C-08 C-09
> keyboard.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：keyboard 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class KeyboardComponent final : public ::termchart::core::ComponentIdentity<KeyboardComponent>, public ::termchart::core::NodeHandleHolder<KeyboardComponent>`

### `backend/adapter/web/measure.hpp`

> @concept C-08 C-09
> measure.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：measure 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class MeasureComponent final : public ::termchart::core::ComponentIdentity<MeasureComponent>, public ::termchart::core::NodeHandleHolder<MeasureComponent>`

### `backend/adapter/web/perf_marks.hpp`

> @concept C-08 C-09
> perf_marks.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：perf_marks 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class PerfMarksComponent final : public ::termchart::core::ComponentIdentity<PerfMarksComponent>, public ::termchart::core::NodeHandleHolder<PerfMarksComponent>`

### `backend/adapter/web/pointer.hpp`

> @concept C-08 C-09
> pointer.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：pointer 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class PointerComponent final : public ::termchart::core::ComponentIdentity<PointerComponent>, public ::termchart::core::NodeHandleHolder<PointerComponent>`

### `backend/adapter/web/portal.hpp`

> @concept C-08 C-09
> portal.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：portal 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class PortalComponent final : public ::termchart::core::ComponentIdentity<PortalComponent>, public ::termchart::core::NodeHandleHolder<PortalComponent>`

### `backend/adapter/web/print.hpp`

> @concept C-08 C-09
> print.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：print 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class PrintComponent final : public ::termchart::core::ComponentIdentity<PrintComponent>, public ::termchart::core::NodeHandleHolder<PrintComponent>`

### `backend/adapter/web/resize_observe.hpp`

> @concept C-08 C-09
> resize_observe.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：resize_observe 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ResizeObserveComponent final : public ::termchart::core::ComponentIdentity<ResizeObserveComponent>, public ::termchart::core::NodeHandleHolder<ResizeObserveComponent>`

### `backend/adapter/web/router_sync.hpp`

> @concept C-08 C-09
> router_sync.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：router_sync 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class RouterSyncComponent final : public ::termchart::core::ComponentIdentity<RouterSyncComponent>, public ::termchart::core::NodeHandleHolder<RouterSyncComponent>`

### `backend/adapter/web/scroll.hpp`

> @concept C-08 C-09
> scroll.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：scroll 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ScrollComponent final : public ::termchart::core::ComponentIdentity<ScrollComponent>, public ::termchart::core::NodeHandleHolder<ScrollComponent>`

### `backend/adapter/web/selection.hpp`

> @concept C-08 C-09
> selection.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：selection 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class SelectionComponent final : public ::termchart::core::ComponentIdentity<SelectionComponent>, public ::termchart::core::NodeHandleHolder<SelectionComponent>`

### `backend/adapter/web/surface.hpp`

> @concept C-08 C-09
> surface.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：surface 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class SurfaceComponent final : public ::termchart::core::ComponentIdentity<SurfaceComponent>, public ::termchart::core::NodeHandleHolder<SurfaceComponent>`

### `backend/adapter/web/suspense.hpp`

> @concept C-08 C-09
> suspense.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：suspense 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class SuspenseComponent final : public ::termchart::core::ComponentIdentity<SuspenseComponent>, public ::termchart::core::NodeHandleHolder<SuspenseComponent>`

### `backend/adapter/web/svg_paint.hpp`

> @concept C-08 C-09
> svg_paint.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：svg_paint 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class SvgPaintComponent final : public ::termchart::core::ComponentIdentity<SvgPaintComponent>, public ::termchart::core::NodeHandleHolder<SvgPaintComponent>`

### `backend/adapter/web/text_wrap.hpp`

> @concept C-08 C-09
> text_wrap.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：text_wrap 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TextWrapComponent final : public ::termchart::core::ComponentIdentity<TextWrapComponent>, public ::termchart::core::NodeHandleHolder<TextWrapComponent>`

### `backend/adapter/web/theme_vars.hpp`

> @concept C-08 C-09
> theme_vars.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：theme_vars 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ThemeVarsComponent final : public ::termchart::core::ComponentIdentity<ThemeVarsComponent>, public ::termchart::core::NodeHandleHolder<ThemeVarsComponent>`

### `backend/adapter/web/touch.hpp`

> @concept C-08 C-09
> touch.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：touch 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TouchComponent final : public ::termchart::core::ComponentIdentity<TouchComponent>, public ::termchart::core::NodeHandleHolder<TouchComponent>`

### `backend/adapter/web/virtual_scroll.hpp`

> @concept C-08 C-09
> virtual_scroll.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：virtual_scroll 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class VirtualScrollComponent final : public ::termchart::core::ComponentIdentity<VirtualScrollComponent>, public ::termchart::core::NodeHandleHolder<VirtualScrollComponent>`

### `backend/adapter/web/visibility.hpp`

> @concept C-08 C-09
> visibility.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：visibility 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class VisibilityComponent final : public ::termchart::core::ComponentIdentity<VisibilityComponent>, public ::termchart::core::NodeHandleHolder<VisibilityComponent>`

### `backend/adapter/web/wheel.hpp`

> @concept C-08 C-09
> wheel.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：wheel 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class WheelComponent final : public ::termchart::core::ComponentIdentity<WheelComponent>, public ::termchart::core::NodeHandleHolder<WheelComponent>`

### `backend/backend.hpp`

> backend.hpp —— 所有后端的抽象基类（begin/end 生命周期）
>
> 后端的铁律（见 ROADMAP 阶段 3 约束）：**不做跨渲染模型转换**。
> 输入是 CellBuffer、Scene 还是 Document，由子接口在类型上钉死：
> * backend/snapshot/*    ← CellBuffer
> * backend/vector/*      ← Scene
> * backend/structured/*  ← Document
> 因此 backend 不需要认识 chart 类型（backend > chart 是禁止边）。

- `class Backend`

### `backend/host/a11y_sink.hpp`

> @concept C-08
> a11y_sink.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：a11y_sink 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class A11ySinkComponent final : public ::termchart::core::ComponentIdentity<A11ySinkComponent>, public ::termchart::core::NodeHandleHolder<A11ySinkComponent>`

### `backend/host/adapter_ansi.hpp`

> @concept C-08
> adapter_ansi.hpp.hpp —— ANSI 适配器登记
> 手工填实：记录 ANSI 适配器是否已登记。

- `struct AdapterAnsi`

### `backend/host/adapter_headless.hpp`

> @concept C-08
> adapter_headless.hpp.hpp —— 无头适配器登记
> 手工填实：记录无头适配器是否已登记。

- `struct AdapterHeadless`

### `backend/host/adapter_tk.hpp`

> @concept C-08
> adapter_tk.hpp.hpp —— Tk 适配器登记
> 手工填实：记录 Tk 适配器是否已登记。

- `struct AdapterTk`

### `backend/host/capability.hpp`

> @concept C-08
> capability.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：capability 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class CapabilityComponent final : public ::termchart::core::ComponentIdentity<CapabilityComponent>, public ::termchart::core::NodeHandleHolder<CapabilityComponent>`

### `backend/host/clipboard_port.hpp`

> @concept C-08
> clipboard_port.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：clipboard_port 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ClipboardPortComponent final : public ::termchart::core::ComponentIdentity<ClipboardPortComponent>, public ::termchart::core::NodeHandleHolder<ClipboardPortComponent>`

### `backend/host/clock.hpp`

> @concept C-08
> clock.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：clock 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ClockComponent final : public ::termchart::core::ComponentIdentity<ClockComponent>, public ::termchart::core::NodeHandleHolder<ClockComponent>`

### `backend/host/degrade.hpp`

> @concept C-08
> degrade.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：degrade 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class DegradeComponent final : public ::termchart::core::ComponentIdentity<DegradeComponent>, public ::termchart::core::NodeHandleHolder<DegradeComponent>`

### `backend/host/embedded.hpp`

> @concept C-08
> embedded.hpp —— 嵌入宿主五坑（S13.10，header-only）
>
> 嵌入形态不拥有事件循环：宿主先销毁、被动重绘、键盘焦点、IME 坐标、
> DPI 变化五个坑在这里集中处理，调用方不需要自己拼胶水。
> 不静默降级：能力缺失由 IHost::has() 显式返回 false（S13.1 口径）。

- `struct EmbeddedPoint`
- `class EmbeddedHost final : public IHost`

### `backend/host/file_dialog.hpp`

> @concept C-08
> file_dialog.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：file_dialog 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class FileDialogComponent final : public ::termchart::core::ComponentIdentity<FileDialogComponent>, public ::termchart::core::NodeHandleHolder<FileDialogComponent>`

### `backend/host/host.hpp`

> @concept C-08
> host.hpp —— 宿主能力面与两形态（S13.1 / S13.9，header-only）
>
> 自开窗与嵌入的差异只在 owns_loop：事件驱动、能力协商、降级路径完全相同。
> 能力缺失必须"可运行但不假装支持"——显式返回 false，由调用方决定降级。

- `enum class HostForm : std::uint8_t`
- `enum class CapabilityBit : std::uint8_t`
- `class IHost`
- `class HeadlessHost final : public IHost`

### `backend/host/input_source.hpp`

> @concept C-08
> input_source.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：input_source 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class InputSourceComponent final : public ::termchart::core::ComponentIdentity<InputSourceComponent>, public ::termchart::core::NodeHandleHolder<InputSourceComponent>`

### `backend/host/negotiate.hpp`

> @concept C-08
> negotiate.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：negotiate 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class NegotiateComponent final : public ::termchart::core::ComponentIdentity<NegotiateComponent>, public ::termchart::core::NodeHandleHolder<NegotiateComponent>`

### `backend/host/surface.hpp`

> @concept C-08
> surface.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：surface 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class SurfaceComponent final : public ::termchart::core::ComponentIdentity<SurfaceComponent>, public ::termchart::core::NodeHandleHolder<SurfaceComponent>`

### `backend/host/target_matrix.hpp`

> @concept C-08
> target_matrix.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：target_matrix 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TargetMatrixComponent final : public ::termchart::core::ComponentIdentity<TargetMatrixComponent>, public ::termchart::core::NodeHandleHolder<TargetMatrixComponent>`

### `backend/snapshot/ansi_backend.hpp`

> backend/snapshot/ansi_backend.hpp —— CellBuffer → 完整 ANSI 字节流
>
> **唯一**允许 include render/sgr 的 backend 文件（收窄边，见 TermchartModules.cmake）。
> 一次性、无 diff、无 prev 状态、可重入；不自建 SGR——序列化规则改动只在 sgr.hpp。

- `class AnsiBackend final : public SnapshotBackend`

### `backend/snapshot/backend.hpp`

> backend/snapshot/backend.hpp —— 快照物种子接口（CellBuffer → bytes）
>
> 快照导出是一次性的：无 diff、无 prev 状态、可重入。所有具体后端（ansi/text/
> html_pre/json）都只是把同一个 CellBuffer 用不同字节流表达。

- `struct SnapshotOptions`
- `class SnapshotBackend : public Backend`

### `backend/snapshot/html_pre_backend.hpp`

> backend/snapshot/html_pre_backend.hpp —— CellBuffer → <pre> 包装的 HTML
>
> 只做最小转义（& < >），颜色/属性留白——需要彩色 HTML 用 backend/structured。

- `class HtmlPreBackend final : public SnapshotBackend`

### `backend/snapshot/json_backend.hpp`

> backend/snapshot/json_backend.hpp —— CellBuffer + 属性 → 结构化 JSON
>
> 逐格序列化：码点、UTF-8 字符、前/背景（含 kind/index/rgb）、属性位掩码。
> 供机器消费（比如把终端产物喂给前端做 diff 比对）。

- `class JsonBackend final : public SnapshotBackend`

### `backend/snapshot/png_screenshot.hpp`

> backend/snapshot/png_screenshot.hpp —— CellBuffer → PNG 截图
>
> 复用 media/image/png_encode 的 encode_png（零依赖 stored deflate），不重复实现
> PNG 编码。每个字符格映射为 cell_w×cell_h 的像素块：整块先填背景色
> （Style 未设色用 ResolveOptions 的默认背景），非空格再整块覆盖前景色。
> 前景是"块状示意"而非字形光栅化——逐字形渲染需要字体栅格化器，超出
> 本后端职责（要带字形请走 protocol/ 的 sixel/kitty 路径）。
>
> 注：继承 SnapshotOptions 里的 depth / trim_trailing_blank 对 PNG 无意义，
> 保留只是为了共用快照物种的生命周期与 render_snapshot 便捷入口。

- `class PngScreenshotBackend final : public SnapshotBackend`

### `backend/snapshot/text_backend.hpp`

> backend/snapshot/text_backend.hpp —— CellBuffer → 纯文本（无 SGR）

- `class TextBackend final : public SnapshotBackend`

### `backend/structured/backend.hpp`

> backend/structured/backend.hpp —— 结构化物种子接口（Document → bytes）
>
> 结构化导出把 Document（语义块）翻成 HTML/Markdown 等"带结构"的文本格式。
> 输入是 Document 而非 chart：backend > chart 是禁止边，这就是它成立的原因。

- `struct StructuredOptions`
- `class StructuredBackend : public Backend`

### `backend/structured/html_backend.hpp`

> backend/structured/html_backend.hpp —— Document → HTML

- `class HtmlBackend final : public StructuredBackend`

### `backend/structured/markdown_backend.hpp`

> backend/structured/markdown_backend.hpp —— Document → Markdown

- `class MarkdownBackend final : public StructuredBackend`

### `backend/vector/backend.hpp`

> backend/vector/backend.hpp —— 矢量物种子接口（Scene → bytes）
>
> 矢量导出把 Scene（非完备图形 IR）翻成某种向量格式。与 snapshot 不同，这里
> 输入是**保留几何**的 Scene，因此能无损缩放（SVG viewBox / TikZ 坐标）。
> 后端不做跨渲染模型转换：Scene 进来，字节流出去。

- `struct VectorOptions`
- `class VectorBackend : public Backend`

### `backend/vector/eps_backend.hpp`

> backend/vector/eps_backend.hpp —— Scene → EPS（PostScript 子集，EPSF-1.2）
>
> 设计目标：与 svg_backend / pdf_backend 同款接口形态（Options + render + bytes()/str()）。
> 范围：
> * Scene 的子集：MoveTo / LineTo / RectOp (fill+stroke) / FillOp / StrokeOp /
> TextOp（仅 ASCII / Helvetica 字族，不嵌入字体）/ ArcOp（以折线逼近）；
> * 真彩 RGB（颜色类型 / PostScript rg/RG）；
> * 单页（多页留给后续切片）。
>
> 故意不写 / 未做（与 pdf_backend 一致）：
> * 圆弧（ArcOp 以折线逼近，非原生圆弧算子）；贝塞尔（未做）；
> * 位图嵌入（ImageOp 落白占位矩形，未内嵌位图）；
> * 透明度 / 混合模式；字体嵌入（用标准字体零成本，但 ASCII only）。
>
> 实现说明：EPS 是 PostScript 子集，而 PDF 的内容流算子（M/L/re/f/S/B/rg/RG/w/
> BT/Tf/Td/Tj/ET/q/Q）在 PostScript 里同样有效。因此本后端几乎逐行镜像 pdf_backend，
> 只是去掉 xref / 对象表、改为 %!PS-Adobe 头 + %%BoundingBox 包裹。坐标系同样
> 翻转（Scene y 向下 → PostScript y 向上 = height_pt_ - y）。

- `struct EpsOptions`
- `class EpsBackend final : public VectorBackend`

### `backend/vector/latex_backend.hpp`

> backend/vector/latex_backend.hpp —— CellBuffer → LaTeX（TikZ）
>
> 与 svg_backend 同款接口形态：Options 结构 + render 入口 + bytes()/str() 返回
> 字符串 + 便捷函数 render_latex（对齐 render_vector / render_snapshot）。
> 差异只在输入物种：按 backend/backend.hpp 的铁律"不做跨渲染模型转换"，
> 快照导出的输入恒为 CellBuffer，因此这里不继承 VectorBackend（它的 render
> 把输入钉死在 Scene），而是直接实现 Backend 生命周期。
>
> 映射口径：
> * 坐标：格 (x, y) → TikZ (x, -y)；单位由 tikzpicture 的 x/y 选项定成
> scale pt，y 翻转让第一行落在最上方（TikZ 坐标向上为正）。
> * 非空格（空白格与宽字符续接格不输出）→ \node，文字经 LaTeX 转义。
> * 横向连续的 U+2500（─）→ \draw 直线段（格中心连线）；
> U+2588（█）→ \fill 实心矩形（左右各扩半格，视觉上无缝）。
> * 颜色：Style 前景色经 color::resolve 解析成 RGB，用 xcolor 的
> {rgb,255:red,R;green,G;blue,B} 模型内联；None 不发色键，沿用默认黑。

- `struct LatexOptions`
- `class LatexBackend final : public Backend`

### `backend/vector/pdf_backend.hpp`

> backend/vector/pdf_backend.hpp —— Scene → PDF（极简 PDF 1.4）
>
> 设计目标：与 svg_backend 同款接口形态（Options + render + bytes()/str()）。
> 范围：
> * Scene 的子集：MoveTo / LineTo / RectOp (fill+stroke) / FillOp / StrokeOp /
> TextOp（仅 ASCII / Helvetica 字族，不嵌入字体）；
> * 真彩 RGB（颜色类型 / PDF Color Operators rg/RG）；
> * 单页（多页留给后续切片，初始只支持 1 页）；
> * 文本流：仅 BaseFont / Helvetica（PDF 14 标准字体之一，零嵌入）。
>
> 故意不写 / 未做：
> * 圆弧（ArcOp 以折线逼近，非原生圆弧算子）；贝塞尔（未做）；
> * 位图嵌入（ImageOp 落 1×1 白占位 XObject，未内嵌 PNG）；
> * 透明度 / 混合模式；
> * 字体嵌入（用标准字体零成本，但 ASCII only）。
>
> 输出：完整 PDF 字节流（%PDF-1.4 + objects + xref + trailer），可在浏览器/Acrobat 打开。

- `class TtfFont`
- `struct PdfOptions`
- `class PdfBackend final : public VectorBackend`

### `backend/vector/svg_backend.hpp`

> backend/vector/svg_backend.hpp —— Scene → SVG

- `class SvgBackend final : public VectorBackend`

### `backend/vector/svg_entities.hpp`

> svg_entities.hpp —— SVG 序列化原语（转义 / 颜色 / 数字格式）
>
> header-only：纯函数，无状态。颜色复用 color/ 的调色板换算（from_index_16 /
> from_index_256），因此 SVG 与终端两条路径对同一 Color 的观感一致。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `backend/web/animation_scheduler.hpp`

> @concept C-08
> animation_scheduler.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：animation_scheduler 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class AnimationSchedulerComponent final : public ::termchart::core::ComponentIdentity<AnimationSchedulerComponent>, public ::termchart::core::NodeHandleHolder<AnimationSchedulerComponent>`

### `backend/web/asset_cache.hpp`

> @concept C-08
> asset_cache.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：asset_cache 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class AssetCacheComponent final : public ::termchart::core::ComponentIdentity<AssetCacheComponent>, public ::termchart::core::NodeHandleHolder<AssetCacheComponent>`

### `backend/web/clipboard_export.hpp`

> @concept C-08
> clipboard_export.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：clipboard_export 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ClipboardExportComponent final : public ::termchart::core::ComponentIdentity<ClipboardExportComponent>, public ::termchart::core::NodeHandleHolder<ClipboardExportComponent>`

### `backend/web/clipboard_import.hpp`

> @concept C-08
> clipboard_import.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：clipboard_import 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ClipboardImportComponent final : public ::termchart::core::ComponentIdentity<ClipboardImportComponent>, public ::termchart::core::NodeHandleHolder<ClipboardImportComponent>`

### `backend/web/crypto.hpp`

> @concept C-08
> crypto.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：crypto 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class CryptoComponent final : public ::termchart::core::ComponentIdentity<CryptoComponent>, public ::termchart::core::NodeHandleHolder<CryptoComponent>`

### `backend/web/csp.hpp`

> @concept C-08
> csp.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：csp 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class CspComponent final : public ::termchart::core::ComponentIdentity<CspComponent>, public ::termchart::core::NodeHandleHolder<CspComponent>`

### `backend/web/csrf.hpp`

> @concept C-08
> csrf.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：csrf 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class CsrfComponent final : public ::termchart::core::ComponentIdentity<CsrfComponent>, public ::termchart::core::NodeHandleHolder<CsrfComponent>`

### `backend/web/dom_bridge.hpp`

> @concept C-08
> dom_bridge.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：dom_bridge 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class DomBridgeComponent final : public ::termchart::core::ComponentIdentity<DomBridgeComponent>, public ::termchart::core::NodeHandleHolder<DomBridgeComponent>`

### `backend/web/download_mgr.hpp`

> @concept C-08
> download_mgr.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：download_mgr 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class DownloadMgrComponent final : public ::termchart::core::ComponentIdentity<DownloadMgrComponent>, public ::termchart::core::NodeHandleHolder<DownloadMgrComponent>`

### `backend/web/embed_code.hpp`

> @concept C-08
> embed_code.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：embed_code 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class EmbedCodeComponent final : public ::termchart::core::ComponentIdentity<EmbedCodeComponent>, public ::termchart::core::NodeHandleHolder<EmbedCodeComponent>`

### `backend/web/export.hpp`

> @concept C-08
> export.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：export 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ExportComponent final : public ::termchart::core::ComponentIdentity<ExportComponent>, public ::termchart::core::NodeHandleHolder<ExportComponent>`

### `backend/web/html_snapshot.hpp`

> @concept C-08
> html_snapshot.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：html_snapshot 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class HtmlSnapshotComponent final : public ::termchart::core::ComponentIdentity<HtmlSnapshotComponent>, public ::termchart::core::NodeHandleHolder<HtmlSnapshotComponent>`

### `backend/web/incremental.hpp`

> @concept C-08
> incremental.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：incremental 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class IncrementalComponent final : public ::termchart::core::ComponentIdentity<IncrementalComponent>, public ::termchart::core::NodeHandleHolder<IncrementalComponent>`

### `backend/web/json_state.hpp`

> @concept C-08
> json_state.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：json_state 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class JsonStateComponent final : public ::termchart::core::ComponentIdentity<JsonStateComponent>, public ::termchart::core::NodeHandleHolder<JsonStateComponent>`

### `backend/web/layout_measure.hpp`

> @concept C-08
> layout_measure.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：layout_measure 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class LayoutMeasureComponent final : public ::termchart::core::ComponentIdentity<LayoutMeasureComponent>, public ::termchart::core::NodeHandleHolder<LayoutMeasureComponent>`

### `backend/web/memory_bridge.hpp`

> @concept C-08
> memory_bridge.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：memory_bridge 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class MemoryBridgeComponent final : public ::termchart::core::ComponentIdentity<MemoryBridgeComponent>, public ::termchart::core::NodeHandleHolder<MemoryBridgeComponent>`

### `backend/web/module_loader.hpp`

> @concept C-08
> module_loader.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：module_loader 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ModuleLoaderComponent final : public ::termchart::core::ComponentIdentity<ModuleLoaderComponent>, public ::termchart::core::NodeHandleHolder<ModuleLoaderComponent>`

### `backend/web/offscreen_canvas.hpp`

> @concept C-08
> offscreen_canvas.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：offscreen_canvas 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class OffscreenCanvasComponent final : public ::termchart::core::ComponentIdentity<OffscreenCanvasComponent>, public ::termchart::core::NodeHandleHolder<OffscreenCanvasComponent>`

### `backend/web/origin_check.hpp`

> @concept C-08
> origin_check.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：origin_check 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class OriginCheckComponent final : public ::termchart::core::ComponentIdentity<OriginCheckComponent>, public ::termchart::core::NodeHandleHolder<OriginCheckComponent>`

### `backend/web/pdf_stub.hpp`

> @concept C-08
> pdf_stub.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：pdf_stub 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class PdfStubComponent final : public ::termchart::core::ComponentIdentity<PdfStubComponent>, public ::termchart::core::NodeHandleHolder<PdfStubComponent>`

### `backend/web/permission_prompt.hpp`

> @concept C-08
> permission_prompt.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：permission_prompt 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class PermissionPromptComponent final : public ::termchart::core::ComponentIdentity<PermissionPromptComponent>, public ::termchart::core::NodeHandleHolder<PermissionPromptComponent>`

### `backend/web/png_export.hpp`

> @concept C-08
> png_export.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：png_export 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class PngExportComponent final : public ::termchart::core::ComponentIdentity<PngExportComponent>, public ::termchart::core::NodeHandleHolder<PngExportComponent>`

### `backend/web/runtime.hpp`

> @concept C-08
> runtime.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：runtime 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class RuntimeComponent final : public ::termchart::core::ComponentIdentity<RuntimeComponent>, public ::termchart::core::NodeHandleHolder<RuntimeComponent>`

### `backend/web/sandbox_origin.hpp`

> @concept C-08
> sandbox_origin.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：sandbox_origin 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class SandboxOriginComponent final : public ::termchart::core::ComponentIdentity<SandboxOriginComponent>, public ::termchart::core::NodeHandleHolder<SandboxOriginComponent>`

### `backend/web/scroll_observer.hpp`

> @concept C-08
> scroll_observer.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：scroll_observer 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ScrollObserverComponent final : public ::termchart::core::ComponentIdentity<ScrollObserverComponent>, public ::termchart::core::NodeHandleHolder<ScrollObserverComponent>`

### `backend/web/secure_storage.hpp`

> @concept C-08
> secure_storage.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：secure_storage 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class SecureStorageComponent final : public ::termchart::core::ComponentIdentity<SecureStorageComponent>, public ::termchart::core::NodeHandleHolder<SecureStorageComponent>`

### `backend/web/security.hpp`

> @concept C-08
> security.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：security 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class SecurityComponent final : public ::termchart::core::ComponentIdentity<SecurityComponent>, public ::termchart::core::NodeHandleHolder<SecurityComponent>`

### `backend/web/share_link.hpp`

> @concept C-08
> share_link.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：share_link 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ShareLinkComponent final : public ::termchart::core::ComponentIdentity<ShareLinkComponent>, public ::termchart::core::NodeHandleHolder<ShareLinkComponent>`

### `backend/web/shim.hpp`

> @concept C-08
> shim.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：shim 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ShimComponent final : public ::termchart::core::ComponentIdentity<ShimComponent>, public ::termchart::core::NodeHandleHolder<ShimComponent>`

### `backend/web/storage_quota.hpp`

> @concept C-08
> storage_quota.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：storage_quota 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class StorageQuotaComponent final : public ::termchart::core::ComponentIdentity<StorageQuotaComponent>, public ::termchart::core::NodeHandleHolder<StorageQuotaComponent>`

### `backend/web/svg_export.hpp`

> @concept C-08
> svg_export.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：svg_export 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class SvgExportComponent final : public ::termchart::core::ComponentIdentity<SvgExportComponent>, public ::termchart::core::NodeHandleHolder<SvgExportComponent>`

### `backend/web/trust_policy.hpp`

> @concept C-08
> trust_policy.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：trust_policy 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TrustPolicyComponent final : public ::termchart::core::ComponentIdentity<TrustPolicyComponent>, public ::termchart::core::NodeHandleHolder<TrustPolicyComponent>`

### `backend/web/worker_bridge.hpp`

> @concept C-08
> worker_bridge.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：worker_bridge 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class WorkerBridgeComponent final : public ::termchart::core::ComponentIdentity<WorkerBridgeComponent>, public ::termchart::core::NodeHandleHolder<WorkerBridgeComponent>`

## dsl（L17）

### `dsl/ast.hpp`

> ast.hpp —— DSL 解析结果的中立模型（L17）
>
> 设计要点：AST **不依赖任何绘图类型**，但字段与 `graph::Graph` 一一对应，
> 于是"方言 → AST → Graph"是一条没有信息损失的单向路（见 to_graph）。
>
> 为什么不让方言直接吐 Graph：
> 1. 同一张 AST 可以被吐成图、表格、树三种产物（table_markdown / csv_sniff 也要用）；
> 2. 解析期的诊断需要带原文位置，而 Graph 里没有位置概念；
> 3. 后续 DSL（plantuml / d2）的差异可以只在 AST 上体现，下游零改动。

- `enum class ArrowKind : std::uint8_t`
- `struct AstAttribute`
- `struct AstNode`
- `struct AstEdge`
- `struct TransparentStringHash`
- `struct TransparentStringEqual`
- `struct AstGraph`

### `dsl/css.hpp`

> css.hpp —— CSS 子集解析（L17）
>
> 支持范围（明确列出）：类型选择器、`#id`、`.class`、`:focus`/`:hover`/
> `:active`/`:disabled`、后代选择器（仅记录祖先名，匹配由上层按语义做）、
> `--var: value` 变量与 `$var` 引用、层叠顺序（后出现者优先级更高）。
> 不支持：@media、伪元素、属性选择器、calc()、嵌套规则、CSS Grid 语法。

- `struct CssSelector`
- `struct CssDeclaration`
- `struct CssRule`
- `struct CssSheet`

### `dsl/csv_sniff.hpp`

> csv_sniff.hpp —— CSV 解析与列类型推断（L17）
>
> 支持范围（**明确列出，避免"以为支持"**）：
> ✅ 自定义单字符 delimiter；表头可选（has_header=false 时列名为 col1..colN）
> ✅ 引号字段 "..."：内含分隔符与换行；"" 表示一个引号；未闭合 → ParseError
> ✅ 开头 UTF-8 BOM 跳过（首个列名不带 BOM）
> ✅ 列类型推断：Boolean → Integer → Real → Date → Text；整列空 → Empty
> ⛔ 认出但忽略：闭合引号后到分隔符/行尾的剩余字符按字面并入字段（宽松，不报错）；
> 引号字段内的 CR/LF 原样保留
> ⛔ 本切片不支持：多字符分隔符、注释行、`sep=` 指令、反斜杠转义
> （CSV 只认引号翻倍）、delimiter 之外的方言自动识别
>
> 行/列策略：完全空白的行被跳过；推断时缺失的列按"空"计。
> 类型判定顺序（先命中先定；列内所有非空样本须全部满足）：
> Empty（无非空样本）→ Boolean → Integer → Real → Date → Text。
> Boolean：true/false/yes/no/0/1（大小写不敏感）；
> Integer：可选正负号 + 纯数字；Real：十进制 / 科学计数法；
> Date：YYYY-MM-DD，可选 (空格|T) HH:MM(:SS)。
> 样本前先裁剪首尾空白；sniff_rows==0 表示用全部数据行，否则只用前 N 个数据行。
>
> 诊断：解析失败返回错误码，可选地把**首个**诊断写到 out_diagnostic；
> 未闭合引号的位置指向**起始引号**。

- `enum class ColumnType : std::uint8_t`
- `struct ColumnProfile`
- `struct CsvOptions`
- `class TERMCHART_API CsvRowSink`

### `dsl/d2.hpp`

> d2.hpp —— D2 语法（L17）
>
> ✅ 支持
> `name: Type` 节点声明（`Type` 映射到图元形状，原值记进节点属性 `d2_shape`）
> `name: { … }` 块：容器节点（属性 `container=true`），块内子节点记 `parent`
> `label: 文字` / `shape: 圆` / `width|height|near|tooltip|icon|link|classes: v`
> —— 作用于当前块（或顶层最近声明的节点）
> `name.prop: value` 形式（同上，但显式指定节点）
> 连接：`a -> b`、`a <- b`、`a -- b`（无箭头）、链 `a -> b -> c`、`a -> b: 标签`
> `direction: right|left|up|down` → AstGraph::direction（LR/RL/BT/TB）
> `style: { … }` 顶层样式块 → **对所有节点生效**（逐条落成节点属性 `style.<名>`）
> `vars: { … }` 变量块 → 落进图级属性 `var.<名>`（目前只解析，**不做** `${}` 替换）
> `classes: { 名字: { … } }` 类定义 → 落进图级属性 `class.<名>.<属性>`；
> 被 `x.classes: 名字` 引用的节点自动套用该类样式
> `x.style: { … }` 节点级样式块 → 逐条落成节点属性 `style.<名>`
> ⛔ 认出但忽略：`#` 注释、未知键值对
> ⛔ 不支持：`...` 常量节点、泛型 `**a**` 强调语法、SQL/class/markdown 等嵌入块、
> `a -> b: { label: x }` 这种"边上的属性块"（按普通边解析，标签取不到）
>
> 与 graphviz_dot 的关系：两者都是"文本 → 图"，但 D2 的**默认形状语义**不同
> （`name: Type` 是形状声明而不是属性），因此不复用 DOT 的解析器。

- `struct D2ParseOptions`

### `dsl/dsl_registry.hpp`

> dsl_registry.hpp —— 方言注册表（L17）
>
> 与 chart / raster / scale 注册表同构（docs/design/registry.md，五注册表统一模式）：
> * `instance()` 用 **function-local static**，规避静态初始化顺序问题；
> * 注册表不持有对象所有权，只持有**函数指针 + 字符串视图**（方言入口是纯函数）；
> * 注册的唯一安全时机是 `App` 构造之前；`App` 构造时做浅拷贝快照并冻结；
> * 内置方言由 `register_builtin_dsls()` 在静态初始化期登记（幂等，std::call_once 守卫）。
>
> 与另四个注册表的差别：方言入口签名是"纯函数"，因此描述符是 trivially copyable 的，
> 快照即一次 vector 拷贝——没有工厂对象生命周期问题。

- `struct DslOptions`
- `struct DslDescriptor`
- `class DslRegistry`
- `TERMCHART_API bool register_builtin_dsls() noexcept`

### `dsl/graphviz_dot.hpp`

> graphviz_dot.hpp —— Graphviz DOT 语法（L17）
>
> 支持范围（**明确列出，避免"以为支持"**）：
> ✅ 头部 `digraph [名字] {` / `graph [名字] {`（`strict` 前缀忽略）；`}` 收尾（缺失 → ParseError）
> ✅ 方向：`rankdir=LR|TB|BT|RL` / `rankdir="LR"`，以及属性行 `graph [rankdir=LR]`
> （值统一转大写写进 AstGraph::direction；DOT 默认 TB，故未写时留空，由渲染侧取默认）
> ✅ 节点：`a;`、`a [label="文字", shape=box]`、多条属性列表 `a [k=v][k2="v2"]`
> （`label`→AstNode::label；`shape` 认 box/ellipse/diamond/hexagon/cylinder/round，
> 其余 shape 原样落进 AstNode::attributes，不静默丢弃）
> ✅ 边：`a -> b`（有向）、`a -- b`（无向）、链 `a -> b -> c`、`a -> b [label="x"]`
> （边属性 `style=dashed|dotted`→line_style="dashed"，`style=bold`→"thick"，
> `dir=both`→ArrowKind::Both）
> ✅ 并列节点集：`a -> {b c}`、`{a b} -> c`、`a -> {b c} -> d`（按笛卡尔积展开为多条边）
> ⛔ 认出但**忽略**（不产生节点/边）：
> `strict`；`graph/node/edge [attr]` 默认属性行（`graph` 行里的 rankdir 仍会被取用）；
> `subgraph 名称 { … }` 块（块头与 `}` 被吞掉，块内语句按顶层继续解析，不建分组属性）；
> `id = value` 形式的图属性赋值（仅 `rankdir` 有效，其余丢弃）
> ⛔ **不支持**（不做或降级，且不假装支持）：
> HTML 风格标签 `<…>`（会被当作标点拆散，含它的语句报 ParseError）；
> 端口 `a:port`（端口被跳过、port 名丢失）；一个文件里多张图（只解析第一张）；
> `->` 之外带属性语义的复杂边（如 `dir=none` 之外的方向微调）
>
> 为什么这样切：DOT 的属性列表允许任意 k=v 且值可含空格/标点/中文，按 token 拼接极易出错，
> 因此属性一律用**原文切片**读取（`[` 到配对 `]` 之间），再在切片上按逗号/等号切分——
> 于是 `label="a -> b"` 这类"引号里长得像箭头"的内容天然不会被误解。
>
> 诊断：失败返回解析器错误码（ParseError 语法错 / OutOfRange 超 max_nodes），
> 可选地把首个诊断写到 out_diagnostic；任何路径都**不抛异常**。

- `struct DotParseOptions`

### `dsl/lexer.hpp`

> lexer.hpp —— DSL 词法分析器（L17）
>
> 各 DSL（mermaid / dot / plantuml / d2）的**词法骨架是同一个**：
> 标识符、字符串、数字、箭头、标点、换行、注释。差异只有两处，都以参数表达：
> * 关键字集合（方言自定义）；
> * 注释前缀（mermaid "%%"、dot "//" 与 "#"、plantuml "'"）。
>
> 契约：
> * **永不抛异常**；非法输入产出 TokenKind::Invalid 并带位置，由 parser 决定是否致命；
> * 位置（行列）从 1 开始，用于诊断信息，不参与语义；
> * 长度为 0 的 token 只可能是 End（防止调用方死循环）。

- `enum class TokenKind : std::uint8_t`
- `struct Token`
- `class KeywordSet`
- `struct LexerOptions`
- `class Lexer`

### `dsl/mermaid.hpp`

> mermaid.hpp —— Mermaid 总入口（L17）
>
> 职责只有两件：
> 1. **识别**首行指令，判断这是哪种图（docs/guide/dsl_reference.md 的表格口径）；
> 2. 分发到对应方言解析器。
>
> 分发去处的产物类型不同，这是刻意的：
> flowchart / classDiagram / stateDiagram → `AstGraph`（可 to_graph 落到 graph::Graph）
> sequenceDiagram                        → **不在这里**：序列图是时间轴模型，
> 见 mermaid_sequence.hpp 的 `parse_sequence()`；本入口对它返回 `Unsupported`
> 并在诊断里说明原因，**绝不假装解析成功**。
>
> 自动识别规则（首个非空、非注释行）：
> flowchart / graph   → Flowchart
> sequenceDiagram     → Sequence
> classDiagram        → Class
> stateDiagram(-v2)   → State
> 其它                → Unknown（由调用方决定是报错还是继续探测别的方言）

- `enum class MermaidDiagram : std::uint8_t`
- `struct MermaidOptions`

### `dsl/mermaid_class.hpp`

> mermaid_class.hpp —— Mermaid classDiagram（L17）
>
> 类图是"图 + 节点内容"，因此产物仍是 `AstGraph`：
> * 类 = 节点，类体与方法逐行原文进节点属性 `member`（多条）；
> * 关系 = 边，**语义写进边属性 `relation`**：inheritance / composition /
> aggregation / association / dependency / realization；
> * 布局仍交给 `graph::layout`，渲染交给 `graph/diagrams`（本层不画东西）。
>
> ✅ 支持
> `classDiagram` 头部；`direction LR`
> `class 名称`、`class 名称 { … }`、`class 名称 as 别名`、`class 名称["显示名"]`
> `A <|-- B`、`A --|> B`、`A *-- B`、`A o-- B`、`A --> B`、`A ..> B`、`A ..|> B`
> `A --> B : 标签`、`A "1" --> "*" B`（多重度进边属性 `from_multiplicity` / `to_multiplicity`）
> `A : +成员()`（单行成员补写）
> `<<interface>>` / `<<abstract>>` 构造型 → 节点属性 `stereotype`
> ⛔ 认出但忽略：`note for`、`style`/`classDef`/`class` 着色语句、`namespace`/`package`（记 `namespace` 属性）
> ⛔ 不支持：泛型 `~T~` 的语义解释（原文保留在成员文本里）、关系方向的双箭头细节
>
> 方向语义（最容易搞反，测试锁死）：
> `A <|-- B` → B 继承 A，边 from=B to=A（三角指向父类 A）
> `A --|> B` → A 继承 B，边 from=A to=B

- `struct ClassParseOptions`

### `dsl/mermaid_flow.hpp`

> mermaid_flow.hpp —— Mermaid flowchart 语法（L17）
>
> 支持范围（**明确列出，避免"以为支持"**）：
> ✅ 头部 `flowchart TD` / `graph LR` / `graph G { }`（图名与方向）
> ✅ 节点：裸引用 `A`、`A[标签]`、`A(标签)`、`A([标签])`、`A((标签))`、
> `A{标签}`、`A{{标签}}`、`A>标签]`
> ✅ 边：`-->` `---` `-.->` `-.-` `==>` `===` `<-->` `--x` `--o`
> ✅ 边标签两种写法：`A -->|文字| B` 与 `A -- 文字 --> B`
> ✅ 边链：`A --> B --> C`
> ✅ 子图：`subgraph 名称` … `end`（子图名记为节点属性 `group`，不做嵌套布局）
> ⛔ 忽略但**不报错**的指令：`classDef` / `class` / `click` / `style` / `linkStyle` /
> `direction`（后者的值仍会被记录到 AstGraph::direction）
> ⛔ 本切片不支持的：节点 `:::class` 后缀、`&` 并列节点、`--o`/`--x` 的
> 方向语义细节（统一按 AtTarget 处理）
>
> 诊断：解析失败返回解析器的错误码，可选地把首个诊断写到 out_diagnostic。

- `struct FlowchartParseOptions`

### `dsl/mermaid_sequence.hpp`

> mermaid_sequence.hpp —— Mermaid sequenceDiagram（L17）
>
> **为什么这里不是 AstGraph**：序列图的时间轴语义（消息顺序、激活、生命线）
> 无法用"节点 + 边"无损表达——硬塞进去会得到一个既不是图、也不能画序列图的
> 半成品。这与本库对"三物种后端不做跨渲染模型转换"的态度一致：
> 模型不匹配就承认，不硬套。
>
> 因此本方言导出**自己的类型** `AstSequence`，并且**不登记进 DslRegistry**
> （注册表的契约是 `Result<AstGraph>`，见 dsl_registry.hpp）。序列图渲染器落地时
> 直接消费 `AstSequence` 即可，不需要改动本层。
>
> ✅ 支持
> `sequenceDiagram` 头部
> `participant A as 别名` / `actor A` / `database A`
> `A->>B: 文本`、`A-->>B: 文本`（虚线）、`A-)B`（开口）、`A-xB`（叉）、
> `A->B` / `A-->B`（无箭头），后接 `+` / `-` 的激活简写
> `activate A` / `deactivate A`（记到**上一条消息**的 `activate`/`deactivate`）
> `Note left of A: 文本` / `Note right of A: …` / `Note over A,B: …`
> `loop`/`alt`/`else`/`opt`/`par`/`critical`/`rect`/`break` 块语句：块标签、嵌套深度、
> 分支（alt 的 else / par 的 and）以及每条消息的归属都进 AST（见 SequenceBlock）
> `%%` 注释
> ⛔ 认出但忽略：`autonumber`、`title`、`box`、`link`、`links`、`create`/`destroy`
> 参与者、`participant` 的样式参数
> ⛔ 不支持：递归激活栈的精确配对

- `enum class MessageKind : std::uint8_t`
- `struct SequenceParticipant`
- `struct SequenceBranch`
- `struct SequenceBlock`
- `struct SequenceMessage`
- `struct SequenceNote`
- `struct AstSequence`
- `struct SequenceParseOptions`

### `dsl/mermaid_state.hpp`

> mermaid_state.hpp —— Mermaid stateDiagram（L17）
>
> 状态机天然是**图**（状态=节点、迁移=边），因此本方言的产物就是 `AstGraph`，
> 可以直接 `to_graph()` 落到 `graph::Graph` 复用分层布局与正交路由。
>
> ✅ 支持
> `stateDiagram` / `stateDiagram-v2` 头部、`direction LR` 等方向
> `A --> B`、`A --> B : 事件[守卫]/动作`、`A -- B`（等价于 -->）
> `[*] --> A`（A 记为初始态，节点属性 `initial=true`）
> `A --> [*]`（A 记为终态，节点属性 `final=true`）
> `state X { … }` 组合态：X 记 `composite=true`，块内状态记 `parent=X`（不做嵌套布局）
> `state X as 显示名`、`state "显示名" as X`
> `note left of X : …` / `note right of X : …` → 节点属性 `note`
> ⛔ 认出但忽略（不影响图结构）：`note` 的其它形态、`classDef`/`class`/`style`/`click`
> ⛔ 不支持：`--` 上的并发区域（`--` 分行）、`<<choice>>`/`<<fork>>` 等构造型语义

- `struct StateParseOptions`

### `dsl/parser_base.hpp`

> parser_base.hpp —— 递归下降解析框架（L17）
>
> 所有方言共用同一套"读 token 的手感"：peek/advance/match/skip_line + 诊断记录。
> 设计取向（与 core/error.hpp 的错误策略一致）：
> * 解析**不抛异常**：错误记录进 ParseDiagnostic，由方言入口转成 Result 的错误码；
> * 只保留**第一个**错误（后续错误往往是它引发的连锁噪声）；
> * 关键不变量：任何循环都必须保证 index 前进，否则 fuzz 输入会让解析器挂死。

- `class ParserBase`

### `dsl/plantuml.hpp`

> plantuml.hpp —— PlantUML 类图语法（L17）
>
> 支持范围（**明确列出，避免"以为支持"**）：
> ✅ 包裹：`@startuml [名字]` … `@enduml`（任一端缺失 → ParseError）
> ✅ 注释：`'` 行注释、单行 `/' … '/` 块注释（多行块注释见"不支持"）
> ✅ 类声明：`class 名称`、`class 名称 as 别名`、`class 名称 { …体… }`，
> 另把 `interface` / `enum` / `abstract class` 当同类处理（都建一个节点）
> ✅ 类体：`{` … `}` 内**每一行原文**落进该节点 attributes（键 "member"，可多条），
> **不解析**成员语法（可见性/类型/方法一律原样保留）
> ✅ 关系：`-->`、`--`、`--|>`、`<|--`、`..>`、`..|>`、`*--`、`o--`（另收 `--*`/`--o`/`<|..`）
> —— 语义写进 AstEdge::attributes 键 "relation"：
> inheritance / composition / aggregation / association / dependency；
> 虚线（`..`）写进 AstEdge::line_style="dashed"；箭头统一用 ArrowKind；
> `A <|-- B` 这类"箭头在左端"的写法会**交换** from/to（B 继承 A ⇒ from=B,to=A）
> ✅ 关系标签 `A --> B : label`（取 `:` 到行尾的原文）
> ✅ 多重度 `A "1" --> "*" B`（写进 edge attributes 键 from_multiplicity / to_multiplicity）
> ⛔ 认出但**忽略**（不改变图结构）：`note`（单行 `note … : …` 与块 `note …`/`end note`）、
> `skinparam`、`title`/`caption`/`legend`、`package`/`namespace` 块头（块内语句仍按顶层解析）、
> 以及一切既不是类声明也不是已识别关系的行——**整行跳过、继续**
> ⛔ **不支持**：多行 `/' … '/` 块注释（词法层按行注释处理，内部行会被当作未识别行）、
> 泛型 `Foo<T>`、构造型 `<<…>>`、`hide/show` 的过滤语义、组件/时序/活动等其他 PlantUML 图族
>
> 为什么宽松：PlantUML 方言极杂且大量语法与布局有关。这里只承诺"类图的关系骨架"，
> 其余一律不猜——**认不出就整行跳过**，绝不让未识别的行静默改变已解析出的节点/边。
>
> 诊断：失败返回解析器错误码（ParseError 语法错 / OutOfRange 超 max_nodes），
> 可选地把首个诊断写到 out_diagnostic；任何路径都**不抛异常**。

- `struct PlantUmlParseOptions`

### `dsl/table_markdown.hpp`

> table_markdown.hpp —— GitHub-Flavored Markdown 管道表格（L17）
>
> 支持范围（**明确列出，避免"以为支持"**）：
> ✅ 表头行 + 分隔行（`---` / `:---` / `---:` / `:---:`）+ 若干数据行
> ✅ 行首尾的 `|` 可省；单元格前后空白被裁剪
> ✅ 单元格内 `\|` 还原为字面 `|`；反引号代码段内的 `|` 不作列分隔
> ✅ 对齐信息（None/Left/Center/Right）经 TableAlignment 出参返回
> ⛔ 认出但忽略：除 `\|` 与 `\\` 外的反斜杠转义按原文保留，不做解释；
> 未闭合的反引号按普通文本处理（不报错）
> ⛔ 本切片不支持：HTML `<table>`、单元格内换行、colspan/rowspan、嵌套表格
>
> 列数策略：**以表头列数为准**。数据行多出的列被裁剪、缺失的列补空串；
> 分隔行必须与表头列数一致，否则按解析错误处理（GFM 要求相等）。
> 表格在首个空行或首个不含 `|` 的行处结束。
>
> 诊断：解析失败返回错误码，可选地把**首个**诊断写到 out_diagnostic。

- `struct TableAlignment`
- `struct MarkdownTableOptions`

## widget（L18）

### `widget/a11y/a11y_tree_export.hpp`

> @concept C-12
> a11y_tree_export.hpp.hpp —— 无障碍树导出
> 手工填实：把节点名与角色拼成文本树。

- `class A11yTreeExport`

### `widget/a11y/announce.hpp`

> @concept C-12
> announce.hpp —— 无障碍播报容器

- `class AnnounceComponent final : public ::termchart::widget::ComponentBase<AnnounceComponent, ContainerBehavior>`

### `widget/a11y/aria.hpp`

> @concept C-12
> aria.hpp.hpp —— ARIA 属性表
> 手工填实：按名字保存 ARIA 属性。

- `class Aria`

### `widget/a11y/aria_describedby.hpp`

> @concept C-12
> aria_describedby.hpp.hpp —— ARIA 描述引用
> 手工填实：保存描述元素的 id。

- `class AriaDescribedby`

### `widget/a11y/aria_live.hpp`

> @concept C-12
> aria_live.hpp.hpp —— ARIA 实时区域
> 手工填实：保存实时播报策略。

- `enum class LivePolicy : std::uint8_t`
- `class AriaLive`

### `widget/a11y/cursor_visibility.hpp`

> @concept C-12
> cursor_visibility.hpp.hpp —— 光标可见性
> 手工填实：保存光标是否可见。

- `class CursorVisibility`

### `widget/a11y/focus_manager.hpp`

> @concept C-12
> focus_manager.hpp.hpp —— 焦点管理
> 手工填实：按 id 记录当前焦点。

- `class FocusManager`

### `widget/a11y/focus_trap.hpp`

> @concept C-12
> focus_trap.hpp.hpp —— 焦点陷阱
> 手工填实：记录陷阱范围的首尾 id。

- `class FocusTrap`

### `widget/a11y/forced_colors.hpp`

> @concept C-12
> forced_colors.hpp.hpp —— 强制颜色
> 手工填实：标记系统是否接管配色。

- `class ForcedColors`

### `widget/a11y/high_contrast.hpp`

> @concept C-12
> high_contrast.hpp.hpp —— 高对比度
> 手工填实：标记高对比度模式。

- `class HighContrast`

### `widget/a11y/hit_target.hpp`

> @concept C-12
> hit_target.hpp.hpp —— 命中目标尺寸
> 手工填实：记录命中区域的最小尺寸。

- `struct HitTarget`

### `widget/a11y/keyboard_nav.hpp`

> @concept C-12
> keyboard_nav.hpp.hpp —— 键盘导航
> 手工填实：按方向键产生导航意图。

- `enum class NavDirection : std::uint8_t`
- `class KeyboardNav`

### `widget/a11y/landmark.hpp`

> @concept C-12
> landmark.hpp.hpp —— 地标标记
> 手工填实：保存地标角色名。

- `class Landmark`

### `widget/a11y/reduced_motion.hpp`

> @concept C-12
> reduced_motion.hpp.hpp —— 减少动效
> 手工填实：标记是否要求减少动效。

- `class ReducedMotion`

### `widget/a11y/roving_tabindex.hpp`

> @concept C-12
> roving_tabindex.hpp.hpp —— Roving Tabindex
> 手工填实：在一组 id 中维护单一 tab 停靠点。

- `class RovingTabindex`

### `widget/a11y/screen_reader_bridge.hpp`

> @concept C-12
> screen_reader_bridge.hpp.hpp —— 读屏桥
> 手工填实：登记播报回调。

- `class ScreenReaderBridge`

### `widget/a11y/skip_link.hpp`

> @concept C-12
> skip_link.hpp —— 跳转链接

- `class SkipLinkComponent final : public ::termchart::widget::ComponentBase<SkipLinkComponent, ContainerBehavior>`

### `widget/a11y/text_scale.hpp`

> @concept C-12
> text_scale.hpp.hpp —— 文本缩放
> 手工填实：保存文本缩放系数。

- `class TextScale`

### `widget/atom/badge.hpp`

> @concept C-11
> badge.hpp —— 徽标

- `class BadgeComponent final : public ::termchart::widget::ComponentBase<BadgeComponent, ContainerBehavior>`

### `widget/atom/empty_state.hpp`

> @concept C-11
> empty_state.hpp —— 空状态占位

- `class EmptyStateComponent final : public ::termchart::widget::ComponentBase<EmptyStateComponent, ContainerBehavior>`

### `widget/atom/gauge.hpp`

> @concept C-11
> gauge.hpp —— 仪表盘（连续值）

- `class GaugeComponent final : public ::termchart::widget::ComponentBase<GaugeComponent, ContinuousBehavior>`

### `widget/atom/metric_tile.hpp`

> @concept C-11
> metric_tile.hpp —— 指标卡片

- `class MetricTileComponent final : public ::termchart::widget::ComponentBase<MetricTileComponent, ContainerBehavior>`

### `widget/atom/progress.hpp`

> @concept C-11
> progress.hpp —— 进度条（连续值）

- `class ProgressComponent final : public ::termchart::widget::ComponentBase<ProgressComponent, ContinuousBehavior>`

### `widget/atom/skeleton.hpp`

> @concept C-11
> skeleton.hpp —— 骨架屏占位

- `class SkeletonComponent final : public ::termchart::widget::ComponentBase<SkeletonComponent, ContainerBehavior>`

### `widget/atom/sparkline.hpp`

> @concept C-11
> sparkline.hpp —— 迷你走势图

- `class SparklineComponent final : public ::termchart::widget::ComponentBase<SparklineComponent, ChartBehavior>`

### `widget/atom/stat.hpp`

> @concept C-11
> stat.hpp —— 统计数值块

- `class StatComponent final : public ::termchart::widget::ComponentBase<StatComponent, ContainerBehavior>`

### `widget/atom/tag.hpp`

> @concept C-11
> tag.hpp —— 标签

- `class TagComponent final : public ::termchart::widget::ComponentBase<TagComponent, ContainerBehavior>`

### `widget/behavior/chart.hpp`

> @concept C-02 C-09 C-11
> behavior/chart.hpp —— 图表：chart / sparkline（数据 → 轴/刻度/标签/柱）
> （P0 拆分自 behaviors.hpp，§17.34.2 第 1 步：8 个 Behavior 各自独立成头，
> 算法逐行保留——measure/build/键位不是转发。）

- （无命名空间级声明，或为纯宏 / 伞形头）

### `widget/behavior/common.hpp`

> behavior/common.hpp —— 8 类 Behavior 共用的 Node IR 构建工具（P0 拆分自
> behaviors.hpp；只有这三条共享 helper，各 Behavior 的算法在各自文件里）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `widget/behavior/container.hpp`

> @concept C-02 C-09 C-11
> behavior/container.hpp —— 布局容器：hbox / vbox / grid / dock
> （P0 拆分自 behaviors.hpp，§17.34.2 第 1 步：8 个 Behavior 各自独立成头，
> 算法逐行保留——measure/build/键位不是转发。）

- （无命名空间级声明，或为纯宏 / 伞形头）

### `widget/behavior/continuous.hpp`

> @concept C-02 C-09 C-11
> behavior/continuous.hpp —— 连续值：slider / progress / scrollbar
> （P0 拆分自 behaviors.hpp，§17.34.2 第 1 步：8 个 Behavior 各自独立成头，
> 算法逐行保留——measure/build/键位不是转发。）

- （无命名空间级声明，或为纯宏 / 伞形头）

### `widget/behavior/discrete.hpp`

> @concept C-02 C-09 C-11
> behavior/discrete.hpp —— 离散选择：tabs / radio / segmented
> （P0 拆分自 behaviors.hpp，§17.34.2 第 1 步：8 个 Behavior 各自独立成头，
> 算法逐行保留——measure/build/键位不是转发。）

- （无命名空间级声明，或为纯宏 / 伞形头）

### `widget/behavior/push.hpp`

> @concept C-02 C-09 C-11
> behavior/push.hpp —— 简单按钮：button / checkbox / toggle
> （P0 拆分自 behaviors.hpp，§17.34.2 第 1 步：8 个 Behavior 各自独立成头，
> 算法逐行保留——measure/build/键位不是转发。）

- （无命名空间级声明，或为纯宏 / 伞形头）

### `widget/behavior/table.hpp`

> @concept C-02 C-09 C-11
> behavior/table.hpp —— 二维滚动：data_table / grid
> （P0 拆分自 behaviors.hpp，§17.34.2 第 1 步：8 个 Behavior 各自独立成头，
> 算法逐行保留——measure/build/键位不是转发。）

- （无命名空间级声明，或为纯宏 / 伞形头）

### `widget/behavior/text_edit.hpp`

> @concept C-02 C-09 C-11
> behavior/text_edit.hpp —— 文本编辑：text_input / text_area
> （P0 拆分自 behaviors.hpp，§17.34.2 第 1 步：8 个 Behavior 各自独立成头，
> 算法逐行保留——measure/build/键位不是转发。）

- （无命名空间级声明，或为纯宏 / 伞形头）

### `widget/behavior/tree.hpp`

> @concept C-02 C-09 C-11
> behavior/tree.hpp —— 层级展开：tree_view / menu
> （P0 拆分自 behaviors.hpp，§17.34.2 第 1 步：8 个 Behavior 各自独立成头，
> 算法逐行保留——measure/build/键位不是转发。）

- （无命名空间级声明，或为纯宏 / 伞形头）

### `widget/behavior.hpp`

> @concept C-02 C-09 C-11
> behavior.hpp —— 组件行为层基类：真实状态 + 内容测量 + 形状绘制 + 键位表
>
> 语义层（NodeDesc/契约）只回答"这是什么"；行为层回答"它怎么响应、占多大、
> 长什么样"。Element::build 拿不到 surface/字体，所以绘制在本层只产出带
> ContentKind(Fill/Line/Text) 与真实 box/text/state 的 Node IR，落笔由后端唯一负责。
> 八类模式：连续值 / 离散选择 / 二维滚动 / 层级展开 / 文本编辑 / 浮层菜单 /
> 图表 / 简单按钮。每类有真实状态迁移与键位，不转发通用壳。

- `enum class BehaviorKind : std::uint8_t`
- `enum class KeyAction : std::uint8_t`
- `struct KeyBinding`
- `class Behavior : public Element`

### `widget/behaviors.hpp`

> @concept C-02 C-09 C-11
> behaviors.hpp —— 八类真实行为实现（继承 Behavior，各自有 measure/build/键位算法）
>
> 每类都是真算法：measure 从内容算尺寸，build 产出带 Fill/Line/Text 与真实
> box/text/state 的 Node IR，不是 shell_.build 转发。绘制只产 IR，不动设备。

- `class ContinuousBehavior final : public Behavior`
- `class DiscreteBehavior final : public Behavior`
- `class TableBehavior final : public Behavior`
- `class TreeBehavior final : public Behavior`
- `class TextEditBehavior final : public Behavior`
- `class ChartBehavior final : public Behavior`
- `class PushBehavior final : public Behavior`
- `class ContainerBehavior final : public Behavior`

### `widget/binding/async_binding.hpp`

> @concept C-02
> async_binding.hpp.hpp —— 异步绑定
> 手工填实：按请求 id 记录异步结果。

- `class AsyncBinding`

### `widget/binding/collection_binding.hpp`

> @concept C-02
> collection_binding.hpp.hpp —— 集合绑定
> 手工填实：保存有序值集合。

- `class CollectionBinding`

### `widget/binding/data_binding.hpp`

> @concept C-02
> data_binding.hpp.hpp —— 数据绑定
> 手工填实：把路径映射到取值回调。

- `class DataBinding`

### `widget/binding/format_binding.hpp`

> @concept C-02
> format_binding.hpp.hpp —— 格式绑定
> 手工填实：按格式模板渲染值。

- `class FormatBinding`

### `widget/binding/refresh_policy.hpp`

> @concept C-02
> refresh_policy.hpp.hpp —— 刷新策略
> 手工填实：按间隔决定是否刷新。

- `class RefreshPolicy`

### `widget/binding/validation_binding.hpp`

> @concept C-02
> validation_binding.hpp.hpp —— 校验绑定
> 手工填实：按校验函数判断值是否合法。

- `class ValidationBinding`

### `widget/binding.hpp`

> binding.hpp —— 显式数据绑定（Textual reactive/watch 的 C++ 翻译）
>
> C++ 没有反射/命名约定（watch_<name>），因此绑定必须是显式调用：
> auto sub = bind(observable, [&w](int v) { w.set_value(v); });
> 双向绑定把两个 Observable 互相订阅；Observable 自带的"值未变不通知"
> 与重入挂起机制保证不会无限回环。

- `class BindingBase`
- `struct TwoWayBinding`

### `widget/border.hpp`

> border.hpp —— 即时模式边框绘制（header-only，无状态）
>
> 与 immediate_widget.hpp 同风格：不持有状态，调用方传入 canvas + rect +
> 主题，每次调用重描完整边框。box-drawing 字符取自 Unicode，配色用
> ThemePalette.border。矩形不足 2 格宽/高时退化为单边（不崩、不画四角）。

- `enum class BorderStyle`

### `widget/chart/annotation_layer.hpp`

> @concept C-11
> annotation_layer.hpp —— 图表标注层

- `class AnnotationLayerComponent final : public ::termchart::widget::ComponentBase<AnnotationLayerComponent, ContainerBehavior>`

### `widget/chart/axis_editor.hpp`

> @concept C-11
> axis_editor.hpp —— 坐标轴编辑器

- `class AxisEditorComponent final : public ::termchart::widget::ComponentBase<AxisEditorComponent, TextEditBehavior>`

### `widget/chart/brush_layer.hpp`

> @concept C-11
> brush_layer.hpp —— 笔刷选择层

- `class BrushLayerComponent final : public ::termchart::widget::ComponentBase<BrushLayerComponent, ContainerBehavior>`

### `widget/chart/chart_error_state.hpp`

> @concept C-11
> chart_error_state.hpp —— 图表错误态

- `class ChartErrorStateComponent final : public ::termchart::widget::ComponentBase<ChartErrorStateComponent, ChartBehavior>`

### `widget/chart/chart_export_menu.hpp`

> @concept C-11
> chart_export_menu.hpp —— 图表导出菜单

- `class ChartExportMenuComponent final : public ::termchart::widget::ComponentBase<ChartExportMenuComponent, TreeBehavior>`

### `widget/chart/chart_loading_state.hpp`

> @concept C-11
> chart_loading_state.hpp —— 图表加载态

- `class ChartLoadingStateComponent final : public ::termchart::widget::ComponentBase<ChartLoadingStateComponent, ContinuousBehavior>`

### `widget/chart/chart_panel.hpp`

> @concept C-11
> chart_panel.hpp —— 图表面板

- `class ChartPanelComponent final : public ::termchart::widget::ComponentBase<ChartPanelComponent, ChartBehavior>`

### `widget/chart/chart_preset_picker.hpp`

> @concept C-11
> chart_preset_picker.hpp —— 图表预设选择器

- `class ChartPresetPickerComponent final : public ::termchart::widget::ComponentBase<ChartPresetPickerComponent, ChartBehavior>`

### `widget/chart/chart_toolbar.hpp`

> @concept C-11
> chart_toolbar.hpp —— 图表工具栏

- `class ChartToolbarComponent final : public ::termchart::widget::ComponentBase<ChartToolbarComponent, ChartBehavior>`

### `widget/chart/chart_widget.hpp`

> @concept C-11
> chart_widget.hpp —— 图表挂载件

- `class ChartWidgetComponent final : public ::termchart::widget::ComponentBase<ChartWidgetComponent, ChartBehavior>`

### `widget/chart/crosshair_layer.hpp`

> @concept C-11
> crosshair_layer.hpp —— 十字准线层

- `class CrosshairLayerComponent final : public ::termchart::widget::ComponentBase<CrosshairLayerComponent, ContainerBehavior>`

### `widget/chart/dashboard_grid.hpp`

> @concept C-11
> dashboard_grid.hpp —— 仪表盘网格

- `class DashboardGridComponent final : public ::termchart::widget::ComponentBase<DashboardGridComponent, TableBehavior>`

### `widget/chart/data_probe.hpp`

> @concept C-11
> data_probe.hpp —— 数据探针

- `class DataProbeComponent final : public ::termchart::widget::ComponentBase<DataProbeComponent, ContainerBehavior>`

### `widget/chart/legend_group.hpp`

> @concept C-11
> legend_group.hpp —— 图例组

- `class LegendGroupComponent final : public ::termchart::widget::ComponentBase<LegendGroupComponent, ContainerBehavior>`

### `widget/chart/legend_widget.hpp`

> @concept C-11
> legend_widget.hpp —— 图例件

- `class LegendWidgetComponent final : public ::termchart::widget::ComponentBase<LegendWidgetComponent, ContainerBehavior>`

### `widget/chart/link_layer.hpp`

> @concept C-11
> link_layer.hpp —— 连线层

- `class LinkLayerComponent final : public ::termchart::widget::ComponentBase<LinkLayerComponent, ContainerBehavior>`

### `widget/chart/selection_sync.hpp`

> @concept C-11
> selection_sync.hpp —— 选区同步

- `class SelectionSyncComponent final : public ::termchart::widget::ComponentBase<SelectionSyncComponent, DiscreteBehavior>`

### `widget/chart/tooltip_layer.hpp`

> @concept C-11
> tooltip_layer.hpp —— 浮层提示层

- `class TooltipLayerComponent final : public ::termchart::widget::ComponentBase<TooltipLayerComponent, ContainerBehavior>`

### `widget/component_base.hpp`

> @concept C-02 C-11 C-12
> component_base.hpp —— 组件公共基类：所有转发函数只写一次，业务组件零重复函数
>
> 业务组件继承 ComponentBase<Beh>（CRTP），只需声明：
> * kName：注册名（静态字符串）
> * kRole / kLabel / kTier：契约三要素
> * 构造函数：把 Behavior 实例交给基类
> build / measure / handle / registered_name / default_contract / on_key /
> state_version / reset_transient / set_text / set_value / set_selected 全部
> 在基类实现一次，209 个组件不再各自抄一遍。
> 数学（显示宽度、缩放、布局累加）一律在 Behavior 与底层算法模块，不进业务头。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `widget/composite_widget.hpp`

> @concept C-11 C-12
> composite_widget.hpp —— 唯一驱动 NodeDesc 的类（规格 1.22.8 / 3.0.11，继承深度 1）
>
> 手写类由 check_widget_contract 静态检查；本类由 valid_tree + valid_contract 在运行期
> （编译期常量 desc 可 static_assert）校验。两条路共用同一张契约卡，不许各自演化。

- `class CompositeWidget final : public Element`
- `void build_node(const NodeDesc& desc, const BuildContext& ctx, Node& out)`

### `widget/container.hpp`

> @concept C-05 C-03
> container.hpp —— 容器基类：控件树中枢（保留模式几何 + 命中测试）
>
> 与 widget.hpp 的设计一致：Widget 只管身份/几何/命中测试，绘制走 immediate_widget
> 的即时函数。Container 在此基础上持有子控件（裸指针，生命周期由调用方管理），
> 提供递归命中测试与统一的 layout 契约。它是布局控件的公共基类。

- `enum class Alignment`
- `class Container : public Widget`

### `widget/containment.hpp`

> containment.hpp —— 三档 containment 位（header-only）
>
> 它为什么存在：296 个组件、每页上千个节点，`measure` 若每次都下钻到叶子，
> 改一个 padding 就是全树重算。containment 告诉引擎"这棵子树与外界在某个
> 维度上无关"，于是父 measure 可以直接跳过。
>
> 做成位掩码而不是三个 bool：三档本来就可以叠加（一个虚拟化列表既 size
> 又 paint 独立）；位掩码让"至少要 size 才敢跳过"这类判断写成一次与运算，
> 不会出现 `contain_size && !contain_layout` 的组合爆炸分支。

- `enum class Contain : std::uint8_t`

### `widget/contract.hpp`

> @concept C-12
> contract.hpp —— 组件契约三件套真身：Role / LabelSource / WidgetContract（P0 迁入，
> 自 role.hpp 与 node_desc.hpp；§17.34.2 第 1 步"迁出真东西"）。
>
> Role 是 catalog 契约卡的必填字段：读屏靠它决定"这是个按钮还是菜单项"，
> 门禁靠它断言"可聚焦的组件必须写明为何可聚焦"。默认 `None` 表示**未声明**，
> 不是"普通控件"——真需要中性角色时显式写 `Generic`，这样门禁能区分
> "忘了填" 与 "刻意填了泛型"。
>
> LabelSource 回答"名字从哪来"，因为读屏不能自己去猜：
> Text         —— 取控件自己的文本（按钮标题、输入框值）
> Value        —— 取当前值（滑块 42%）
> ChildrenText —— 拼接子件文本（容器/列表项）
> None         —— 纯装饰，**必须同时 hit=none**，否则读屏会念一个空名字
>
> WidgetContract 是契约卡 13 字段：CompositeWidget 与手写类必须满足同一份。

- `enum class Role : std::uint8_t`
- `enum class LabelSource : std::uint8_t`
- `struct WidgetContract`

### `widget/controls.hpp`

> controls.hpp —— 无状态即时组件：下拉框 / 单行文本框 / 单选组
>
> 模型与 immediate_widget.hpp（按钮/复选框）完全一致：
> * **不持有状态**：开合、高亮项、光标、选中项全部由调用方持有，每帧传入；
> * **返回"意图"不返回"沿"**：hovered+pressed 即报告点击/提交；调用方比对
> 自己上一帧收到的返回值即可得到沿；
> * **事件与几何正交**：退化几何只跳过绘制，不影响返回值；
> * 文本一律按 UTF-8 码点操作（光标按码点移动、退格删整个码点），
> 宽度按主码点数估（宽字符按 1 格计）。

- `enum class DropdownIntent : std::uint8_t`
- `struct DropdownInput`
- `struct DropdownResult`
- `struct TextBoxInput`
- `struct TextBoxResult`

### `widget/core/animation_driver.hpp`

> @concept C-01
> animation_driver.hpp.hpp —— 动画驱动
> 手工填实：按进度推进动画值。

- `class AnimationDriver`

### `widget/core/component.hpp`

> @concept C-11 C-12
> component.hpp —— 统一组件壳：登记名 + 契约卡 + desc 驱动（S11.1，header-only）
>
> 296 个组件共用这一个壳，不各自写状态机：壳持有句柄与契约卡，build 只消费
> arranger 给好的 box；算法一律委托 layout/core 与 scene IR。组件作者只实现 describe()。

- `class Component final : public Element`

### `widget/core/composition.hpp`

> @concept C-01
> composition.hpp —— 组合根容器

- `class CompositionComponent final : public ::termchart::widget::ComponentBase<CompositionComponent, ContainerBehavior>`

### `widget/core/context.hpp`

> @concept C-01
> context.hpp.hpp —— 上下文
> 手工填实：按名字保存跨组件共享值。

- `class Context`

### `widget/core/controlled.hpp`

> @concept C-01
> controlled.hpp.hpp —— 受控标记
> 手工填实：记录组件是否受控。

- `class Controlled`

### `widget/core/devtools_hook.hpp`

> @concept C-01
> devtools_hook.hpp.hpp —— 开发工具钩子
> 手工填实：登记开发工具回调。

- `class DevtoolsHook`

### `widget/core/drag_layer.hpp`

> @concept C-01
> drag_layer.hpp.hpp —— 拖拽层
> 手工填实：记录拖拽层顺序值。

- `class DragLayer`

### `widget/core/drag_source.hpp`

> @concept C-01
> drag_source.hpp.hpp —— 拖拽源标记
> 手工填实：记录拖拽负载名。

- `class DragSource`

### `widget/core/drop_target.hpp`

> @concept C-01
> drop_target.hpp.hpp —— 放置目标标记
> 手工填实：记录接受的负载名。

- `class DropTarget`

### `widget/core/error_boundary.hpp`

> @concept C-01
> error_boundary.hpp.hpp —— 错误边界
> 手工填实：记录捕获的错误信息。

- `class ErrorBoundary`

### `widget/core/fragment.hpp`

> @concept C-01
> fragment.hpp.hpp —— 片段标记
> 手工填实：以 id 表示片段。

- `class Fragment`

### `widget/core/gesture.hpp`

> @concept C-01
> gesture.hpp.hpp —— 手势状态
> 手工填实：记录拖拽起点与当前点。

- `struct Gesture`
- `class GestureDelta`

### `widget/core/hotkey_scope.hpp`

> @concept C-01
> hotkey_scope.hpp.hpp —— 快捷键作用域
> 手工填实：按作用域登记快捷键。

- `class HotkeyScope`

### `widget/core/key_id.hpp`

> @concept C-01
> key.hpp.hpp —— 组件键
> 手工填实：以 64 位 id 表示组件身份键。

- `class Key`

### `widget/core/lazy.hpp`

> @concept C-01
> lazy.hpp.hpp —— 懒加载标记
> 手工填实：记录是否已加载。

- `class Lazy`

### `widget/core/lifecycle.hpp`

> @concept C-01
> lifecycle.hpp.hpp —— 生命周期标记
> 手工填实：记录组件的挂载/卸载/销毁阶段。

- `enum class LifePhase : std::uint8_t`
- `class Lifecycle`

### `widget/core/memo.hpp`

> @concept C-01
> memo.hpp.hpp —— 记忆缓存
> 手工填实：按版本缓存计算结果。

- `class Memo`

### `widget/core/mount.hpp`

> @concept C-01
> mount.hpp.hpp —— 挂载状态
> 手工填实：记录组件是否已挂载。

- `class Mount`

### `widget/core/portal.hpp`

> @concept C-01
> portal.hpp.hpp —— 传送门标记
> 手工填实：记录目标容器名。

- `class Portal`

### `widget/core/props.hpp`

> @concept C-01
> props.hpp.hpp —— 属性表
> 手工填实：按名字保存组件属性。

- `class Props`

### `widget/core/reconcile.hpp`

> @concept C-01
> reconcile.hpp.hpp —— 同层调和
> 手工填实：按键比较新旧两列，产出增删保留决策。

- `enum class ReconcileOp : std::uint8_t`
- `class Reconcile`

### `widget/core/ref.hpp`

> @concept C-01
> ref.hpp.hpp —— 引用标记
> 手工填实：以 64 位 id 表示组件引用。

- `class Ref`

### `widget/core/size_observer.hpp`

> @concept C-01
> size_observer.hpp.hpp —— 尺寸观察
> 手工填实：记录最近一次尺寸。

- `class SizeObserver`

### `widget/core/slot.hpp`

> @concept C-01
> slot.hpp.hpp —— 插槽标记
> 手工填实：以字符串名表示插槽。

- `class Slot`

### `widget/core/state.hpp`

> @concept C-01
> state.hpp.hpp —— 状态标志
> 手工填实：记录组件状态位。

- `enum class StateFlag : std::uint8_t`
- `class State`

### `widget/core/suspense.hpp`

> @concept C-01
> suspense.hpp.hpp —— 挂起状态
> 手工填实：记录组件是否等待数据。

- `class Suspense`

### `widget/core/test_id.hpp`

> @concept C-01
> test_id.hpp.hpp —— 测试标识
> 手工填实：保存测试用标识字符串。

- `class TestId`

### `widget/core/transition.hpp`

> @concept C-01
> transition.hpp.hpp —— 过渡标记
> 手工填实：记录过渡是否进行中。

- `class Transition`

### `widget/core/visibility_observer.hpp`

> @concept C-01
> visibility_observer.hpp.hpp —— 可见性观察
> 手工填实：记录组件可见性。

- `class VisibilityObserver`

### `widget/data/card.hpp`

> @concept C-01 C-11
> card.hpp —— 数据卡片

- `class CardComponent final : public ::termchart::widget::ComponentBase<CardComponent, ContainerBehavior>`

### `widget/data/cell_editor.hpp`

> @concept C-01 C-11
> cell_editor.hpp —— 单元格编辑器

- `class CellEditorComponent final : public ::termchart::widget::ComponentBase<CellEditorComponent, TextEditBehavior>`

### `widget/data/cell_renderer.hpp`

> @concept C-01 C-11
> cell_renderer.hpp —— 单元格渲染器

- `class CellRendererComponent final : public ::termchart::widget::ComponentBase<CellRendererComponent, ContainerBehavior>`

### `widget/data/column_pin.hpp`

> @concept C-01 C-11
> column_pin.hpp —— 列固定

- `class ColumnPinComponent final : public ::termchart::widget::ComponentBase<ColumnPinComponent, ContainerBehavior>`

### `widget/data/column_reorder.hpp`

> @concept C-01 C-11
> column_reorder.hpp —— 列重排

- `class ColumnReorderComponent final : public ::termchart::widget::ComponentBase<ColumnReorderComponent, ContainerBehavior>`

### `widget/data/column_resize.hpp`

> @concept C-01 C-11
> column_resize.hpp —— 列宽调整

- `class ColumnResizeComponent final : public ::termchart::widget::ComponentBase<ColumnResizeComponent, ContainerBehavior>`

### `widget/data/comparison_view.hpp`

> @concept C-01 C-11
> comparison_view.hpp —— 对比视图

- `class ComparisonViewComponent final : public ::termchart::widget::ComponentBase<ComparisonViewComponent, TableBehavior>`

### `widget/data/csv_viewer.hpp`

> @concept C-01 C-11
> csv_viewer.hpp —— CSV 查看器

- `class CsvViewerComponent final : public ::termchart::widget::ComponentBase<CsvViewerComponent, TableBehavior>`

### `widget/data/detail_panel.hpp`

> @concept C-01 C-11
> detail_panel.hpp —— 详情面板

- `class DetailPanelComponent final : public ::termchart::widget::ComponentBase<DetailPanelComponent, ContainerBehavior>`

### `widget/data/heatmap_matrix.hpp`

> @concept C-01 C-11
> heatmap_matrix.hpp —— 热力矩阵

- `class HeatmapMatrixComponent final : public ::termchart::widget::ComponentBase<HeatmapMatrixComponent, TableBehavior>`

### `widget/data/hex_viewer.hpp`

> @concept C-01 C-11
> hex_viewer.hpp —— 十六进制查看器

- `class HexViewerComponent final : public ::termchart::widget::ComponentBase<HexViewerComponent, TableBehavior>`

### `widget/data/json_viewer.hpp`

> @concept C-01 C-11
> json_viewer.hpp —— JSON 查看器

- `class JsonViewerComponent final : public ::termchart::widget::ComponentBase<JsonViewerComponent, TableBehavior>`

### `widget/data/kpi_board.hpp`

> @concept C-01 C-11
> kpi_board.hpp —— KPI 看板

- `class KpiBoardComponent final : public ::termchart::widget::ComponentBase<KpiBoardComponent, ContainerBehavior>`

### `widget/data/kv_list.hpp`

> @concept C-01 C-11
> kv_list.hpp —— 键值列表

- `class KvListComponent final : public ::termchart::widget::ComponentBase<KvListComponent, TableBehavior>`

### `widget/data/log_stream.hpp`

> @concept C-01 C-11
> log_stream.hpp —— 日志流视图

- `class LogStreamComponent final : public ::termchart::widget::ComponentBase<LogStreamComponent, ContainerBehavior>`

### `widget/data/master_detail.hpp`

> @concept C-01 C-11
> master_detail.hpp —— 主从视图

- `class MasterDetailComponent final : public ::termchart::widget::ComponentBase<MasterDetailComponent, ContainerBehavior>`

### `widget/data/media_view.hpp`

> @concept C-01 C-11
> media_view.hpp —— 媒体视图

- `class MediaViewComponent final : public ::termchart::widget::ComponentBase<MediaViewComponent, TableBehavior>`

### `widget/data/property_grid.hpp`

> @concept C-01 C-11
> property_grid.hpp —— 属性网格

- `class PropertyGridComponent final : public ::termchart::widget::ComponentBase<PropertyGridComponent, TableBehavior>`

### `widget/data/row_drag.hpp`

> @concept C-01 C-11
> row_drag.hpp —— 行拖拽

- `class RowDragComponent final : public ::termchart::widget::ComponentBase<RowDragComponent, ContainerBehavior>`

### `widget/data/table_aggregate.hpp`

> @concept C-01 C-11
> table_aggregate.hpp —— 聚合表

- `class TableAggregateComponent final : public ::termchart::widget::ComponentBase<TableAggregateComponent, TableBehavior>`

### `widget/data/table_editable.hpp`

> @concept C-01 C-11
> table_editable.hpp —— 可编辑表

- `class TableEditableComponent final : public ::termchart::widget::ComponentBase<TableEditableComponent, TableBehavior>`

### `widget/data/table_filter_builder.hpp`

> @concept C-01 C-11
> table_filter_builder.hpp —— 筛选构建器

- `class TableFilterBuilderComponent final : public ::termchart::widget::ComponentBase<TableFilterBuilderComponent, TableBehavior>`

### `widget/data/table_frozen.hpp`

> @concept C-01 C-11
> table_frozen.hpp —— 冻结列表

- `class TableFrozenComponent final : public ::termchart::widget::ComponentBase<TableFrozenComponent, TableBehavior>`

### `widget/data/table_group.hpp`

> @concept C-01 C-11
> table_group.hpp —— 分组表

- `class TableGroupComponent final : public ::termchart::widget::ComponentBase<TableGroupComponent, TableBehavior>`

### `widget/data/table_tree.hpp`

> @concept C-01 C-11
> table_tree.hpp —— 树形表

- `class TableTreeComponent final : public ::termchart::widget::ComponentBase<TableTreeComponent, TableBehavior>`

### `widget/data/table_virtual.hpp`

> @concept C-01 C-11
> table_virtual.hpp —— 虚拟化表

- `class TableVirtualComponent final : public ::termchart::widget::ComponentBase<TableVirtualComponent, TableBehavior>`

### `widget/data/thumbnail_grid.hpp`

> @concept C-01 C-11
> thumbnail_grid.hpp —— 缩略图网格

- `class ThumbnailGridComponent final : public ::termchart::widget::ComponentBase<ThumbnailGridComponent, TableBehavior>`

### `widget/data/timeline.hpp`

> @concept C-01 C-11
> timeline.hpp —— 时间线

- `class TimelineComponent final : public ::termchart::widget::ComponentBase<TimelineComponent, ContainerBehavior>`

### `widget/data/tree_table.hpp`

> @concept C-01 C-11
> tree_table.hpp —— 树表

- `class TreeTableComponent final : public ::termchart::widget::ComponentBase<TreeTableComponent, TableBehavior>`

### `widget/data/virtual_grid.hpp`

> @concept C-01 C-11
> virtual_grid.hpp —— 虚拟化网格

- `class VirtualGridComponent final : public ::termchart::widget::ComponentBase<VirtualGridComponent, TableBehavior>`

### `widget/data/virtual_list.hpp`

> @concept C-01 C-11
> virtual_list.hpp —— 虚拟化列表

- `class VirtualListComponent final : public ::termchart::widget::ComponentBase<VirtualListComponent, TableBehavior>`

### `widget/data/xml_viewer.hpp`

> @concept C-01 C-11
> xml_viewer.hpp —— XML 查看器

- `class XmlViewerComponent final : public ::termchart::widget::ComponentBase<XmlViewerComponent, TableBehavior>`

### `widget/data/yaml_viewer.hpp`

> @concept C-01 C-11
> yaml_viewer.hpp —— YAML 查看器

- `class YamlViewerComponent final : public ::termchart::widget::ComponentBase<YamlViewerComponent, TableBehavior>`

### `widget/data_table.hpp`

> data_table.hpp —— 无状态即时表格控件
>
> 复用 document::TableModel（L8）作为数据契约，不在 widget 层另造表格模型。
> 列宽按"表头 + 可见行"的最大字节宽计算；scroll 为数据行起始偏移。

- `void data_table(canvas::Canvas& canvas, Rect rect, const document::TableModel& model, std::size_t scroll, const ThemePalette& theme) noexcept`

### `widget/devtools/a11y.hpp`

> @concept C-12
> a11y.hpp —— 无障碍检查入口

- `class A11yComponent final : public ::termchart::widget::ComponentBase<A11yComponent, ContainerBehavior>`

### `widget/devtools/a11y_audit_panel.hpp`

> @concept C-12
> a11y_audit_panel.hpp —— 无障碍审计面板

- `class A11yAuditPanelComponent final : public ::termchart::widget::ComponentBase<A11yAuditPanelComponent, ContainerBehavior>`

### `widget/devtools/binding.hpp`

> @concept C-12
> binding.hpp —— 数据绑定检查入口

- `class BindingComponent final : public ::termchart::widget::ComponentBase<BindingComponent, ContainerBehavior>`

### `widget/devtools/catalog.hpp`

> @concept C-12
> catalog.hpp —— 组件目录检查入口

- `class CatalogComponent final : public ::termchart::widget::ComponentBase<CatalogComponent, ContainerBehavior>`

### `widget/devtools/chart_embed.hpp`

> @concept C-12
> chart_embed.hpp —— 图表嵌入预览

- `class ChartEmbedComponent final : public ::termchart::widget::ComponentBase<ChartEmbedComponent, ChartBehavior>`

### `widget/devtools/core.hpp`

> @concept C-12
> core.hpp —— 核心检查入口

- `class CoreComponent final : public ::termchart::widget::ComponentBase<CoreComponent, ContainerBehavior>`

### `widget/devtools/data.hpp`

> @concept C-12
> data.hpp —— 数据检查入口

- `class DataComponent final : public ::termchart::widget::ComponentBase<DataComponent, ContainerBehavior>`

### `widget/devtools/form.hpp`

> @concept C-12
> form.hpp —— 表单检查入口

- `class FormComponent final : public ::termchart::widget::ComponentBase<FormComponent, ContainerBehavior>`

### `widget/devtools/interaction_recorder.hpp`

> @concept C-12
> interaction_recorder.hpp —— 交互录制器

- `class InteractionRecorderComponent final : public ::termchart::widget::ComponentBase<InteractionRecorderComponent, ContainerBehavior>`

### `widget/devtools/layout.hpp`

> @concept C-12
> layout.hpp —— 布局检查入口

- `class LayoutComponent final : public ::termchart::widget::ComponentBase<LayoutComponent, ContainerBehavior>`

### `widget/devtools/matrix_preview.hpp`

> @concept C-12
> matrix_preview.hpp —— 矩阵预览

- `class MatrixPreviewComponent final : public ::termchart::widget::ComponentBase<MatrixPreviewComponent, TableBehavior>`

### `widget/devtools/nav.hpp`

> @concept C-12
> nav.hpp —— 导航检查入口

- `class NavComponent final : public ::termchart::widget::ComponentBase<NavComponent, ContainerBehavior>`

### `widget/devtools/overlay.hpp`

> @concept C-12
> overlay.hpp —— 浮层检查入口

- `class OverlayComponent final : public ::termchart::widget::ComponentBase<OverlayComponent, ContainerBehavior>`

### `widget/devtools/prop_editor.hpp`

> @concept C-12
> prop_editor.hpp —— 属性编辑器

- `class PropEditorComponent final : public ::termchart::widget::ComponentBase<PropEditorComponent, TextEditBehavior>`

### `widget/devtools/screenshot_runner.hpp`

> @concept C-12
> screenshot_runner.hpp —— 截图运行器

- `class ScreenshotRunnerComponent final : public ::termchart::widget::ComponentBase<ScreenshotRunnerComponent, ContainerBehavior>`

### `widget/devtools/state.hpp`

> @concept C-12
> state.hpp —— 状态检查入口

- `class StateComponent final : public ::termchart::widget::ComponentBase<StateComponent, ContainerBehavior>`

### `widget/devtools/story.hpp`

> @concept C-12
> story.hpp —— 故事检查入口

- `class StoryComponent final : public ::termchart::widget::ComponentBase<StoryComponent, ContainerBehavior>`

### `widget/devtools/text.hpp`

> @concept C-12
> text.hpp —— 文本检查入口

- `class TextComponent final : public ::termchart::widget::ComponentBase<TextComponent, ContainerBehavior>`

### `widget/devtools/theme.hpp`

> @concept C-12
> theme.hpp —— 主题检查入口

- `class ThemeComponent final : public ::termchart::widget::ComponentBase<ThemeComponent, ContainerBehavior>`

### `widget/devtools/token_inspector.hpp`

> @concept C-12
> token_inspector.hpp —— 令牌检查器

- `class TokenInspectorComponent final : public ::termchart::widget::ComponentBase<TokenInspectorComponent, ContainerBehavior>`

### `widget/devtools/widget.hpp`

> @concept C-12
> widget.hpp —— 组件检查入口

- `class WidgetComponent final : public ::termchart::widget::ComponentBase<WidgetComponent, ContainerBehavior>`

### `widget/dock.hpp`

> dock.hpp —— 五区停靠布局（top/bottom/left/right/center）

- `enum class DockRegion`
- `class Dock : public Container`

### `widget/element.hpp`

> @concept C-11 C-12
> element.hpp —— 唯一基类 Element（继承深度固定 1）与组件 IR Node（规格 3.0.10–3.0.12 / 6.32）
>
> build(ctx, node) 拿不到 surface / 字体 / 像素密度 / 颜色深度——想在 build 里画东西
> 编译期就做不到。它只消费 arrange 给好的 box，不产出布局结果。

- `enum class ContentKind : std::uint8_t`
- `struct Node`
- `struct BuildContext`
- `class Element`

### `widget/focus_order.hpp`

> focus_order.hpp —— Tab 顺序算法（header-only，纯数据，不遍历树）
>
> 为什么单独成头：这段算法同时属于三处（`screen` 的 Tab 键、`tree/data_table`
> 的 roving tabindex、门禁脚本的"连按 Tab 走一圈"），塞进哪一处都会让另两处
> include 一个不该依赖的头。这里只认 `TabStop` 值数组，谁收集谁负责。
>
> 顺序规则（与 HTML tabindex 一致，写死在这一处）：
> 1. `tabindex > 0` 的排最前，按 tabindex 升序；相同则保持传入的树序；
> 2. `tabindex == 0` 的按树序排在后面；
> 3. `tabindex < 0` **不进** Tab 顺序（仍可被鼠标/程序聚焦）；
> 4. 不可见、禁用、`focusable == false` 的节点直接剔除。
> 第 4 条是 S0 把 `focusable` 默认改成 false 之后的关键保险：即便某个容器
> 忘了声明，它也不会把 Tab 顺序撑爆——它压根进不来。

- `struct TabStop`

### `widget/focus_visual.hpp`

> @concept C-03
> focus_visual.hpp —— 焦点态与焦点视觉（header-only）
>
> 为什么是两组三态而不是两个 bool：
> * **FocusState**（结构态）回答"这个节点和焦点是什么关系"，映射 CSS 的
> `:focus` / `:focus-within`：容器在子件被聚焦时要能画出"组内活动"的边框，
> 而它自己并没有被聚焦。父禁用/父聚焦的向下传播也只看这一层。
> * **FocusVisual**（视觉态）回答"焦点环画不画、为什么画"，映射 `:focus-visible`：
> 鼠标点按钮不该画环，键盘 Tab 过来才该画。它是**输入方式的函数**，
> 与结构态正交（一个 Self 的节点既可以是 Programmatic 也可以是 Visible）。
> 合成一个枚举会立刻丢掉一个维度，所以拆两个。

- `enum class FocusState : std::uint8_t`
- `enum class FocusVisual : std::uint8_t`

### `widget/form/autocomplete.hpp`

> @concept C-01 C-02 C-12
> autocomplete.hpp —— 自动补全

- `class AutocompleteComponent final : public ::termchart::widget::ComponentBase<AutocompleteComponent, ContainerBehavior>`

### `widget/form/button.hpp`

> @concept C-01 C-02 C-12
> button.hpp —— 按钮（Push 行为：按下/释放，按 label 宽测量）

- `class ButtonComponent final : public ::termchart::widget::ComponentBase<ButtonComponent, PushBehavior>`

### `widget/form/cascader.hpp`

> @concept C-01 C-02 C-12
> cascader.hpp —— 级联选择

- `class CascaderComponent final : public ::termchart::widget::ComponentBase<CascaderComponent, ContainerBehavior>`

### `widget/form/checkbox.hpp`

> @concept C-01 C-02 C-12
> checkbox.hpp —— 复选框

- `class CheckboxComponent final : public ::termchart::widget::ComponentBase<CheckboxComponent, PushBehavior>`

### `widget/form/checkbox_group.hpp`

> @concept C-01 C-02 C-12
> checkbox_group.hpp —— 复选框组

- `class CheckboxGroupComponent final : public ::termchart::widget::ComponentBase<CheckboxGroupComponent, PushBehavior>`

### `widget/form/color_picker.hpp`

> @concept C-01 C-02 C-12
> color_picker.hpp —— 颜色选择器

- `class ColorPickerComponent final : public ::termchart::widget::ComponentBase<ColorPickerComponent, DiscreteBehavior>`

### `widget/form/combobox.hpp`

> @concept C-01 C-02 C-12
> combobox.hpp —— 组合框

- `class ComboboxComponent final : public ::termchart::widget::ComponentBase<ComboboxComponent, ContainerBehavior>`

### `widget/form/command_input.hpp`

> @concept C-01 C-02 C-12
> command_input.hpp —— 命令输入

- `class CommandInputComponent final : public ::termchart::widget::ComponentBase<CommandInputComponent, TextEditBehavior>`

### `widget/form/conditional_field.hpp`

> @concept C-01 C-02 C-12
> conditional_field.hpp —— 条件字段

- `class ConditionalFieldComponent final : public ::termchart::widget::ComponentBase<ConditionalFieldComponent, ContainerBehavior>`

### `widget/form/currency_input.hpp`

> @concept C-01 C-02 C-12
> currency_input.hpp —— 货币输入

- `class CurrencyInputComponent final : public ::termchart::widget::ComponentBase<CurrencyInputComponent, TextEditBehavior>`

### `widget/form/date_picker.hpp`

> @concept C-01 C-02 C-12
> date_picker.hpp —— 日期选择器

- `class DatePickerComponent final : public ::termchart::widget::ComponentBase<DatePickerComponent, DiscreteBehavior>`

### `widget/form/date_range_picker.hpp`

> @concept C-01 C-02 C-12
> date_range_picker.hpp —— 日期范围选择器

- `class DateRangePickerComponent final : public ::termchart::widget::ComponentBase<DateRangePickerComponent, DiscreteBehavior>`

### `widget/form/datetime_picker.hpp`

> @concept C-01 C-02 C-12
> datetime_picker.hpp —— 日期时间选择器

- `class DatetimePickerComponent final : public ::termchart::widget::ComponentBase<DatetimePickerComponent, DiscreteBehavior>`

### `widget/form/dropzone.hpp`

> @concept C-01 C-02 C-12
> dropzone.hpp —— 拖放区

- `class DropzoneComponent final : public ::termchart::widget::ComponentBase<DropzoneComponent, ContainerBehavior>`

### `widget/form/file_picker.hpp`

> @concept C-01 C-02 C-12
> file_picker.hpp —— 文件选择器

- `class FilePickerComponent final : public ::termchart::widget::ComponentBase<FilePickerComponent, DiscreteBehavior>`

### `widget/form/form_field.hpp`

> @concept C-01 C-02 C-12
> form_field.hpp —— 表单字段

- `class FormFieldComponent final : public ::termchart::widget::ComponentBase<FormFieldComponent, ContainerBehavior>`

### `widget/form/form_group.hpp`

> @concept C-01 C-02 C-12
> form_group.hpp —— 表单分组

- `class FormGroupComponent final : public ::termchart::widget::ComponentBase<FormGroupComponent, ContainerBehavior>`

### `widget/form/key_value_editor.hpp`

> @concept C-01 C-02 C-12
> key_value_editor.hpp —— 键值编辑器

- `class KeyValueEditorComponent final : public ::termchart::widget::ComponentBase<KeyValueEditorComponent, TextEditBehavior>`

### `widget/form/masked_input.hpp`

> @concept C-01 C-02 C-12
> masked_input.hpp —— 掩码输入

- `class MaskedInputComponent final : public ::termchart::widget::ComponentBase<MaskedInputComponent, TextEditBehavior>`

### `widget/form/mentions.hpp`

> @concept C-01 C-02 C-12
> mentions.hpp —— 提及输入

- `class MentionsComponent final : public ::termchart::widget::ComponentBase<MentionsComponent, TextEditBehavior>`

### `widget/form/month_picker.hpp`

> @concept C-01 C-02 C-12
> month_picker.hpp —— 月份选择器

- `class MonthPickerComponent final : public ::termchart::widget::ComponentBase<MonthPickerComponent, DiscreteBehavior>`

### `widget/form/number_input.hpp`

> @concept C-01 C-02 C-12
> number_input.hpp —— 数字输入

- `class NumberInputComponent final : public ::termchart::widget::ComponentBase<NumberInputComponent, TextEditBehavior>`

### `widget/form/otp_input.hpp`

> @concept C-01 C-02 C-12
> otp_input.hpp —— 一次性密码输入

- `class OtpInputComponent final : public ::termchart::widget::ComponentBase<OtpInputComponent, TextEditBehavior>`

### `widget/form/password_input.hpp`

> @concept C-01 C-02 C-12
> password_input.hpp —— 密码输入

- `class PasswordInputComponent final : public ::termchart::widget::ComponentBase<PasswordInputComponent, TextEditBehavior>`

### `widget/form/percent_input.hpp`

> @concept C-01 C-02 C-12
> percent_input.hpp —— 百分比输入

- `class PercentInputComponent final : public ::termchart::widget::ComponentBase<PercentInputComponent, TextEditBehavior>`

### `widget/form/quarter_picker.hpp`

> @concept C-01 C-02 C-12
> quarter_picker.hpp —— 季度选择器

- `class QuarterPickerComponent final : public ::termchart::widget::ComponentBase<QuarterPickerComponent, DiscreteBehavior>`

### `widget/form/radio.hpp`

> @concept C-01 C-02 C-12
> radio.hpp —— 单选框

- `class RadioComponent final : public ::termchart::widget::ComponentBase<RadioComponent, PushBehavior>`

### `widget/form/radio_group.hpp`

> @concept C-01 C-02 C-12
> radio_group.hpp —— 单选框组

- `class RadioGroupComponent final : public ::termchart::widget::ComponentBase<RadioGroupComponent, PushBehavior>`

### `widget/form/range_slider.hpp`

> @concept C-01 C-02 C-12
> range_slider.hpp —— 范围滑块

- `class RangeSliderComponent final : public ::termchart::widget::ComponentBase<RangeSliderComponent, ContinuousBehavior>`

### `widget/form/rating.hpp`

> @concept C-01 C-02 C-12
> rating.hpp —— 评分

- `class RatingComponent final : public ::termchart::widget::ComponentBase<RatingComponent, ContainerBehavior>`

### `widget/form/repeatable_group.hpp`

> @concept C-01 C-02 C-12
> repeatable_group.hpp —— 可重复分组

- `class RepeatableGroupComponent final : public ::termchart::widget::ComponentBase<RepeatableGroupComponent, TableBehavior>`

### `widget/form/slider.hpp`

> @concept C-01 C-02 C-12
> slider.hpp —— 滑块

- `class SliderComponent final : public ::termchart::widget::ComponentBase<SliderComponent, ContinuousBehavior>`

### `widget/form/switch.hpp`

> @concept C-01 C-02 C-12
> switch.hpp —— 开关

- `class SwitchComponent final : public ::termchart::widget::ComponentBase<SwitchComponent, PushBehavior>`

### `widget/form/tag_input.hpp`

> @concept C-01 C-02 C-12
> tag_input.hpp —— 标签输入

- `class TagInputComponent final : public ::termchart::widget::ComponentBase<TagInputComponent, TextEditBehavior>`

### `widget/form/text_input.hpp`

> @concept C-01 C-02 C-12
> text_input.hpp —— 文本输入

- `class TextInputComponent final : public ::termchart::widget::ComponentBase<TextInputComponent, TextEditBehavior>`

### `widget/form/time_picker.hpp`

> @concept C-01 C-02 C-12
> time_picker.hpp —— 时间选择器

- `class TimePickerComponent final : public ::termchart::widget::ComponentBase<TimePickerComponent, DiscreteBehavior>`

### `widget/form/toggle.hpp`

> @concept C-01 C-02 C-12
> toggle.hpp —— 切换

- `class ToggleComponent final : public ::termchart::widget::ComponentBase<ToggleComponent, PushBehavior>`

### `widget/form/transfer.hpp`

> @concept C-01 C-02 C-12
> transfer.hpp —— 穿梭框

- `class TransferComponent final : public ::termchart::widget::ComponentBase<TransferComponent, ContainerBehavior>`

### `widget/form/tree_select.hpp`

> @concept C-01 C-02 C-12
> tree_select.hpp —— 树选择

- `class TreeSelectComponent final : public ::termchart::widget::ComponentBase<TreeSelectComponent, TreeBehavior>`

### `widget/form/upload.hpp`

> @concept C-01 C-02 C-12
> upload.hpp —— 上传

- `class UploadComponent final : public ::termchart::widget::ComponentBase<UploadComponent, ContainerBehavior>`

### `widget/form/validation.hpp`

> @concept C-01 C-02 C-12
> validation.hpp —— 校验提示

- `class ValidationComponent final : public ::termchart::widget::ComponentBase<ValidationComponent, PushBehavior>`

### `widget/form/week_picker.hpp`

> @concept C-01 C-02 C-12
> week_picker.hpp —— 周选择器

- `class WeekPickerComponent final : public ::termchart::widget::ComponentBase<WeekPickerComponent, DiscreteBehavior>`

### `widget/grid_layout.hpp`

> grid_layout.hpp —— 网格布局（子控件按行列均分单元格）

- `class GridLayout : public Container`

### `widget/hbox.hpp`

> hbox.hpp —— 水平盒子布局（子控件自左向右排列，主轴 = x）

- `class HBox : public Container`

### `widget/immediate_widget.hpp`

> immediate_widget.hpp —— 无状态即时组件：按钮 / 复选框
>
> 组件模型（即时模式，参照 interaction/immediate.hpp 的路由思路但不依赖终端）：
> * **不持有任何状态**：输入旗标（hovered/pressed/...）由调用方每帧从自己的
> 事件流推导后传入，组件每次调用都重画完整外观；
> * **返回值是"意图"不是"沿"**：hovered && pressed && enabled 即报告
> clicked/toggled。不做按下→松开的沿检测——那需要记忆，属于状态，
> 调用方比对自己上一帧收到的返回值即可得到沿；
> * **事件与几何正交**：返回意图只由输入旗标决定（调用方负责用同一个
> rect 做命中测试），几何只决定绘制——退化几何不绘制、不崩、不影响
> 返回值。这样组件没有"画不出来就算没点中"的隐藏耦合。
>
> 标签按 UTF-8 码点截断（宽度按主码点数估，宽字符按 1 格计；需要精确
> East Asian 宽度时调用方应自行截断后再传入）。

- `struct ControlState`

### `widget/intent.hpp`

> @concept C-07
> intent.hpp —— 意图通道：可序列化、不改值、按 route 三段式传播（规格 1.21.2–1.21.9，header-only）
>
> Intent 是一条**数据**，不是地址：没有 std::function、没有裸指针、没有 Node*。
> 因此能存盘、能重放、能断言。store 只存"是什么"，这里只表达"请求做什么"。

- `enum class IntentKind : std::uint8_t`
- `enum class IntentScope : std::uint8_t`
- `enum class IntentDirection : std::uint8_t`
- `enum class IntentResult : std::uint8_t`
- `struct IntentPayload`
- `struct Intent`
- `struct IntentRegistration`
- `class IntentCodec`
- `class IntentCodecRegistry`
- `struct IntentHandler`
- `class IntentTree`
- `class IntentDispatcher`

### `widget/interaction/focus_scope.hpp`

> @concept C-03
> focus_scope.hpp —— Tab 顺序、scope 栈、roving、IME 边界与虚拟焦点（规格 1.13.1–1.13.10，header-only）
>
> Tab 顺序必须由树生成（S0 已提供 collect_tab_stops / order_tab_stops），调用方拼不出来；
> IME composition 期间绝不允许 propose —— 那会把未提交的拼音写进真值。

- `class FocusScopeStack`
- `class RovingTabStop`
- `class ImeGuard`
- `struct ActiveDescendant`

### `widget/interaction/pointer.hpp`

> @concept C-03 C-12
> pointer.hpp —— 指针三段式、a11y 树、浮层五层制与 inert/retargeting（规格 1.13.6–1.15.4，header-only）

- `enum class RoutePhase : std::uint8_t`
- `enum class RouteResult : std::uint8_t`
- `enum class PointerEvents : std::uint8_t`
- `enum class InertBit : std::uint8_t`
- `struct A11yNode`
- `enum class OverlayLayer : std::uint8_t`
- `enum class OverscrollPolicy : std::uint8_t`

### `widget/invalidation.hpp`

> @concept C-02
> invalidation.hpp —— 三段失效版本号（header-only）
>
> 为什么不是"一个 dirty bool"：三种失效的触发代价与传播范围完全不同。
> * paint      —— 只是重画，最常见的那个（hover、光标闪烁），必须免 measure；
> * measure    —— 尺寸可能变了，要重跑测量，但结构没变（改字号、文本变长）；
> * structure  —— 子件增删/顺序变了，命中表、焦点链、a11y 树都要重建。
> 一个 bool 会逼所有路径走最贵的那一段（正是"改一处变多处"的成本来源）。
>
> 不变式：bump 更贵的段，必须连带 bump 更便宜的两段——
> structure → structure/measure/paint；measure → measure/paint；paint 只动 paint。
> 这条在构造函数里固定为 1 起步（1 表示"还没算过"），所以首帧天然全失效。

- `struct Invalidation`

### `widget/layout/absolute.hpp`

> @concept C-09
> absolute.hpp —— 绝对定位

- `class AbsoluteComponent final : public ::termchart::widget::ComponentBase<AbsoluteComponent, ContainerBehavior>`

### `widget/layout/align.hpp`

> @concept C-09
> align.hpp —— 对齐容器

- `class AlignComponent final : public ::termchart::widget::ComponentBase<AlignComponent, ContainerBehavior>`

### `widget/layout/aspect_ratio.hpp`

> @concept C-09
> aspect_ratio.hpp —— 宽高比容器

- `class AspectRatioComponent final : public ::termchart::widget::ComponentBase<AspectRatioComponent, ContainerBehavior>`

### `widget/layout/center.hpp`

> @concept C-09
> center.hpp —— 居中容器

- `class CenterComponent final : public ::termchart::widget::ComponentBase<CenterComponent, ContainerBehavior>`

### `widget/layout/inset.hpp`

> @concept C-09
> inset.hpp —— 内嵌容器

- `class InsetComponent final : public ::termchart::widget::ComponentBase<InsetComponent, ContainerBehavior>`

### `widget/layout/masonry.hpp`

> @concept C-09
> masonry.hpp —— 瀑布流

- `class MasonryComponent final : public ::termchart::widget::ComponentBase<MasonryComponent, ContainerBehavior>`

### `widget/layout/resize_observer_layout.hpp`

> @concept C-09
> resize_observer_layout.hpp —— 尺寸观察布局

- `class ResizeObserverLayoutComponent final : public ::termchart::widget::ComponentBase<ResizeObserverLayoutComponent, ContainerBehavior>`

### `widget/layout/spacer.hpp`

> @concept C-09
> spacer.hpp —— 间距

- `class SpacerComponent final : public ::termchart::widget::ComponentBase<SpacerComponent, ContainerBehavior>`

### `widget/layout/splitter.hpp`

> @concept C-09
> splitter.hpp —— 分隔条

- `class SplitterComponent final : public ::termchart::widget::ComponentBase<SplitterComponent, ContainerBehavior>`

### `widget/layout/stack.hpp`

> @concept C-09
> stack.hpp —— 堆叠容器

- `class StackComponent final : public ::termchart::widget::ComponentBase<StackComponent, ContainerBehavior>`

### `widget/layout/sticky.hpp`

> @concept C-09
> sticky.hpp —— 粘性容器

- `class StickyComponent final : public ::termchart::widget::ComponentBase<StickyComponent, ContainerBehavior>`

### `widget/layout/table_layout.hpp`

> @concept C-09
> table_layout.hpp —— 表格布局

- `class TableLayoutComponent final : public ::termchart::widget::ComponentBase<TableLayoutComponent, TableBehavior>`

### `widget/layout/wrap_flow.hpp`

> @concept C-09
> wrap_flow.hpp —— 流式换行

- `class WrapFlowComponent final : public ::termchart::widget::ComponentBase<WrapFlowComponent, ContainerBehavior>`

### `widget/log_view.hpp`

> log_view.hpp —— 无状态即时日志窗
>
> 最新一行贴底；scroll 表示从最新行往上滚的行数（0 = 显示末尾）。
> 调用方持有 lines 与 scroll，本组件只负责裁剪与绘制。

- `void log_view(canvas::Canvas& canvas, Rect rect, const std::vector<std::string>& lines, std::size_t scroll, const ThemePalette& theme) noexcept`

### `widget/markdown.hpp`

> markdown.hpp —— Markdown 渲染控件（薄封装，不新造解析器）
>
> 支持：ATX 标题（#..######）、无序列表（- / *）、引用（>）、围栏代码块（```），
> 以及 GitHub-Flavored 管道表格——表格走 dsl::parse_markdown_table 产出
> document::TableModel，本文件只做终端排版。其余行按原文输出。

- `enum class MarkdownLineKind : std::uint8_t`
- `struct MarkdownLine`
- `TERMCHART_API void markdown(canvas::Canvas& canvas, Rect rect, std::string_view source, const ThemePalette& theme, std::size_t scroll = 0) noexcept`

### `widget/nav/accordion.hpp`

> @concept C-01 C-11
> accordion.hpp —— 手风琴

- `class AccordionComponent final : public ::termchart::widget::ComponentBase<AccordionComponent, ContainerBehavior>`

### `widget/nav/back_forward.hpp`

> @concept C-01 C-11
> back_forward.hpp —— 前进后退

- `class BackForwardComponent final : public ::termchart::widget::ComponentBase<BackForwardComponent, ContainerBehavior>`

### `widget/nav/breadcrumb.hpp`

> @concept C-01 C-11
> breadcrumb.hpp —— 面包屑

- `class BreadcrumbComponent final : public ::termchart::widget::ComponentBase<BreadcrumbComponent, TreeBehavior>`

### `widget/nav/command_bar.hpp`

> @concept C-01 C-11
> command_bar.hpp —— 命令栏

- `class CommandBarComponent final : public ::termchart::widget::ComponentBase<CommandBarComponent, ContainerBehavior>`

### `widget/nav/filter_bar.hpp`

> @concept C-01 C-11
> filter_bar.hpp —— 筛选栏

- `class FilterBarComponent final : public ::termchart::widget::ComponentBase<FilterBarComponent, ContainerBehavior>`

### `widget/nav/find_bar.hpp`

> @concept C-01 C-11
> find_bar.hpp —— 查找栏

- `class FindBarComponent final : public ::termchart::widget::ComponentBase<FindBarComponent, TextEditBehavior>`

### `widget/nav/link.hpp`

> @concept C-01 C-11
> link.hpp —— 链接

- `class LinkComponent final : public ::termchart::widget::ComponentBase<LinkComponent, ContainerBehavior>`

### `widget/nav/menu.hpp`

> @concept C-01 C-11
> menu.hpp —— 菜单

- `class MenuComponent final : public ::termchart::widget::ComponentBase<MenuComponent, TreeBehavior>`

### `widget/nav/menu_bar.hpp`

> @concept C-01 C-11
> menu_bar.hpp —— 菜单栏

- `class MenuBarComponent final : public ::termchart::widget::ComponentBase<MenuBarComponent, TreeBehavior>`

### `widget/nav/nav_rail.hpp`

> @concept C-01 C-11
> nav_rail.hpp —— 导航轨

- `class NavRailComponent final : public ::termchart::widget::ComponentBase<NavRailComponent, ContainerBehavior>`

### `widget/nav/outline.hpp`

> @concept C-01 C-11
> outline.hpp —— 大纲

- `class OutlineComponent final : public ::termchart::widget::ComponentBase<OutlineComponent, TreeBehavior>`

### `widget/nav/pagination.hpp`

> @concept C-01 C-11
> pagination.hpp —— 分页

- `class PaginationComponent final : public ::termchart::widget::ComponentBase<PaginationComponent, ContainerBehavior>`

### `widget/nav/quick_open.hpp`

> @concept C-01 C-11
> quick_open.hpp —— 快速打开

- `class QuickOpenComponent final : public ::termchart::widget::ComponentBase<QuickOpenComponent, ContainerBehavior>`

### `widget/nav/sidebar.hpp`

> @concept C-01 C-11
> sidebar.hpp —— 侧边栏

- `class SidebarComponent final : public ::termchart::widget::ComponentBase<SidebarComponent, ContainerBehavior>`

### `widget/nav/status_bar.hpp`

> @concept C-01 C-11
> status_bar.hpp —— 状态栏

- `class StatusBarComponent final : public ::termchart::widget::ComponentBase<StatusBarComponent, ContainerBehavior>`

### `widget/nav/stepper.hpp`

> @concept C-01 C-11
> stepper.hpp —— 步进器

- `class StepperComponent final : public ::termchart::widget::ComponentBase<StepperComponent, DiscreteBehavior>`

### `widget/nav/tab_bar.hpp`

> @concept C-01 C-11
> tab_bar.hpp —— 标签栏

- `class TabBarComponent final : public ::termchart::widget::ComponentBase<TabBarComponent, DiscreteBehavior>`

### `widget/nav/tab_drag.hpp`

> @concept C-01 C-11
> tab_drag.hpp —— 标签拖拽

- `class TabDragComponent final : public ::termchart::widget::ComponentBase<TabDragComponent, DiscreteBehavior>`

### `widget/nav/tabs.hpp`

> @concept C-01 C-11
> tabs.hpp —— 标签页

- `class TabsComponent final : public ::termchart::widget::ComponentBase<TabsComponent, DiscreteBehavior>`

### `widget/nav/toolbar.hpp`

> @concept C-01 C-11
> toolbar.hpp —— 工具栏

- `class ToolbarComponent final : public ::termchart::widget::ComponentBase<ToolbarComponent, ContainerBehavior>`

### `widget/nav/tree_view.hpp`

> @concept C-01 C-11
> tree_view.hpp —— 树视图

- `class TreeViewComponent final : public ::termchart::widget::ComponentBase<TreeViewComponent, TreeBehavior>`

### `widget/nav/workspace_tabs.hpp`

> @concept C-01 C-11
> workspace_tabs.hpp —— 工作区标签

- `class WorkspaceTabsComponent final : public ::termchart::widget::ComponentBase<WorkspaceTabsComponent, DiscreteBehavior>`

### `widget/node_arena.hpp`

> @concept C-02 C-03 C-05
> node_arena.hpp —— 组件树所有权与生命周期（规格 1.19.2–1.19.9，header-only）
>
> 三条纪律一起才成立，缺任何一条都会有悬空：
> 1. **块不搬迁**：固定 64 槽 chunk，记录数组一次分配永不 realloc —— Widget*
> 在一次调用栈内地址稳定，既有指针 API 零改动；
> 2. **销毁延迟到帧末**：请求入队，flush_destroy() 统一执行 —— 事件回调里删自己
> 不会让回调返回后的兄弟遍历踩到已释放对象；
> 3. **跨帧只许 NodeHandle**：长期持有句柄，deref 失败返回 nullptr 而不是 UB。
>
> 单一所有权：owner / parent 都是句柄，没有 unique_ptr 的第二套所有权，也没有
> 引用计数。浮层 owner 指向 overlay root（而不是触发按钮），触发按钮回收不会陪葬。
>
> 线程边界：**UI 线程独占**，不承诺线程安全。后台任务只许持"数据 id + 版本号"，
> 回主线程后再解析；本类不提供锁，构造线程之外的调用属于契约违反。

- `struct NodeRecord`
- `class DestroyObserver`
- `class NodeArena`

### `widget/node_desc.hpp`

> @concept C-11 C-12
> node_desc.hpp —— 结构描述语言：14 元语 + 16 条编译期不变式（规格 1.22.5–1.22.9，header-only）
>
> 结构只用 constexpr NodeDesc 一种格式：没有 .tcc/.ui/JSON 描述树，没有 codegen。
> NodeDesc 是纯数据（无成员函数、无构造函数外的行为），类型形状本身就是分档依据。
> 指纹只看结构，样式与几何不进——结构不变就不必 relock golden / 重算样式匹配。

- `enum class NodeType : std::uint8_t`
- `enum class Align : std::uint8_t`
- `enum class Axis : std::uint8_t`
- `struct Insets`
- `struct SizeIntent`
- `struct A11yTraits`
- `struct NodeDesc`

### `widget/overlay/alert_dialog.hpp`

> @concept C-03 C-12
> alert_dialog.hpp —— 警告对话框

- `class AlertDialogComponent final : public ::termchart::widget::ComponentBase<AlertDialogComponent, ContainerBehavior>`

### `widget/overlay/anchor.hpp`

> @concept C-03 C-12
> anchor.hpp —— 锚点

- `class AnchorComponent final : public ::termchart::widget::ComponentBase<AnchorComponent, ContainerBehavior>`

### `widget/overlay/confirm.hpp`

> @concept C-03 C-12
> confirm.hpp —— 确认框

- `class ConfirmComponent final : public ::termchart::widget::ComponentBase<ConfirmComponent, ContainerBehavior>`

### `widget/overlay/context_menu.hpp`

> @concept C-03 C-12
> context_menu.hpp —— 上下文菜单

- `class ContextMenuComponent final : public ::termchart::widget::ComponentBase<ContextMenuComponent, TreeBehavior>`

### `widget/overlay/dialog.hpp`

> @concept C-03 C-12
> dialog.hpp —— 对话框

- `class DialogComponent final : public ::termchart::widget::ComponentBase<DialogComponent, ContainerBehavior>`

### `widget/overlay/drawer.hpp`

> @concept C-03 C-12
> drawer.hpp —— 抽屉

- `class DrawerComponent final : public ::termchart::widget::ComponentBase<DrawerComponent, ContainerBehavior>`

### `widget/overlay/dropdown.hpp`

> @concept C-03 C-12
> dropdown.hpp —— 下拉菜单

- `class DropdownComponent final : public ::termchart::widget::ComponentBase<DropdownComponent, ContainerBehavior>`

### `widget/overlay/floating_panel.hpp`

> @concept C-03 C-12
> floating_panel.hpp —— 浮动面板

- `class FloatingPanelComponent final : public ::termchart::widget::ComponentBase<FloatingPanelComponent, ContainerBehavior>`

### `widget/overlay/hover_card.hpp`

> @concept C-03 C-12
> hover_card.hpp —— 悬停卡片

- `class HoverCardComponent final : public ::termchart::widget::ComponentBase<HoverCardComponent, ContainerBehavior>`

### `widget/overlay/lightbox.hpp`

> @concept C-03 C-12
> lightbox.hpp —— 灯箱

- `class LightboxComponent final : public ::termchart::widget::ComponentBase<LightboxComponent, ContainerBehavior>`

### `widget/overlay/notification_center.hpp`

> @concept C-03 C-12
> notification_center.hpp —— 通知中心

- `class NotificationCenterComponent final : public ::termchart::widget::ComponentBase<NotificationCenterComponent, ContainerBehavior>`

### `widget/overlay/overlay_router.hpp`

> @concept C-03 C-12
> overlay_router.hpp —— 浮层路由

- `class OverlayRouterComponent final : public ::termchart::widget::ComponentBase<OverlayRouterComponent, ContainerBehavior>`

### `widget/overlay/popconfirm.hpp`

> @concept C-03 C-12
> popconfirm.hpp —— 气泡确认

- `class PopconfirmComponent final : public ::termchart::widget::ComponentBase<PopconfirmComponent, ContainerBehavior>`

### `widget/overlay/popover.hpp`

> @concept C-03 C-12
> popover.hpp —— 气泡卡片

- `class PopoverComponent final : public ::termchart::widget::ComponentBase<PopoverComponent, ContainerBehavior>`

### `widget/overlay/prompt.hpp`

> @concept C-03 C-12
> prompt.hpp —— 输入框弹窗

- `class PromptComponent final : public ::termchart::widget::ComponentBase<PromptComponent, ContainerBehavior>`

### `widget/overlay/sheet.hpp`

> @concept C-03 C-12
> sheet.hpp —— 底部抽屉

- `class SheetComponent final : public ::termchart::widget::ComponentBase<SheetComponent, ContainerBehavior>`

### `widget/overlay/snackbar_queue.hpp`

> @concept C-03 C-12
> snackbar_queue.hpp —— 提示队列

- `class SnackbarQueueComponent final : public ::termchart::widget::ComponentBase<SnackbarQueueComponent, ContainerBehavior>`

### `widget/overlay/submenu.hpp`

> @concept C-03 C-12
> submenu.hpp —— 子菜单

- `class SubmenuComponent final : public ::termchart::widget::ComponentBase<SubmenuComponent, TreeBehavior>`

### `widget/overlay/tooltip.hpp`

> @concept C-03 C-12
> tooltip.hpp —— 工具提示

- `class TooltipComponent final : public ::termchart::widget::ComponentBase<TooltipComponent, ContainerBehavior>`

### `widget/overlay/tooltip_group.hpp`

> @concept C-03 C-12
> tooltip_group.hpp —— 提示组

- `class TooltipGroupComponent final : public ::termchart::widget::ComponentBase<TooltipGroupComponent, ContainerBehavior>`

### `widget/overlay/tour.hpp`

> @concept C-03 C-12
> tour.hpp —— 引导

- `class TourComponent final : public ::termchart::widget::ComponentBase<TourComponent, ContainerBehavior>`

### `widget/panel.hpp`

> panel.hpp —— 带边框的容器（Container + Border）
>
> Panel 在 Container 之上加一层边框：content_rect() 给出减去边框厚度后的内容区，
> 子控件应布局在其中（典型做法是内部再放一个 VBox/HBox）。draw_border() 用
> 即时风格把边框描到 canvas（与 immediate_widget 一致）。Panel 不做子控件打包，
> layout() 仅把子控件整体铺进内容区——嵌套布局容器即可获得真实排版。

- `class Panel : public Container`

### `widget/progress_bar.hpp`

> progress_bar.hpp —— 无状态即时进度条
>
> 与 button/checkbox 同模型：value 由调用方持有并每帧传入，本组件不记忆。
> 退化几何只跳过绘制，不影响任何语义（本组件不返回意图）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `widget/reactive.hpp`

> reactive.hpp —— 响应式值：变更通知（订阅/发布）
>
> 线程约束（选型）：**单线程，不加锁**。理由：
> 1) widget 树与它的 Observable 归属同一 UI 线程，锁没有保护对象；
> 2) 加锁只会给"回调里再 set 同一个值"的重入路径以虚假的安全感——
> 通知顺序与重入语义应该由本文件写明的契约管住，而不是靠锁掩盖。
> 跨线程推送：调用方自行把新值排到 UI 线程再 set()。
>
> 契约：
> * 值未变（operator== 判等）不通知；通知顺序 = 订阅顺序；
> * 回调里再 set 同一 Observable 是**允许**的：重入请求被挂起，
> 等本轮通知走完后再补一次判定与通知（重入多次取最后一次的值）；
> * 通知遍历**快照**：回调中订阅/退订（含自毁）只影响下一次通知，
> 不会悬空、不会跳过本轮已在快照里的其他监听者。

- `class ListenerBook`
- `class Subscription`
- `class ListenerBook`

### `widget/role.hpp`

> role.hpp —— 兼容转发：Role / LabelSource / role_name 真身已迁至
> termchart/widget/contract.hpp（P0 §17.34.2 第 1 步）。既有 include 不动。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `widget/screen.hpp`

> screen.hpp —— 屏幕栈与模态（Textual Screen/ModalScreen 的 C++ 翻译）
>
> 翻译要点：Python 用 push_screen()/pop_screen() 隐式管理当前屏；C++ 没有全局
> App，显式持有 ScreenStack。栈内从底到顶依次绘制，模态屏阻断向下事件分发。
> 控件树复用 widget::Widget 的几何/旗标，事件类型复用 interaction::Event。

- `class Screen : public Container`
- `class ScreenStack`

### `widget/scroll.hpp`

> scroll.hpp —— 可滚动容器（带视口偏移，裁剪由调用方负责）
>
> ScrollArea 持有一个"内容坐标空间"，子控件按各自 bounds 留在内容空间里，
> layout() 把每个子控件按其坐标减去 offset 摆到视口（= bounds）坐标系。offset
> 会被夹在 [0, content - viewport] 内（内容小于视口则不滚）。真正的视口裁剪
> （只显示 bounds 覆盖的格）由调用方负责——例如借 Compositor 按偏移合成，或
> 在绘制前对 canvas 做范围判断。

- `class ScrollArea : public Container`

### `widget/select.hpp`

> @concept C-01 C-04 C-12
> select.hpp —— 无状态即时单选框（标签 + 折叠值 + 弹出列表）
>
> 刻意不新造弹出列表：折叠/展开、导航、提交全部复用 controls.hpp 的 dropdown，
> 本组件只负责"标签 + 列表区域"的几何拆分与意图透传。
> 与 dropdown 一样：不持有 open/active/selected，全部由调用方每帧传入。

- `struct SelectResult`

### `widget/sparkline.hpp`

> sparkline.hpp —— 无状态即时迷你折线
>
> 每列取该列样本的均值，映射到 8 级块字符 ▁▂▃▄▅▆▇█；不做插值、不持有状态。
> 数据为空或几何退化时只留空白，不报错。

- `void sparkline(canvas::Canvas& canvas, Rect rect, std::span<const double> values, const ThemePalette& theme) noexcept`

### `widget/state/atom.hpp`

> @concept C-02
> atom.hpp.hpp —— 原子状态
> 手工填实：保存单一值。

- `class Atom`

### `widget/state/computed.hpp`

> @concept C-02
> computed.hpp.hpp —— 计算状态
> 手工填实：按版本号缓存计算结果。

- `class Computed`

### `widget/state/devtools_hook.hpp`

> @concept C-02
> devtools_hook.hpp.hpp —— 状态开发工具钩子
> 手工填实：登记状态变更回调。

- `class DevtoolsHook`

### `widget/state/effect.hpp`

> @concept C-02
> effect.hpp.hpp —— 副作用标记
> 手工填实：记录副作用是否完成。

- `class Effect`

### `widget/state/reducer.hpp`

> @concept C-02
> reducer.hpp.hpp —— 归约器
> 手工填实：按动作更新状态文本。

- `class Reducer`

### `widget/state/selector.hpp`

> @concept C-02
> selector.hpp.hpp —— 选择器
> 手工填实：按前缀筛选键。

- `class Selector`

### `widget/state/state_store.hpp`

> @concept C-02
> state_store.hpp.hpp —— 状态存储
> 手工填实：按名字保存状态值。

- `class StateStore`

### `widget/state/subscription.hpp`

> @concept C-02
> subscription.hpp.hpp —— 订阅标记
> 手工填实：以 id 表示订阅。

- `class Subscription`

### `widget/state_slot.hpp`

> @concept C-02 C-07
> state_slot.hpp —— 状态所有权挂在槽上，组件只有一套逻辑（规格 1.20.2–1.20.8，header-only）
>
> 受控/非受控不是组件的两种模式，而是槽的一个字段：组件永远只调 propose/get，
> 不知道自己是哪一种。External 的"待确认提议"是公开可观察的（a11y/golden/导出），
> 不是偷偷藏的第二份真值。

- `enum class Authority : std::uint8_t`
- `enum class PropState : std::uint8_t`

### `widget/store.hpp`

> @concept C-02 C-07
> store.hpp —— 路径寻址的状态仓库与三级作用域（规格 1.21.0–1.21.5，header-only）
>
> store 只存"是什么"（值 / 真值 / 订阅 / 失效），不存"请求做什么"。
> 请求走 Intent，两者唯一联系是 StorePath。一个路径只有一个 owner（writer），
> 读者任意多——多写者必然要仲裁，仲裁必然有一方"以为写成功"。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `widget/style/scope.hpp`

> @concept C-06 C-09
> scope.hpp —— 词法作用域、闭包捕获、层叠与主题切换（规格 1.11.3 / 1.11.4 五个补丁 / 1.11.7，header-only）
>
> Scope 由树的位置决定，与调用顺序无关；portal 捕获 ThemeScope 句柄而非解析后的值，
> 所以切主题后浮层跟着变。generation 帧开始捕获一次，整帧所有 resolve 用同一个值。

- `enum class TokenField : std::uint8_t`
- `struct ThemeScope`
- `struct ResolvedTheme`
- `enum class AuditLevel : std::uint8_t`
- `class ThemeArena`
- `enum class CascadeLayer : std::uint8_t`
- `struct ContainerQuery`
- `enum class ThemeSwitchPath : std::uint8_t`

### `widget/style/token.hpp`

> @concept C-06
> token.hpp —— Palette / Metrics / ext 三张表与三档落点（规格 1.11.2 / 1.11.5 / 1.11.6，header-only）
>
> 名字编译期固定（字段名就是 token 名），值运行期绑定。Color 带 alpha：终端不能显示
> 半透明，但在库内合成出最终 RGB，所以 alpha 是直映，不是"忽略"。

- `struct Palette`
- `struct Metrics`
- `struct ExtValue`
- `class ExtMap`
- `enum class FallbackTier : std::uint8_t`
- `enum class Density : std::uint8_t`

### `widget/style_registry.hpp`

> @concept C-06
> style_registry.hpp —— 核心 token 注册表（规格 1.11.5 / S6.9 --verify-style，header-only）
>
> 核心表编译期固定、拼错即报错、可生成文档；扩展表 ext 运行期开放、查不到给默认值。
> 本表同时是 `check_widget_contract.py --verify-style` 的唯一真源：NodeDesc.cls
> 引用的样式锚点必须在这里登记，否则 dev 报错 / release 警告。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `widget/style_sheet.hpp`

> style_sheet.hpp —— 类名 → WidgetStyle 映射 + CSS 子集规则表（header-only，无全局状态）
>
> 旧接口（add_class/find/style_of/merge_into）保持精确类名匹配，既有调用方零改动。
> 新接口（add_rule/style_for）按选择器特异性 + 声明顺序层叠：高优先级整条覆盖
> 低优先级（粒度是 WidgetStyle 五态槽，逐字段合并留给未来的主题引擎）。
> 与 CSS 文本的桥接：dsl::CssSheet 由上层解析后把声明转成 WidgetStyle 再 add_rule。

- `struct StyleSelector`
- `struct StyleRule`
- `class StyleSheet`

### `widget/styles.hpp`

> styles.hpp —— 控件样式值类型 + 基于 ThemePalette 的样式构造（header-only）
>
> WidgetStyle 是一组按交互状态分槽的 Style（normal/hover/active/disabled/
> focused）。它与绘制解耦：即时组件（immediate_widget）或应用层把 WidgetStyle
> 按当前 ControlState 选一份 Style 后交给 canvas。全部 constexpr/inline，无全局
> 状态，可按值传递。

- `enum class WidgetState`
- `struct WidgetStyle`

### `widget/text/bidi_engine.hpp`

> @concept C-10 C-11
> bidi_engine.hpp —— 双向文本引擎

- `class BidiEngineComponent final : public ::termchart::widget::ComponentBase<BidiEngineComponent, ContainerBehavior>`

### `widget/text/clipboard_bridge.hpp`

> @concept C-10 C-11
> clipboard_bridge.hpp —— 剪贴板桥

- `class ClipboardBridgeComponent final : public ::termchart::widget::ComponentBase<ClipboardBridgeComponent, ContainerBehavior>`

### `widget/text/code_view.hpp`

> @concept C-10 C-11
> code_view.hpp —— 代码视图

- `class CodeViewComponent final : public ::termchart::widget::ComponentBase<CodeViewComponent, ContainerBehavior>`

### `widget/text/diff_view.hpp`

> @concept C-10 C-11
> diff_view.hpp —— 差异视图

- `class DiffViewComponent final : public ::termchart::widget::ComponentBase<DiffViewComponent, ContainerBehavior>`

### `widget/text/editor.hpp`

> @concept C-10 C-11
> editor.hpp —— 编辑器

- `class EditorComponent final : public ::termchart::widget::ComponentBase<EditorComponent, TextEditBehavior>`

### `widget/text/editor_bracket.hpp`

> @concept C-10 C-11
> editor_bracket.hpp —— 括号匹配

- `class EditorBracketComponent final : public ::termchart::widget::ComponentBase<EditorBracketComponent, TextEditBehavior>`

### `widget/text/editor_command.hpp`

> @concept C-10 C-11
> editor_command.hpp —— 编辑器命令

- `class EditorCommandComponent final : public ::termchart::widget::ComponentBase<EditorCommandComponent, TextEditBehavior>`

### `widget/text/editor_completion.hpp`

> @concept C-10 C-11
> editor_completion.hpp —— 补全

- `class EditorCompletionComponent final : public ::termchart::widget::ComponentBase<EditorCompletionComponent, TextEditBehavior>`

### `widget/text/editor_diagnostics.hpp`

> @concept C-10 C-11
> editor_diagnostics.hpp —— 诊断

- `class EditorDiagnosticsComponent final : public ::termchart::widget::ComponentBase<EditorDiagnosticsComponent, TextEditBehavior>`

### `widget/text/editor_find.hpp`

> @concept C-10 C-11
> editor_find.hpp —— 查找

- `class EditorFindComponent final : public ::termchart::widget::ComponentBase<EditorFindComponent, TextEditBehavior>`

### `widget/text/editor_fold.hpp`

> @concept C-10 C-11
> editor_fold.hpp —— 折叠

- `class EditorFoldComponent final : public ::termchart::widget::ComponentBase<EditorFoldComponent, TextEditBehavior>`

### `widget/text/editor_history.hpp`

> @concept C-10 C-11
> editor_history.hpp —— 历史

- `class EditorHistoryComponent final : public ::termchart::widget::ComponentBase<EditorHistoryComponent, TextEditBehavior>`

### `widget/text/editor_hover.hpp`

> @concept C-10 C-11
> editor_hover.hpp —— 悬停

- `class EditorHoverComponent final : public ::termchart::widget::ComponentBase<EditorHoverComponent, TextEditBehavior>`

### `widget/text/editor_indent.hpp`

> @concept C-10 C-11
> editor_indent.hpp —— 缩进

- `class EditorIndentComponent final : public ::termchart::widget::ComponentBase<EditorIndentComponent, TextEditBehavior>`

### `widget/text/editor_inline_hint.hpp`

> @concept C-10 C-11
> editor_inline_hint.hpp —— 行内提示

- `class EditorInlineHintComponent final : public ::termchart::widget::ComponentBase<EditorInlineHintComponent, TextEditBehavior>`

### `widget/text/editor_minimap.hpp`

> @concept C-10 C-11
> editor_minimap.hpp —— 缩略图

- `class EditorMinimapComponent final : public ::termchart::widget::ComponentBase<EditorMinimapComponent, TextEditBehavior>`

### `widget/text/editor_multi_cursor.hpp`

> @concept C-10 C-11
> editor_multi_cursor.hpp —— 多光标

- `class EditorMultiCursorComponent final : public ::termchart::widget::ComponentBase<EditorMultiCursorComponent, TextEditBehavior>`

### `widget/text/editor_replace.hpp`

> @concept C-10 C-11
> editor_replace.hpp —— 替换

- `class EditorReplaceComponent final : public ::termchart::widget::ComponentBase<EditorReplaceComponent, TextEditBehavior>`

### `widget/text/editor_selection.hpp`

> @concept C-10 C-11
> editor_selection.hpp —— 编辑器选区

- `class EditorSelectionComponent final : public ::termchart::widget::ComponentBase<EditorSelectionComponent, TextEditBehavior>`

### `widget/text/inline_code.hpp`

> @concept C-10 C-11
> inline_code.hpp —— 行内代码

- `class InlineCodeComponent final : public ::termchart::widget::ComponentBase<InlineCodeComponent, ContainerBehavior>`

### `widget/text/markdown_view.hpp`

> @concept C-10 C-11
> markdown_view.hpp —— Markdown 视图

- `class MarkdownViewComponent final : public ::termchart::widget::ComponentBase<MarkdownViewComponent, ContainerBehavior>`

### `widget/text/rich_text.hpp`

> @concept C-10 C-11
> rich_text.hpp —— 富文本

- `class RichTextComponent final : public ::termchart::widget::ComponentBase<RichTextComponent, ContainerBehavior>`

### `widget/text/search_bar.hpp`

> @concept C-10 C-11
> search_bar.hpp —— 搜索栏

- `class SearchBarComponent final : public ::termchart::widget::ComponentBase<SearchBarComponent, TextEditBehavior>`

### `widget/text/tab_stops.hpp`

> @concept C-10 C-11
> tab_stops.hpp —— 制表位

- `class TabStopsComponent final : public ::termchart::widget::ComponentBase<TabStopsComponent, DiscreteBehavior>`

### `widget/text/text_block.hpp`

> @concept C-10 C-11
> text_block.hpp —— 文本块

- `class TextBlockComponent final : public ::termchart::widget::ComponentBase<TextBlockComponent, ContainerBehavior>`

### `widget/text/text_layout_cache.hpp`

> @concept C-10 C-11
> text_layout_cache.hpp —— 文本布局缓存

- `class TextLayoutCacheComponent final : public ::termchart::widget::ComponentBase<TextLayoutCacheComponent, ContainerBehavior>`

### `widget/text/wrap_engine.hpp`

> @concept C-10 C-11
> wrap_engine.hpp —— 换行引擎

- `class WrapEngineComponent final : public ::termchart::widget::ComponentBase<WrapEngineComponent, ContainerBehavior>`

### `widget/text_area.hpp`

> text_area.hpp —— 无状态即时多行文本框
>
> 文本与光标由调用方持有，每帧传入；组件原地修改 lines 并返回新光标与意图。
> 单行编辑沿用 controls.hpp::textbox 的"意图不返回沿"契约，多行只增加换行与滚动。

- `struct TextAreaInput`
- `struct TextAreaResult`

### `widget/theme/color_scheme_derive.hpp`

> @concept C-06
> color_scheme_derive.hpp.hpp —— 配色派生
> 手工填实：按基色派生明暗两个变体。

- `class ColorSchemeDerive`

### `widget/theme/contrast_audit.hpp`

> @concept C-06
> contrast_audit.hpp.hpp —— 对比度审计
> 手工填实：计算两灰度级的对比度。

- `class ContrastAudit`

### `widget/theme/density.hpp`

> @concept C-06
> density.hpp.hpp —— 密度
> 手工填实：保存密度系数。

- `class Density`

### `widget/theme/density_map.hpp`

> @concept C-06
> density_map.hpp.hpp —— 密度映射
> 手工填实：按密度档位映射名称。

- `enum class DensityLevel : std::uint8_t`
- `class DensityMap`

### `widget/theme/elevation.hpp`

> @concept C-06
> elevation.hpp.hpp —— 阴影层级
> 手工填实：按序号生成阴影偏移。

- `class Elevation`

### `widget/theme/icon_set.hpp`

> @concept C-06
> icon_set.hpp.hpp —— 图标集
> 手工填实：按名字登记图标字符串。

- `class IconSet`

### `widget/theme/palette_bridge.hpp`

> @concept C-06
> palette_bridge.hpp.hpp —— 调色板桥
> 手工填实：把调色板索引映射为名称。

- `class PaletteBridge`

### `widget/theme/radius_scale.hpp`

> @concept C-06
> radius_scale.hpp.hpp —— 圆角标度
> 手工填实：按序号生成圆角半径。

- `class RadiusScale`

### `widget/theme/spacing_scale.hpp`

> @concept C-06
> spacing_scale.hpp.hpp —— 间距标度
> 手工填实：按序号生成间距序列。

- `class SpacingScale`

### `widget/theme/theme_compose.hpp`

> @concept C-06
> theme_compose.hpp.hpp —— 主题合成
> 手工填实：按层次合成两张主题表。

- `class ThemeCompose`

### `widget/theme/theme_loader.hpp`

> @concept C-06
> theme_loader.hpp.hpp —— 主题加载器
> 手工填实：把主题文本载入键值表。

- `class ThemeLoader`

### `widget/theme/theme_snapshot.hpp`

> @concept C-06
> theme_snapshot.hpp.hpp —— 主题快照
> 手工填实：保存主题键值表副本。

- `class ThemeSnapshot`

### `widget/theme/theme_variant.hpp`

> @concept C-06
> theme_variant.hpp.hpp —— 主题变体
> 手工填实：保存变体名与基主题名。

- `struct ThemeVariant`

### `widget/theme/token_inheritance.hpp`

> @concept C-06
> token_inheritance.hpp.hpp —— 令牌继承
> 手工填实：记录令牌是否继承父级。

- `class TokenInheritance`

### `widget/theme/token_resolver.hpp`

> @concept C-06
> token_resolver.hpp.hpp —— 令牌解析
> 手工填实：按名字解析令牌值。

- `class TokenResolver`

### `widget/theme/typography_scale.hpp`

> @concept C-06
> typography_scale.hpp.hpp —— 字体标度
> 手工填实：按序号生成字号。

- `class TypographyScale`

### `widget/theme.hpp`

> theme.hpp —— 主题聚合 + 按名取用（转发到 color/，既有 include 路径继续可用）
>
> Theme 与 theme_by_name() 已下沉到 **color/（L2）**：图表（chart=L12）也要按名取
> 主题，住在 widget/（L18）的话图表引用不到。这里只保留别名，既有写法一字不改。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `widget/theme_dark.hpp`

> theme_dark.hpp —— 深色主题（转发到 color/，既有 include 路径继续可用）
>
> 色板定义已下沉到 **color/（L2）**：它要同时驱动图表（chart=L12）与控件
> （widget=L18），留在 widget/ 里图表引用不到，"全局主题"就分裂成两套。
> 这里只保留别名，`termchart::widget::kDarkTheme` 的既有写法一字不改。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `widget/theme_light.hpp`

> theme_light.hpp —— 浅色主题（转发到 color/，既有 include 路径继续可用）
>
> 色板定义已下沉到 **color/（L2）**：它要同时驱动图表（chart=L12）与控件
> （widget=L18），留在 widget/ 里图表引用不到，"全局主题"就分裂成两套。
> 这里只保留别名，`termchart::widget::kLightTheme` 的既有写法一字不改。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `widget/theme_mono.hpp`

> theme_mono.hpp —— 单色主题（转发到 color/，既有 include 路径继续可用）
>
> 色板定义已下沉到 **color/（L2）**：它要同时驱动图表（chart=L12）与控件
> （widget=L18），留在 widget/ 里图表引用不到，"全局主题"就分裂成两套。
> 这里只保留别名，`termchart::widget::kMonoTheme` 的既有写法一字不改。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `widget/toast.hpp`

> toast.hpp —— 通知浮层（Textual notify/Toast 的 C++ 翻译）
>
> 无全局状态、无线程：notify() 只入队，tick(delta) 推进剩余时间，render() 贴底绘制。
> 生命周期由调用方从 app::Loop 的 tick 回调驱动，与终端主循环共用注入时钟。

- `enum class ToastSeverity : std::uint8_t`
- `struct Toast`
- `class ToastLayer`

### `widget/tree.hpp`

> tree.hpp —— 无状态即时树控件
>
> 节点是轻量值类型（label + children），折叠集合由调用方以路径字符串持有
> （"0/1/2" = 根的第 0 个孩子的第 1 个孩子的第 2 个孩子）。
> 与 chart/hierarchical::tree_view 的分工：那里做几何布局/命中，
> 这里只做终端文本缩进渲染，不重复实现布局算法。

- `struct TreeNode`
- `void tree(canvas::Canvas& canvas, Rect rect, const TreeNode& root, const std::unordered_set<std::string>& collapsed, const ThemePalette& theme) noexcept`

### `widget/vbox.hpp`

> vbox.hpp —— 垂直盒子布局（子控件自上而下堆叠，主轴 = y）

- `class VBox : public Container`

### `widget/virtual/height_index.hpp`

> @concept C-09
> height_index.hpp —— 大列表高度索引：分块和、估算、修正与锚定（规格 1.12.1–1.12.4，header-only）
>
> 50 万行以上不能逐行累加：按 1024 行分块存块内和，查询 O(log 行数 + 块数)。
> 未测量行用估算高度；测量后只改所在块的块和（O(1)），视口锚定不丢。

- `class HeightIndex`

### `widget/virtual/virtual_list.hpp`

> @concept C-09 C-01
> virtual_list.hpp —— 复用池、列虚拟化、滚动链与三个防呆（规格 1.12.5–1.12.10，header-only）

- `struct ReuseState`
- `class ReusePool`
- `enum class DataWindowCapability : std::uint8_t`
- `struct DataRequest`
- `class DataWindow`
- `struct ColumnSegments`
- `struct ScrollState`
- `enum class ListDirection : std::uint8_t`
- `struct VirtualView`
- `struct TreeRow`

### `widget/widget.hpp`

> @concept C-03 C-04 C-09 C-12
> widget.hpp —— widget 模块主头：保留式控件基类 + 主题色板值类型
>
> 模块定位（结构.md 二十二，层号 L18 见 TermchartModules.cmake）：
> * Widget 是控件树的最小基类：身份（id / node handle）+ 几何（**亚格** bounds）
> + 焦点（结构态 + 视觉态两组三态）+ 契约字段（tabindex / containment /
> overflow_visible / role）+ 可覆写的命中测试与三段式路径。
> 它**不定义事件系统**——事件路由归 interaction/，无状态组件见
> immediate_widget.hpp（即时模式），响应式值见 reactive.hpp。
> * ThemePalette 是值语义色板：定义在 **color/（L2）**，因为它要同时驱动
> 控件（widget=L18）与图表（chart=L12）——留在 widget/ 里 chart 引用不到
> （层号规则：只能 include 层号 ≤ 自己的文件），"全局主题"就分裂成两套。
> 这里保留 `termchart::widget::ThemePalette` 别名，既有写法一字不改。
>
> S0 的六项破坏性改动（一次做完，见 ROADMAP 修订记录）：
> 1. `focusable_` 默认 **false**——只有交互控件显式开；
> 2. `focused_`（bool）→ `FocusState` + `FocusVisual` 两组三态；
> 3. `bounds_`（格）→ `SubRect`（1/64 格定点），对外两个投影：
> `bounds_cells()`（整格包围盒，布局/命中显示用）与 `bounds_sub()`（亚格）；
> 4. 新增 `path_to()`——三段式事件路由的路径来源，仍由 widget 层生成；
> 5. 新增 `tabindex_` / `containment_` / `overflow_visible_` 三个契约字段；
> 6. `on_event` 保持虚 + 默认 `return false`，`on_bubble` 保持 `void`。

- `class Widget : public interaction::RouteNode`

## plugin（L19）

### `plugin/api_abi.hpp`

> @concept C-07
> api_abi.hpp.hpp —— ABI 版本
> 手工填实：保存 ABI 主版本与结构大小。

- `struct ApiAbi`

### `plugin/conformance.hpp`

> @concept C-07
> conformance.hpp.hpp —— 一致性检查
> 手工填实：按名字记录能力是否通过一致性检查。

- `class Conformance`

### `plugin/dependency.hpp`

> @concept C-07
> dependency.hpp.hpp —— 依赖声明
> 手工填实：记录插件名与版本约束。

- `struct Dependency`

### `plugin/descriptor.hpp`

> @concept C-07
> descriptor.hpp.hpp —— 插件描述符
> 手工填实：名字、版本与 ABI 信息的描述。

- `struct Descriptor`

### `plugin/discovery.hpp`

> @concept C-07
> discovery.hpp.hpp —— 插件发现
> 手工填实：按路径登记发现的插件描述。

- `class Discovery`

### `plugin/dynamic.hpp`

> dynamic.hpp —— 动态库加载（可选能力）
>
> 平台差异全部落在 src/plugin/dynamic.cpp（公开头里没有 #ifdef，与 term/ 的
> 平台隔离约定一致）。本模块是**可选能力**：静态插件与注册表路径不依赖它，
> 在禁用动态加载的环境下照常工作。
>
> 入口点约定：动态库导出
> extern "C" const termchart::plugin::Manifest* termchart_plugin_entry();
> 返回**静态存储期**的 Manifest（不得为 nullptr）；宿主据其 name/version
> 决定是否加载。Manifest 指向宿主不会修改的静态数据，因此指针语义安全。

- `class DynamicLibrary`

### `plugin/extension_point.hpp`

> @concept C-07
> extension_point.hpp.hpp —— 扩展点
> 手工填实：按扩展点名登记提供者。

- `class ExtensionPoint`

### `plugin/hot_reload.hpp`

> @concept C-07
> hot_reload.hpp.hpp —— 热重载
> 手工填实：记录模块文件的版本戳。

- `class HotReload`

### `plugin/lifecycle.hpp`

> @concept C-07
> lifecycle.hpp.hpp —— 插件生命周期
> 手工填实：记录插件状态机。

- `enum class PluginState : std::uint8_t`
- `class Lifecycle`

### `plugin/loader.hpp`

> loader.hpp —— 静态插件注册与加载
>
> 两种静态供给方式：
> 1. 直接向 PluginRegistry::instance().add(...) 登记描述符；
> 2. 用 add_static(bootstrap) 登记"引导函数"（往下游注册表做一次性注入、
> 一次性初始化），由 load_static_plugins() 统一执行。
>
> 引导函数只执行一次（执行后即移出队列，失败的也不重试）：重复调用
> load_static_plugins() 只会执行新登记的引导。
>
> 图表插件：register_chart_plugin() 把"一个 Chart 工厂"包装成插件——
> 加载时把工厂注入 chart::ChartRegistry，同时插件本身可按名字 create()。
> chart::Chart 的子类即可注册（examples/31"注册自定义图表"走这条路）。
> plugin(L19) → chart(L12) 的依赖由分层规则允许：插件的本质就是往
> L12–L18 的注册表里注入能力。

- `class ChartPlugin final : public Plugin`
- `TERMCHART_API bool register_chart_plugin(std::string_view name, std::string_view version, ChartFactory factory)`
- `TERMCHART_API bool add_static(BootstrapFn bootstrap)`
- `TERMCHART_API std::size_t load_static_plugins() noexcept`

### `plugin/loader_shared.hpp`

> @concept C-07
> loader_shared.hpp.hpp —— 共享库加载器
> 手工填实：按路径登记已加载的共享库句柄。

- `class LoaderShared`

### `plugin/loader_static.hpp`

> @concept C-07
> loader_static.hpp.hpp —— 静态加载器
> 手工填实：登记静态注册的插件名。

- `class LoaderStatic`

### `plugin/manifest.hpp`

> manifest.hpp —— 插件元数据
>
> 纯值类型：可拷贝、可比较。注册表快照（App 构造期冻结）就是一次深拷贝，
> 因此 Manifest 不持有任何句柄或引用。

- `struct Manifest`

### `plugin/permissions.hpp`

> @concept C-07
> permissions.hpp.hpp —— 插件权限
> 手工填实：按插件名记录权限位。

- `class Permissions`

### `plugin/plugin.hpp`

> plugin.hpp —— 插件基类与插件注册表（L19）
>
> 注册时序协议（与 chart / raster / scale / dsl 注册表同构，docs/design/registry.md
> 的统一模式；api/quick.hpp 顶部"注册时机另有协议"指的就是这一条）：
> * PluginRegistry::instance() 是 **function-local static**，规避静态初始化顺序问题；
> * 注册的唯一安全时机是 **App 构造之前**（单线程）：App 构造时对注册表做
> 浅拷贝快照并冻结，之后注册的插件对已构造的 App 不可见；
> * 注册的是**工厂而非实例**：create() 每次返回新实例，生命周期归调用方，
> 没有原型 clone、没有共享所有权；
> * 本注册表不跨线程：注册与创建都假定发生在宿主线程（跨线程数据走
> app/post.hpp，不经过注册表）。

- `class Plugin`
- `struct PluginDescriptor`
- `class PluginRegistry`

### `plugin/plugin_error.hpp`

> @concept C-07
> plugin_error.hpp.hpp —— 插件错误
> 手工填实：按插件名记录错误码。

- `enum class PluginError : std::uint8_t`
- `class PluginErrors`

### `plugin/plugin_registry.hpp`

> @concept C-07
> plugin_registry.hpp.hpp —— 插件注册表
> 手工填实：名字到描述符的注册表。

- `class PluginRegistry`

### `plugin/quarantine.hpp`

> @concept C-07
> quarantine.hpp.hpp —— 隔离区
> 手工填实：记录被拉黑的插件名及原因。

- `class Quarantine`

### `plugin/sandbox.hpp`

> @concept C-07
> sandbox.hpp.hpp —— 插件沙箱
> 手工填实：按插件名记录沙箱启用状态。

- `class Sandbox`

### `plugin/shaper_plugin.hpp`

> shaper_plugin.hpp —— 从动态库装载 L08 整形器插件（可选能力）
>
> 为什么放在 L19 而不是 L08：text_shaping(L8) 不能依赖 plugin(L19)，而"打开
> 动态库"是宿主侧行为，天然属于插件层。L08 只认 ITextShaper 抽象——静态链接的
> 插件同样走 ShaperRegistry::add，本文件只是给"编译成 .so 塞给注册表"补上
> 装载这一步（多层扩容结构文档 §2.3）。
>
> 生命周期是本文件唯一真正要小心的地方：整形器实例的**代码**在动态库里。
> 若只把裸指针塞进注册表、随后卸载库，下一次 shape() 就是跳到已卸载的地址。
> 因此装载时用 PinnedShaper 包一层：它持有 shared_ptr<DynamicLibrary>，析构
> 顺序保证"先销毁实例、再卸载库"（见 shaper_plugin.cpp）。
>
> ABI 约定：入口符号返回宿主与插件**同编译器/同运行库**构造的对象。跨 ABI
> （不同 STL 版本、不同异常模型）不承诺兼容——与 plugin/manifest 的约定一致。

- `struct ShaperPluginInfo`

### `plugin/signature.hpp`

> @concept C-07
> signature.hpp.hpp —— 签名校验
> 手工填实：记录插件签名是否有效。

- `class Signature`

### `plugin/telemetry.hpp`

> @concept C-07
> telemetry.hpp.hpp —— 插件遥测
> 手工填实：按插件名累计调用次数。

- `class Telemetry`

### `plugin/version.hpp`

> @concept C-07
> version.hpp.hpp —— 插件版本
> 手工填实：解析与比较三段版本号。

- `struct Version`
- `class VersionCompare`

## app（L20）

### `app/animation.hpp`

> animation.hpp —— 动画与缓动
>
> 口径（全模块统一，调用方不需要再猜）：
> * 输入 t 与输出都在 [0,1]；ease() 先把 t 钳位到 [0,1] 再过缓动曲线；
> 非有限 t（NaN/Inf）不可比较，一律视为界外 → 0；
> * 时间单位是**秒**（double），与 util/timer.hpp 一致；
> * 时钟可注入（AnimationClock）：单测与 headless 不依赖真实时间流逝，
> 真实时间只是缺省实现（steady_clock，单调，见 util/timer.hpp 的理由）。

- `class Animation`

### `app/app.hpp`

> app.hpp —— App：应用壳（构造时冻结注册表快照）
>
> 职责边界：App 是宿主与库之间的**编排骨架**，不画图、不碰终端、不依赖
> widget——GUI 栈会重写这层（docs/design/gui_stack 的分工），终端栈由
> ImmediateApp / HeadlessSession 补足。
>
> 快照语义（plugin/plugin.hpp 顶部注册时序协议的宿主侧落点）：
> * 构造时对 PluginRegistry 做一次浅拷贝快照并**冻结**；
> * 此后（包括 App 存活期内）的注册对**本实例**不可见；
> * create_plugin 只查自己的快照，不回查全局注册表——宿主看到的插件
> 集合在构造那一刻就确定了，不会因为别的代码注册新插件而漂移。

- `class App`

### `app/command/action.hpp`

> @concept C-07
> action.hpp.hpp —— 动作
> 手工填实：名字到回调的动作记录。

- `class Action`

### `app/command/alias.hpp`

> @concept C-07
> alias.hpp.hpp —— 命令别名
> 手工填实：把别名映射到规范命令名。

- `class Alias`

### `app/command/args_schema.hpp`

> @concept C-07
> args_schema.hpp.hpp —— 参数模式
> 手工填实：声明命令参数是否必填。

- `struct ArgSchema`
- `class ArgsSchema`

### `app/command/command_spec.hpp`

> @concept C-07
> command.hpp.hpp —— 命令记录
> 手工填实：名字到回调的命令表。

- `class Command`

### `app/command/completion.hpp`

> @concept C-07
> completion.hpp.hpp —— 命令补全
> 手工填实：按前缀列出候选命令。

- `class Completion`

### `app/command/guard.hpp`

> @concept C-07
> guard.hpp.hpp —— 命令守卫
> 手工填实：按条件决定是否允许执行命令。

- `class Guard`

### `app/command/history.hpp`

> @concept C-07
> history.hpp.hpp —— 命令历史
> 手工填实：保存最近执行的命令。

- `class History`

### `app/command/macro.hpp`

> @concept C-07
> macro.hpp.hpp —— 命令宏
> 手工填实：把宏名展开为命令序列。

- `class Macro`

### `app/command/palette.hpp`

> @concept C-03
> palette.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：palette 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class PaletteComponent final : public ::termchart::core::ComponentIdentity<PaletteComponent>, public ::termchart::core::NodeHandleHolder<PaletteComponent>`

### `app/command/registry.hpp`

> @concept C-07
> registry.hpp —— 命令注册、作用域与撤销栈（S12.2，header-only）

- `struct Command`
- `class Registry`

### `app/command/scope.hpp`

> @concept C-07
> scope.hpp.hpp —— 命令作用域
> 手工填实：按作用域隔离命令表。

- `class Scope`

### `app/command/script_runner.hpp`

> @concept C-07
> script_runner.hpp.hpp —— 脚本运行器
> 手工填实：按行执行脚本命令。

- `class ScriptRunner`

### `app/command/serialization.hpp`

> @concept C-07
> serialization.hpp.hpp —— 命令序列化
> 手工填实：把命令与参数拼成文本。

- `class Serialization`

### `app/command/undo_stack.hpp`

> @concept C-07
> undo_stack.hpp.hpp —— 撤销栈
> 手工填实：保存可撤销命令的快照文本。

- `class UndoStack`

### `app/command/which_key.hpp`

> @concept C-03
> which_key.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：which_key 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class WhichKeyComponent final : public ::termchart::core::ComponentIdentity<WhichKeyComponent>, public ::termchart::core::NodeHandleHolder<WhichKeyComponent>`

### `app/config/cli_parser.hpp`

> @concept C-02
> cli_parser.hpp —— 命令行参数解析器
> 手工填实：把 argv 解析为选项表与位置参数，不依赖 UI 节点。

- `struct ParsedArgs`
- `class CliParser`

### `app/config/config_diff.hpp`

> @concept C-02
> config_diff.hpp —— 配置差异比较
> 手工填实：逐键比较两个配置表，产出增/删/改三类变更。

- `struct ConfigChange`
- `class ConfigDiff`

### `app/config/config_loader.hpp`

> @concept C-02
> config_loader.hpp —— 配置文本加载器
> 手工填实：把 key=value 文本载入配置表，跳过注释与空行。

- `struct LoadResult`
- `class ConfigLoader`

### `app/config/config_merge.hpp`

> @concept C-02
> config_merge.hpp —— 配置合并器
> 手工填实：按 overlay 优先合并两张配置表。

- `class ConfigMerge`

### `app/config/config_migration.hpp`

> @concept C-02
> config_migration.hpp —— 配置版本迁移
> 手工填实：按版本序列把旧配置升级到新版本。

- `struct MigrationStep`
- `class ConfigMigration`

### `app/config/config_schema.hpp`

> @concept C-02
> config_schema.hpp —— 配置字段模式
> 手工填实：声明一个配置字段的类型与是否必填。

- `enum class FieldType : std::uint8_t`
- `struct FieldSchema`
- `class ConfigSchema`

### `app/config/config_scope.hpp`

> @concept C-02
> config_scope.hpp —— 配置作用域栈
> 手工填实：按词法作用域读写配置，内层遮蔽外层。

- `class ConfigScope`

### `app/config/config_validate.hpp`

> @concept C-02
> config_validate.hpp —— 配置校验器
> 手工填实：按模式检查配置表，产出缺失与类型错误。

- `struct ValidationError`
- `class ConfigValidate`

### `app/config/config_watch.hpp`

> @concept C-02
> config_watch.hpp —— 配置变更监听
> 手工填实：登记基线快照并检测变化的键。

- `class ConfigWatch`

### `app/config/env_overlay.hpp`

> @concept C-02
> env_overlay.hpp —— 环境变量覆盖层
> 手工填实：把环境变量按前缀映射为配置键并覆盖。

- `class EnvOverlay`

### `app/config/feature_flag.hpp`

> @concept C-02
> feature_flag.hpp —— 特性开关
> 手工填实：登记并查询布尔特性开关。

- `class FeatureFlag`

### `app/config/profile.hpp`

> @concept C-02
> profile.hpp —— 配置档
> 手工填实：保存命名的配置快照并可切换。

- `class Profile`

### `app/config/secrets.hpp`

> @concept C-02
> secrets.hpp —— 密钥脱敏
> 手工填实：登记敏感键并把其值替换为掩码。

- `class Secrets`

### `app/config/usage_gen.hpp`

> @concept C-02
> usage_gen.hpp —— 用法文本生成器
> 手工填实：把选项说明表拼成对齐的用法文本。

- `struct OptionHelp`
- `class UsageGen`

### `app/config.hpp`

> config.hpp —— 全局配置（键值对，线程安全）
>
> global() 是 function-local static（与其他注册表同一套契约）；独立实例
> 用于测试与多实例场景。
>
> 类型口径：值是 variant，**读什么类型得什么类型**——跨类型读取回退默认值，
> 不做隐式转换（字符串 "1" 不会当 bool 用）。配置错误应当显式暴露，
> 而不是被静默宽容掉。

- `class Config`
- `TERMCHART_API void set_config(std::string_view key, ConfigValue value)`

### `app/diag/assertion.hpp`

> @concept C-12
> assertion.hpp.hpp —— 断言记录
> 手工填实：记录断言结果与位置。

- `struct AssertionRecord`
- `class Assertion`

### `app/diag/benchmark_harness.hpp`

> @concept C-12
> benchmark_harness.hpp.hpp —— 基准测试骨架
> 手工填实：记录多次运行的耗时样本。

- `class BenchmarkHarness`

### `app/diag/bug_report.hpp`

> @concept C-12
> bug_report.hpp.hpp —— 错误报告
> 手工填实：汇总标题、描述与附加上下文。

- `class BugReport`

### `app/diag/diag_log.hpp`

> @concept C-12
> log.hpp.hpp —— 日志环形缓冲
> 手工填实：固定容量环形缓冲，写满覆盖最旧。

- `class Log`

### `app/diag/diag_metrics.hpp`

> @concept C-12
> metrics.hpp.hpp —— 指标计数
> 手工填实：按名字累计整数指标。

- `class Metrics`

### `app/diag/dump_writer.hpp`

> @concept C-12
> dump_writer.hpp.hpp —— 转储写入器
> 手工填实：把键值表拼成可落盘的转储文本。

- `class DumpWriter`

### `app/diag/event_log.hpp`

> @concept C-12
> event_log.hpp.hpp —— 事件日志
> 手工填实：记录带序号的事件。

- `class EventLog`

### `app/diag/frame_timeline.hpp`

> @concept C-12
> frame_timeline.hpp.hpp —— 帧时间线
> 手工填实：记录每帧耗时。

- `class FrameTimeline`

### `app/diag/health_check.hpp`

> @concept C-12
> health_check.hpp.hpp —— 健康检查
> 手工填实：汇总多项健康状态。

- `class HealthCheck`

### `app/diag/heap_track.hpp`

> @concept C-12
> heap_track.hpp.hpp —— 堆分配跟踪
> 手工填实：记录分配与释放次数。

- `class HeapTrack`

### `app/diag/inspector.hpp`

> @concept C-12
> inspector.hpp.hpp —— 状态检查器
> 手工填实：按名字登记可检查的状态快照。

- `class Inspector`

### `app/diag/layout_stats.hpp`

> @concept C-12
> layout_stats.hpp.hpp —— 布局统计
> 手工填实：统计测量与排列次数。

- `class LayoutStats`

### `app/diag/log_sink.hpp`

> @concept C-12
> log_sink.hpp.hpp —— 日志接收器
> 手工填实：把日志行转发到回调。

- `class LogSink`

### `app/diag/memory_snapshot.hpp`

> @concept C-12
> memory_snapshot.hpp.hpp —— 内存快照
> 手工填实：记录某时刻的堆栈用量。

- `struct MemorySnapshot`

### `app/diag/profiler_hook.hpp`

> @concept C-12
> profiler_hook.hpp.hpp —— 性能分析钩子
> 手工填实：登记进入/退出回调供采样。

- `class ProfilerHook`

### `app/diag/render_stats.hpp`

> @concept C-12
> render_stats.hpp.hpp —— 渲染统计
> 手工填实：统计绘制的原语数。

- `class RenderStats`

### `app/diag/replay.hpp`

> @concept C-12
> replay.hpp.hpp —— 回放记录
> 手工填实：记录用于回放的输入序列。

- `class Replay`

### `app/diag/stack_trace.hpp`

> @concept C-12
> stack_trace.hpp.hpp —— 栈帧记录
> 手工填实：保存符号化前的栈帧地址。

- `class StackTrace`

### `app/diag/symbol_resolve.hpp`

> @concept C-12
> symbol_resolve.hpp.hpp —— 符号解析缓存
> 手工填实：把地址缓存为符号名。

- `class SymbolResolve`

### `app/diag/trace.hpp`

> @concept C-12
> trace.hpp.hpp —— 事件轨迹
> 手工填实：记录带时间戳的事件名。

- `struct TraceEvent`
- `class Trace`

### `app/doc/autosave.hpp`

> @concept C-11
> autosave.hpp.hpp —— 自动保存状态
> 手工填实：记录脏标记与上次保存时刻。

- `class Autosave`

### `app/doc/backend_embedded.hpp`

> @concept C-11
> backend_embedded.hpp.hpp —— 嵌入后端
> 手工填实：把文档内容嵌入内存配置。

- `class BackendEmbedded`

### `app/doc/backend_file.hpp`

> @concept C-11
> backend_file.hpp.hpp —— 文件后端
> 手工填实：把路径映射为可用状态。

- `class BackendFile`

### `app/doc/backend_remote.hpp`

> @concept C-11
> backend_remote.hpp.hpp —— 远端后端
> 手工填实：保存远端地址与连接标记。

- `class BackendRemote`

### `app/doc/close_guard.hpp`

> @concept C-11
> close_guard.hpp.hpp —— 关闭守卫
> 手工填实：按脏标记决定是否允许关闭。

- `class CloseGuard`

### `app/doc/conflict_resolve.hpp`

> @concept C-11
> conflict_resolve.hpp.hpp —— 冲突解决策略
> 手工填实：按策略选择本地或远端版本。

- `enum class ConflictPolicy : std::uint8_t`
- `class ConflictResolve`

### `app/doc/dirty_tracker.hpp`

> @concept C-11
> dirty_tracker.hpp.hpp —— 脏标记跟踪
> 手工填实：按文档 id 跟踪未保存状态。

- `class DirtyTracker`

### `app/doc/document.hpp`

> @concept C-11
> document.hpp.hpp —— 文档对象
> 手工填实：持有 id 与有序段落列表的文档模型。

- `class Document`

### `app/doc/document_store.hpp`

> @concept C-11
> document_store.hpp.hpp —— 文档存储
> 手工填实：按 id 登记与检索文档。

- `class DocumentStore`

### `app/doc/document_type.hpp`

> @concept C-11
> document_type.hpp.hpp —— 文档类型
> 手工填实：按扩展名推断文档类型。

- `enum class DocType : std::uint8_t`
- `class DocumentType`

### `app/doc/document_view.hpp`

> @concept C-11
> document_view.hpp.hpp —— 文档视图
> 手工填实：把文档 id 与滚动状态绑定成一个视图。

- `struct DocumentView`

### `app/doc/encoding_detect.hpp`

> @concept C-11
> encoding_detect.hpp.hpp —— 编码检测
> 手工填实：识别 UTF-8 BOM 与 ASCII。

- `enum class Encoding : std::uint8_t`
- `class EncodingDetect`

### `app/doc/export_pipeline.hpp`

> @concept C-11
> export_pipeline.hpp.hpp —— 导出管线
> 手工填实：把文档段落按分隔符导出。

- `class ExportPipeline`

### `app/doc/external_change.hpp`

> @concept C-11
> external_change.hpp.hpp —— 外部变更记录
> 手工填实：记录外部编辑的路径与检测时刻。

- `struct ExternalChange`
- `class ExternalChangeLog`

### `app/doc/file_watch.hpp`

> @concept C-11
> file_watch.hpp.hpp —— 文件监视
> 手工填实：记录被监视路径及其版本戳。

- `class FileWatch`

### `app/doc/format_detect.hpp`

> @concept C-11
> format_detect.hpp.hpp —— 格式检测
> 手工填实：按文件头几个字节推断文本格式。

- `class FormatDetect`

### `app/doc/import_pipeline.hpp`

> @concept C-11
> import_pipeline.hpp.hpp —— 导入管线
> 手工填实：按分隔符把文本拆成段落。

- `class ImportPipeline`

### `app/doc/layout_state.hpp`

> @concept C-11
> layout_state.hpp.hpp —— 布局状态
> 手工填实：保存文档的滚动位置与光标段落索引。

- `struct LayoutState`

### `app/doc/migration.hpp`

> @concept C-11
> migration.hpp.hpp —— 文档迁移
> 手工填实：把旧版本文档文本升级到新版本。

- `class Migration`

### `app/doc/newline_detect.hpp`

> @concept C-11
> newline_detect.hpp.hpp —— 换行检测
> 手工填实：识别文本使用的换行符。

- `enum class Newline : std::uint8_t`
- `class NewlineDetect`

### `app/doc/persist.hpp`

> @concept C-11
> persist.hpp.hpp —— 文档持久化
> 手工填实：把文档段落序列化为可写文本。

- `class Persist`

### `app/doc/recents.hpp`

> @concept C-11
> recents.hpp.hpp —— 最近文件列表
> 手工填实：保存最近打开的文档路径，容量受限。

- `class Recents`

### `app/doc/reopen_closed.hpp`

> @concept C-11
> reopen_closed.hpp.hpp —— 重开记录
> 手工填实：保存最近关闭的文档 id 供重开。

- `class ReopenClosed`

### `app/doc/save_pipeline.hpp`

> @concept C-11
> save_pipeline.hpp.hpp —— 保存管线
> 手工填实：按顺序执行保存步骤并汇总结果。

- `class SavePipeline`

### `app/doc/snapshot_history.hpp`

> @concept C-11
> snapshot_history.hpp.hpp —— 快照历史
> 手工填实：按版本保存文档文本快照。

- `class SnapshotHistory`

### `app/doc/split_view.hpp`

> @concept C-11
> split_view.hpp.hpp —— 分屏视图
> 手工填实：保存左右两个视图的分割比例。

- `struct SplitView`

### `app/doc/workspace.hpp`

> @concept C-11
> workspace.hpp.hpp —— 工作区
> 手工填实：按名字登记文档 id 集合。

- `class Workspace`

### `app/extension/registry.hpp`

> @concept C-11
> extension_registry.hpp —— CustomNodeSpec 单入口 + 禁 SIOF（S14.3–S14.8，header-only）

- `enum class ExtensionTier : std::uint8_t`
- `struct CustomNodeSpec`
- `class ExtensionRegistry`

### `app/frame_scheduler.hpp`

> @concept C-07
> frame_scheduler.hpp —— 帧调度：三态、五类唤醒、单槽覆盖与退化阶梯（规格 1.25.1–1.25.10，header-only）

- `enum class FrameState : std::uint8_t`
- `enum class WakeSource : std::uint8_t`
- `enum class EventKind : std::uint8_t`
- `enum class QualityLevel : std::uint8_t`
- `struct MergedEvents`
- `struct PendingFrame`
- `class DegradationLadder`
- `struct FrameSpan`
- `class FrameTrace`
- `class ResizeDebouncer`

### `app/headless.hpp`

> headless.hpp —— 无终端模式
>
> 提供"渲染到 CellBuffer 而**不碰 stdout、不触碰 term/**"的入口封装：
> Canvas（格粒度绘制）→ CellBuffer → render::Renderer → 字节串
>
> 与实时路径（Terminal → Renderer → stdout）共享同一个 Renderer，因此在
> CI / headless / 单元测试里得到的字节流与真终端一致；差异只剩"谁来写
> stdout"——这里谁都不写，字节串直接交给调用方（golden、断言、存文件）。

- `class HeadlessSession`

### `app/i18n/catalog.hpp`

> @concept C-12
> catalog.hpp.hpp —— 翻译目录
> 手工填实：按 msgid 保存译文。

- `class Catalog`

### `app/i18n/collation.hpp`

> @concept C-12
> collation.hpp.hpp —— 排序规则
> 手工填实：按区域比较字符串。

- `class Collation`

### `app/i18n/fallback_chain.hpp`

> @concept C-12
> fallback_chain.hpp.hpp —— 语言回退链
> 手工填实：按优先级生成语言回退序列。

- `class FallbackChain`

### `app/i18n/i18n_format.hpp`

> @concept C-12
> format.hpp.hpp —— 消息格式化
> 手工填实：把 {0} 占位符替换为参数。

- `class MessageFormat`

### `app/i18n/i18n_lint.hpp`

> @concept C-12
> i18n_lint.hpp.hpp —— 国际化检查
> 手工填实：检查模板占位符编号是否连续。

- `class I18nLint`

### `app/i18n/locale.hpp`

> @concept C-12
> locale.hpp.hpp —— 区域设置
> 手工填实：保存语言与地区字符串。

- `struct Locale`

### `app/i18n/message_extract.hpp`

> @concept C-12
> message_extract.hpp.hpp —— 消息抽取
> 手工填实：按模式从文本抽取 msgid。

- `class MessageExtract`

### `app/i18n/plural_rules.hpp`

> @concept C-12
> plural_rules.hpp.hpp —— 复数规则
> 手工填实：按数量选择单数或复数形式。

- `class PluralRules`

### `app/i18n/pseudo.hpp`

> @concept C-12
> pseudo.hpp.hpp —— 伪本地化
> 手工填实：把消息包裹标记以测试国际化通路。

- `class Pseudo`

### `app/i18n/relative_time.hpp`

> @concept C-12
> relative_time.hpp.hpp —— 相对时间
> 手工填实：把秒差格式化为相对时间文本。

- `class RelativeTime`

### `app/i18n/rtl.hpp`

> @concept C-12
> rtl.hpp.hpp —— RTL 方向判定
> 手工填实：按语言码判断是否为从右到左。

- `class Rtl`

### `app/i18n/translator.hpp`

> @concept C-12
> translator.hpp.hpp —— 翻译器
> 手工填实：按区域与目录翻译消息。

- `class Translator`

### `app/immediate_app.hpp`

> immediate_app.hpp —— 即时模式主循环
>
> Dear ImGui 式"每帧重放"：**所有状态都在 frame 回调的捕获里**，本类不沉淀
> 任何图表状态，只负责两件事——节奏（时钟、帧数上限、delta，复用 Loop 的
> 语义）与渲染管线接入（经 HeadlessSession，全程不碰 stdout；换到真终端时
> 只需把渲染段换成实时 Renderer，frame 回调原样保留）。
>
> 每帧的顺序固定：清画布 → frame 回调作画 → 增量渲染进 frames_。
> 清画布是即时模式的定义：画面完全由本帧的回调决定，前一帧不残留。

- `class ImmediateApp`

### `app/loop.hpp`

> loop.hpp —— 主事件循环
>
> 节奏由**注入时钟**驱动（缺省 steady_clock 秒，同 util/timer.hpp 的理由）：
> 每帧先读时钟算 delta（首帧 delta = 0），再依次调用 tick 回调。
>
> delta 会被钳制到 max_delta（掉帧保护）：一次 10 秒的卡顿不应该让动画
> 直接跳到终点。上限缺省 0.1 秒，可用 set_max_delta 调整（非有限或 <=0
> 的值被忽略——"不限速"不是合法配置，那等于关掉保护）。
>
> tick 回调里可以安全调用 stop() 与 remove_tick()：每帧在回调列表的副本上
> 迭代，增删不影响当前帧。帧数极小（每秒几十），副本开销可忽略。

- `class Loop`

### `app/post.hpp`

> post.hpp —— 跨线程数据投递
>
> 模型：生产线程 post()，消费线程（通常是主循环）take()/drain()。
> 一把互斥锁护一个队列——这不是 lock-free 队列：投递频率是"用户事件"级
> （键盘、网络回调、其他线程的刷新请求），正确性与可读性优先，吞吐不是目标。
>
> 两个原语各管一种形态：
> * PostQueue  —— 闭包队列：每个消息自带"怎么处理"，适合事件投递；
> * Mailbox<T> —— 类型化单值信箱：最新值语义（后写覆盖未消费旧值），
> 适合"最新状态"型数据（鼠标位置、当前尺寸）。模板部分只能住在头文件。

- `class PostQueue`

### `app/runtime/actor.hpp`

> @concept C-07
> actor.hpp —— Actor 消息处理器
> 手工填实：持有邮箱与处理函数，逐个处理消息。

- `class Actor`

### `app/runtime/backpressure.hpp`

> @concept C-07
> backpressure.hpp —— 背压水位计
> 手工填实：按高/低水位在生产者与消费者间施加背压。

- `class Backpressure`

### `app/runtime/cancellation.hpp`

> @concept C-07
> cancellation.hpp —— 取消令牌
> 手工填实：协作式取消：一端请求，多端查询。

- `class Cancellation`

### `app/runtime/crash_guard.hpp`

> @concept C-07
> crash_guard.hpp —— 崩溃防护
> 手工填实：记录未捕获异常信息供退出前落盘。

- `class CrashGuard`

### `app/runtime/frame_budget.hpp`

> @concept C-07
> frame_budget.hpp —— 帧预算
> 手工填实：跟踪一帧内已用时间与剩余预算。

- `class FrameBudget`

### `app/runtime/hot_restart.hpp`

> @concept C-07
> hot_restart.hpp —— 热重启状态
> 手工填实：记录重启次数与待恢复标记。

- `class HotRestart`

### `app/runtime/idle_task.hpp`

> @concept C-07
> idle_task.hpp —— 空闲任务
> 手工填实：按优先级排队只在空闲期执行的任务。

- `struct IdleTask`
- `class IdleScheduler`

### `app/runtime/job_queue.hpp`

> @concept C-07
> job_queue.hpp —— 作业队列
> 手工填实：FIFO 作业队列，支持批量取走。

- `class JobQueue`

### `app/runtime/lifecycle.hpp`

> @concept C-07
> lifecycle.hpp —— App 生命周期状态机与五类钩子（S12.1，header-only）
>
> 注册的安全时机只有 App 构造前（构造时冻结浅拷贝快照）；运行期注册一律红。

- `enum class AppPhase : std::uint8_t`
- `enum class HookPoint : std::uint8_t`
- `class Lifecycle`

### `app/runtime/lifecycle_hooks.hpp`

> @concept C-07
> lifecycle_hooks.hpp —— 生命周期钩子
> 手工填实：按阶段登记并触发回调。

- `enum class Phase : std::uint8_t`
- `class LifecycleHooks`

### `app/runtime/mailbox.hpp`

> @concept C-07
> mailbox.hpp —— 邮箱
> 手工填实：单消费者邮箱，投递与取走分离。

- `class Mailbox`

### `app/runtime/plugin_host.hpp`

> @concept C-07
> plugin_host.hpp —— 插件宿主
> 手工填实：登记插件描述符并按名字查询。

- `class PluginHost`

### `app/runtime/priority_queue.hpp`

> @concept C-07
> priority_queue.hpp —— 优先队列
> 手工填实：按整数优先级排序的任务队列。

- `struct PriorityItem`
- `class PriorityQueue`

### `app/runtime/promise.hpp`

> @concept C-07
> promise.hpp —— Promise 状态
> 手工填实：记录异步计算的状态与结果。

- `enum class AsyncState : std::uint8_t`
- `class Promise`

### `app/runtime/resource_pool.hpp`

> @concept C-07
> resource_pool.hpp —— 资源池
> 手工填实：按可用集合借出与归还资源。

- `class ResourcePool`

### `app/runtime/scheduler.hpp`

> @concept C-07
> scheduler.hpp —— 定时器调度器
> 手工填实：按到期时间排序的定时任务。

- `struct TimerTask`
- `class Scheduler`

### `app/runtime/signal_bridge.hpp`

> @concept C-07
> signal_bridge.hpp —— 信号桥
> 手工填实：把外部信号名映射为处理回调。

- `class SignalBridge`

### `app/runtime/timer_wheel.hpp`

> @concept C-07
> timer_wheel.hpp —— 时间轮
> 手工填实：按槽位分桶管理超时任务。

- `class TimerWheel`

### `app/runtime/watchdog.hpp`

> @concept C-07
> watchdog.hpp —— 看门狗
> 手工填实：记录喂狗时刻并检测超时。

- `class Watchdog`

### `app/security/audit_log.hpp`

> @concept C-08
> audit_log.hpp.hpp —— 审计日志
> 手工填实：记录安全相关动作。

- `struct AuditEntry`
- `class AuditLog`

### `app/security/path_guard.hpp`

> @concept C-08
> path_guard.hpp.hpp —— 路径守卫
> 手工填实：检查路径是否在允许前缀内。

- `class PathGuard`

### `app/security/permission_prompt.hpp`

> @concept C-08
> permission_prompt.hpp.hpp —— 权限询问
> 手工填实：记录权限询问的结果。

- `enum class Permission : std::uint8_t`
- `class PermissionPrompt`

### `app/security/sandbox_policy.hpp`

> @concept C-08
> sandbox_policy.hpp.hpp —— 沙箱策略
> 手工填实：按能力名记录允许/拒绝。

- `class SandboxPolicy`

### `app/security/secret_redaction.hpp`

> @concept C-08
> secret_redaction.hpp.hpp —— 密钥脱敏
> 手工填实：按前缀识别并遮蔽密钥。

- `class SecretRedaction`

### `app/security/trust_store.hpp`

> @concept C-08
> trust_store.hpp.hpp —— 信任存储
> 手工填实：登记受信任的实体。

- `class TrustStore`

### `app/session/crash_session.hpp`

> @concept C-11
> crash_session.hpp.hpp —— 崩溃会话
> 手工填实：记录异常退出前的会话标记。

- `class CrashSession`

### `app/session/multi_session.hpp`

> @concept C-11
> multi_session.hpp.hpp —— 多会话管理
> 手工填实：管理多个会话 id。

- `class MultiSession`

### `app/session/session_catalog.hpp`

> @concept C-11
> session_catalog.hpp.hpp —— 会话目录
> 手工填实：列出所有会话 id。

- `class SessionCatalog`

### `app/session/session_restore.hpp`

> @concept C-11
> session_restore.hpp.hpp —— 会话恢复
> 手工填实：记录最近会话 id。

- `class SessionRestore`

### `app/session/session_store.hpp`

> @concept C-11
> session_store.hpp.hpp —— 会话存储
> 手工填实：按 id 保存会话数据。

- `class SessionStore`

### `app/session/session_sync.hpp`

> @concept C-11
> session_sync.hpp.hpp —— 会话同步
> 手工填实：按版本号同步会话状态。

- `class SessionSync`

### `app/telemetry/anonymize.hpp`

> @concept C-12
> anonymize.hpp.hpp —— 匿名化
> 手工填实：把 id 映射为匿名编号。

- `class Anonymize`

### `app/telemetry/batch.hpp`

> @concept C-12
> batch.hpp.hpp —— 遥测批处理
> 手工填实：攒够一批后交给回调。

- `class Batch`

### `app/telemetry/endpoint.hpp`

> @concept C-12
> endpoint.hpp.hpp —— 遥测端点
> 手工填实：保存上传地址与可用性。

- `class Endpoint`

### `app/telemetry/opt_in.hpp`

> @concept C-12
> opt_in.hpp.hpp —— 遥测同意
> 手工填实：记录用户是否同意遥测。

- `class OptIn`

### `app/test/assertion_helpers.hpp`

> @concept C-12
> assertion_helpers.hpp.hpp —— 断言辅助
> 手工填实：提供相等断言并计数。

- `class AssertionHelpers`

### `app/test/coverage_hooks.hpp`

> @concept C-12
> coverage_hooks.hpp.hpp —— 覆盖率钩子
> 手工填实：记录已执行的代码块 id。

- `class CoverageHooks`

### `app/test/fake_clock.hpp`

> @concept C-12
> fake_clock.hpp.hpp —— 假时钟
> 手工填实：可控时钟供测试注入时间。

- `class FakeClock`

### `app/test/fixture.hpp`

> @concept C-12
> fixture.hpp.hpp —— 测试夹具
> 手工填实：按名字保存测试前置数据。

- `class Fixture`

### `app/test/fuzz_driver.hpp`

> @concept C-12
> fuzz_driver.hpp.hpp —— 模糊测试驱动
> 手工填实：按种子产生伪随机输入。

- `class FuzzDriver`

### `app/test/fuzzy_compare.hpp`

> @concept C-12
> fuzzy_compare.hpp.hpp —— 模糊比较
> 手工填实：按容差比较两个浮点数。

- `class FuzzyCompare`

### `app/test/golden_manager.hpp`

> @concept C-12
> golden_manager.hpp.hpp —— 基准管理器
> 手工填实：核对实际文本与基准文本。

- `class GoldenManager`

### `app/test/input_script.hpp`

> @concept C-12
> input_script.hpp.hpp —— 输入脚本
> 手工填实：按序播放预录输入。

- `class InputScript`

### `app/test/matrix_runner.hpp`

> @concept C-12
> matrix_runner.hpp.hpp —— 矩阵运行器
> 手工填实：按参数组合运行测试函数。

- `class MatrixRunner`

### `app/test/record_replay.hpp`

> @concept C-12
> record_replay.hpp.hpp —— 录制回放
> 手工填实：录制输入并原样回放。

- `class RecordReplay`

### `app/test/region_diff.hpp`

> @concept C-12
> region_diff.hpp.hpp —— 区域差异
> 手工填实：逐格比较两个文本区域。

- `class RegionDiff`

### `app/test/scenario.hpp`

> @concept C-12
> scenario.hpp.hpp —— 测试场景
> 手工填实：按步骤名序列描述场景。

- `class Scenario`

### `app/test/snapshot.hpp`

> @concept C-12
> snapshot.hpp.hpp —— 快照
> 手工填实：保存命名快照文本。

- `class Snapshot`

### `app/test_pilot.hpp`

> test_pilot.hpp —— UI 测试驾驶舱（Textual run_test()/Pilot 的 C++ 翻译）
>
> 不碰真实终端：按键/事件排进 PostQueue，由 inject Loop 时钟的帧推进器
> 逐帧消费；await_idle() 在队列连续两帧为空时返回，避免 sleep 式不确定等待。

- `class Pilot`

### `app/window/floating_window.hpp`

> @concept C-03
> floating_window.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：floating_window 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class FloatingWindowComponent final : public ::termchart::core::ComponentIdentity<FloatingWindowComponent>, public ::termchart::core::NodeHandleHolder<FloatingWindowComponent>`

### `app/window/focus_router.hpp`

> @concept C-03
> focus_router.hpp.hpp —— 焦点路由
> 手工填实：按窗口 id 记录焦点归属。

- `class FocusRouter`

### `app/window/fullscreen.hpp`

> @concept C-03
> fullscreen.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：fullscreen 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class FullscreenComponent final : public ::termchart::core::ComponentIdentity<FullscreenComponent>, public ::termchart::core::NodeHandleHolder<FullscreenComponent>`

### `app/window/layout_persist_hook.hpp`

> @concept C-03
> layout_persist_hook.hpp.hpp —— 布局持久化钩子
> 手工填实：登记保存布局的回调。

- `class LayoutPersistHook`

### `app/window/layout_preset.hpp`

> @concept C-03
> layout_preset.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：layout_preset 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class LayoutPresetComponent final : public ::termchart::core::ComponentIdentity<LayoutPresetComponent>, public ::termchart::core::NodeHandleHolder<LayoutPresetComponent>`

### `app/window/overlay_stack.hpp`

> @concept C-03
> overlay_stack.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：overlay_stack 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class OverlayStackComponent final : public ::termchart::core::ComponentIdentity<OverlayStackComponent>, public ::termchart::core::NodeHandleHolder<OverlayStackComponent>`

### `app/window/pane.hpp`

> @concept C-03
> pane.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：pane 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class PaneComponent final : public ::termchart::core::ComponentIdentity<PaneComponent>, public ::termchart::core::NodeHandleHolder<PaneComponent>`

### `app/window/pane_drag.hpp`

> @concept C-03
> pane_drag.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：pane_drag 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class PaneDragComponent final : public ::termchart::core::ComponentIdentity<PaneDragComponent>, public ::termchart::core::NodeHandleHolder<PaneDragComponent>`

### `app/window/pane_resize.hpp`

> @concept C-03
> pane_resize.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：pane_resize 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class PaneResizeComponent final : public ::termchart::core::ComponentIdentity<PaneResizeComponent>, public ::termchart::core::NodeHandleHolder<PaneResizeComponent>`

### `app/window/splitter_tree.hpp`

> @concept C-03
> splitter_tree.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：splitter_tree 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class SplitterTreeComponent final : public ::termchart::core::ComponentIdentity<SplitterTreeComponent>, public ::termchart::core::NodeHandleHolder<SplitterTreeComponent>`

### `app/window/tab_group.hpp`

> @concept C-03
> tab_group.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：tab_group 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TabGroupComponent final : public ::termchart::core::ComponentIdentity<TabGroupComponent>, public ::termchart::core::NodeHandleHolder<TabGroupComponent>`

### `app/window/title_bar.hpp`

> @concept C-03
> title_bar.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：title_bar 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class TitleBarComponent final : public ::termchart::core::ComponentIdentity<TitleBarComponent>, public ::termchart::core::NodeHandleHolder<TitleBarComponent>`

### `app/window/window.hpp`

> @concept C-03
> window.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：window 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class WindowComponent final : public ::termchart::core::ComponentIdentity<WindowComponent>, public ::termchart::core::NodeHandleHolder<WindowComponent>`

### `app/window/window_manager.hpp`

> @concept C-03
> window_manager.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：window_manager 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class WindowManagerComponent final : public ::termchart::core::ComponentIdentity<WindowManagerComponent>, public ::termchart::core::NodeHandleHolder<WindowManagerComponent>`

### `app/window/window_state.hpp`

> @concept C-03
> window_state.hpp.hpp —— 窗口状态
> 手工填实：记录窗口尺寸与位置。

- `struct WindowState`

### `app/window/zoom_level.hpp`

> @concept C-03
> zoom_level.hpp —— 低层组件（手工填实，不依赖 widget 层）
> 手工填实：zoom_level 端口/基建组件，持句柄与语义契约，零 widget 依赖。

- `class ZoomLevelComponent final : public ::termchart::core::ComponentIdentity<ZoomLevelComponent>, public ::termchart::core::NodeHandleHolder<ZoomLevelComponent>`

### `app/worker.hpp`

> worker.hpp —— 后台任务 + UI 线程回投（Textual @work 的 C++ 翻译）
>
> widget::Observable 明写"单线程不加锁"，因此后台线程绝不直接 set 状态：
> 任务跑完后把状态变更排进 PostQueue，由 UI 主循环 drain() 时执行。
> Observable 以 shared_ptr 持有，任务 lambda 捕获的是共享指针，Worker 先析构
> 也不会让回投闭包悬空。

- `class Worker`

## api（L21）

### `api/autoviz_plot.hpp`

> api/autoviz_plot.hpp —— AutoViz 一行出图薄壳（L21）
>
> 定位（对应"新手默认路径零配置"）：给一个文件路径，引擎自动清洗、探测、
> 选图、写到 stdout。本函数是**薄壳**——不猜列、不猜图种、不写业务判断；
> 选图是 autoviz 引擎（L21）的事，出图是 print_chart 的事。
>
> 边界（与 autoviz 引擎同口径，显式列出避免"以为支持"）：
> * 仅表头（0 数据行）→ InvalidArgument：没有数据不是可视化问题；
> * **不自动识别 Unix 时间戳数字串**：1700000000 与 18 亿访问量/ID 无法
> 区分，强行识别会把数值列画成时序线。要时序图显式传 opts.time_column；
> * 格式嗅探只分两家的：首个非空白字符是 '{' 走 JSONL，其余走 CSV；
> * 画布用 print_chart 默认 80×24（不探测终端——CI/无 tty 也要可复现）；
> * 列名口径存疑（`DatasetFeatures::suspects`，如 amount 列里装的是支付方式）
> → 经 util::write_log(Warn) 提示（默认 stderr），**只提示不参与选图**；
> * AutoViz 是**探索性分析**工具：生产环境请显式指定图表类型与列映射
> （见 docs/guide/autoviz.md）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `api/chart.hpp`

> chart.hpp —— 一行出图（chart 侧的 api 门面）
>
> 为什么要有它：examples/03 的"标准姿势"有五步（建 Canvas → 建 Chart → 喂 Series
> → chart.draw({canvas}) → Renderer::render_full → 写 stdout），其中四步是纯样板，
> 且**每一步都能写错**（忘了 render_full 会拿到空帧、忘了 flush 会丢半屏）。
> `render_chart` 把它们收成一次调用：你只负责数据与图表类型。
>
> 与 `quick::render`（CellBuffer → 字节）的分工：quick 面向"我已经有一块 buffer"，
> 这里面向"我只有一个图表"。
>
> 尺寸规则是**刻板**的（见 cpp 里的实现注释）：不自动探测终端。理由——
> 自动探测会让同一段代码在 CI/headless 与真终端里产出不同尺寸，测试和文档都没法
> 复现；要自适应请显式传 `opts.width(height_of_terminal)`（另见 docs/development.md 坑 11：
> 画布大于可视区会折行 + 滚动，图像错位）。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `api/export_image.hpp`

> export_image.hpp —— 位图导出高层入口（chart → 文件）
>
> 这是「把一张图存成文件」的统一门面：编码（termchart::media::image::encode）+ 写盘（api::write_to）
> 两步合一。chart / 应用层只调这一个函数即可，不必关心各编码器细节。所有格式经同一
> ImageFormat 枚举选择，避免散落一堆 save_png / save_jpeg 游离函数。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `api/opts.hpp`

> opts.hpp —— ApiOptions 链式配置
>
> 面向"一行出图"的入口：所有可选参数都在这一处，且**每个都有默认值**，
> 于是 api::hello() 之类的调用可以完全零配置。
> 语义：未设置的项（std::optional 为空）表示"由库自行决定"。
>
> 命名与全库一致：`XxxOptions`（MetroOptions / SankeyOptions / …）。

- `class ApiOptions`

### `api/print.hpp`

> print.hpp —— stdout 输出封装
>
> 为什么单独一个文件：输出是**唯一会触碰进程全局状态的动作**。
> 把它收在一处，headless / CI / 测试就能整体替换（或直接不调用）。
> 约定：不做 locale 相关转换；写的是渲染管线产出的原始字节。
> Renderer 产出的行尾是 CRLF；Windows 文本模式会把 '\n' 再翻成 CRLF，重定向时
> 变成 CR CR LF（编辑器里表现为整行空格 + 整行空行）。write_stdout/write_stderr
> 在 Windows 上会把流切到二进制模式后再写；不要用 std::cout 直接输出渲染字节。

- `TERMCHART_API Status write_to(std::FILE* stream, std::string_view bytes) noexcept`
- `TERMCHART_API Status write_stdout(std::string_view bytes) noexcept`
- `TERMCHART_API Status write_stderr(std::string_view bytes) noexcept`
- `TERMCHART_API Status flush(std::FILE* stream) noexcept`
- `TERMCHART_API Status flush_stdout() noexcept`
- `TERMCHART_API std::string escape_for_debug(std::string_view bytes)`

### `api/print_image.hpp`

> print_image.hpp —— 把位图输出到终端的统一出口
>
> 协议层（sixel / kitty / iterm2 / halfblock）本身只负责"编码"，不知道往哪写。
> 这里是唯一的出口：自动探测终端能力 → 挑最保真的协议 → 编码 → 落流。
> 上层（示例、GUI 缩略、截图命令）不用再自己 detect + 逐个 encode 后判断空串。
>
> 与 image 导出（png/webp/mp4）的分工：那些是"存成文件"，这里是"画到终端上"。

- `struct ImageDisplayOptions`

### `api/quick.hpp`

> quick.hpp —— 总入口
>
> 两件事：
> 1. init_core()：进程内一次性初始化（**std::call_once 守卫**，可重复调用）。
> 初始化内容是"全局副作用"的最后容身处：日志级别、默认能力快照。
> 注意：**注册表不在这里** —— 注册时机另有协议（见 docs/design/registry.md）。
> 2. 一行出图的便捷接口：给定文本与样式，走完整的
> CellBuffer → Renderer → stdout 链路。

- `TERMCHART_API void init_core() noexcept`
- `struct PlotOpts`

## autoviz（L21）

### `autoviz/autoviz.hpp`

> autoviz/autoviz.hpp —— AutoViz 伞形头（L21）
>
> "脏数据 → 选对图"的一站式入口。用法（新手路径，零配置）：
>
> #include "termchart/autoviz/autoviz.hpp"
> const auto result = termchart::autoviz::auto_visualize_jsonl(text);
> if (auto chart = result->build_chosen()) {
> termchart::api::print_chart(*chart);   // 渲染交给 api 薄壳
> }
>
> 分层：本模块只回答"画什么、为什么"（探测/路由/否决/打分），不回答"怎么写到
> 终端"——那是 api（L21 同级，刻意不互相依赖）与 gui 的事。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `autoviz/candidate.hpp`

> autoviz/candidate.hpp —— 候选图：规格 + 惰性建图闭包 + 打分槽位（L21）

- `struct ChartCandidate`

### `autoviz/domain.hpp`

> autoviz/domain.hpp —— 稳健 Y 轴域：分位数裁剪（L21）
>
> 问题：一列里混进一个 1e21（脏数据/单位错/哨兵值），[min, max] 域会把其余
> 全部数据压成贴地的一条平线——图还在画，信息量归零。商业 BI 的标准做法是
> **分位数裁剪**：轴域不取极值，取"篱"内的范围，篱外的点钳到边缘并明确标注。
>
> 为什么不用 P1/P99：这两个分位数对**小样本**毫无意义（11 个值时 P99 就是
> max，裁不掉任何东西；本仓库真实脏订单 CSV 只有 6 个有效值）。改用 Tukey
> 篱 Q1/Q3 ± k·IQR（箱线图的须），5 个点就能判、对单个极端值稳健。
>
> 但"判得出离群"不等于"该裁轴"：样本太少（< kOutlierMinSamples）或越界占比
> 过高（> kOutlierMaxClipRatio）时裁剪会把少数点强行拉满整根轴，读者会以为
> 波动剧烈。两道保护闸见下，命中时退回原始域，但**告警照发**——脏值该被看见。
>
> 为什么不在 data::profile_columns 里算：那里是"整表单遍画像"的公共底座，
> 目标是判定"这列像什么"，替所有调用方（含根本不画图的）付排序开销不合适。
> 分位数只在**真要定轴**的地方算一次，且只对已聚合的少量值算。

- `enum class ClipDecision`
- `struct RobustDomain`

### `autoviz/engine.hpp`

> autoviz/engine.hpp —— AutoViz 入口（规格书四阶段编排，L21）
>
> 流程：detect_features（阶段二）→ route（阶段三）→ semantic_check（阶段四
> 硬约束）→ analytic_score（海选）→ raster_confirm Top-N（决赛）→ 终排序。
> 单遍 O(N) 只发生在探测与管道聚合；渲染打分只对 Top-N 付一次画布成本。

- `struct AutoVizResult`

### `autoviz/features.hpp`

> autoviz/features.hpp —— 数据集特征探测（规格书阶段二在 autoviz 侧落地，L21）
>
> 在 data::ColumnProfile（列级画像）之上做**角色分配**：哪列是时间、哪两列
> 是经纬度、哪列是可分组的分类、哪列是自由文本、哪些列该丢。探测本身极克制：
> 复用 data 层的单遍画像 + 熔断，本文件只做归组，不再遍历数据。

- `struct GeoPair`
- `struct ColumnSuspect`
- `struct ValueOutlier`
- `struct DatasetFeatures`

### `autoviz/options.hpp`

> autoviz/options.hpp —— AutoViz 入口选项与管道枚举（L21）
>
> 定位：autoviz 是"脏数据 → 选对图"的编排层（规格书四阶段 + 一校验）。
> 本文件只放选项与枚举，不含逻辑；画像口径复用 data 层（L4），不重造。

- `enum class PipelineKind : std::uint8_t`
- `struct AutoVizOptions`

### `autoviz/router.hpp`

> autoviz/router.hpp —— 六条管道路由（规格书阶段三，L21）
>
> 输入 DataFrame + DatasetFeatures，输出候选图列表（每个候选带惰性建图闭包与
> 打分元数据，不建图、不评分）。候选按管道优先级排列：Time > Geo > Event >
> CategoryNumeric > Numeric > Text > Preview；评分与截断在 engine。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `autoviz/score.hpp`

> autoviz/score.hpp —— 候选打分（规格书阶段四，L21）
>
> 两段式（对"全量沙盒光栅化"的刻意修正）：
> 1. analytic_score：纯元数据解析式打分——海选全部候选，零渲染成本；
> 2. raster_confirm：只对通过校验的 Top-N 做**画布级**光栅化复核
> （建图 → Canvas → CellBuffer 统计墨迹/行使用率），O(N×画布) 只付一次。
> 覆盖率/遮挡率只当"决赛裁判"：糊满全屏的饼图覆盖率最高但最难看，所以
> 它不参与海选，只在复核里把"空"和"糊"两种失败形态挡掉。

- `struct RasterStats`

### `autoviz/semantic.hpp`

> autoviz/semantic.hpp —— 一票否决层（规格书阶段四的硬约束，L21）
>
> 在沙盒打分**之前**执行：不合格的候选直接出局，根本不值得光栅化。
> 每条否决都返回**结构化理由**（规则码: 人话）——静默丢弃候选是排障噩梦，
> 也与全库 fail-loud 文化一致。

- （无命名空间级声明，或为纯宏 / 伞形头）

### `autoviz/time_parse.hpp`

> autoviz/time_parse.hpp —— 时间形状 → epoch 秒（L21）
>
> 与 data::split_timestamp_shape 的分工（**唯一真源在 data 层，此处不重复
> 实现格式族**）：那里管"像不像时间"（列画像的类型判定，只认形状不验历法），
> 这里管"能不能算"（历法校验 + epoch 换算）。支持族见 data/column_profile.hpp
> 的 split_timestamp_shape 文档，要点：
> ✅ YYYY[-/./年]M[-/./月]D[ T日][H[:时]M[:分]S[.fff]]][Z|±HH[:MM]]
> ✅ 月/日/时/分/秒 1-2 位（真实导出常不补零）；
> ✅ 2 月 30 号、2026/13/40 这类**形状合法但历法非法 → 拒绝**（nullopt）；
> ⛔ Unix 时间戳数字串（1740787200）刻意不认——与普通大整数不可区分，
> 要时序图请显式 opts.time_column 或先用 data 层转好。

- （无命名空间级声明，或为纯宏 / 伞形头）

## gui（L22）

### `gui/cells.hpp`

> cells.hpp —— 字符网格（CellBuffer）→ 位图：把"终端里看到的画面"直接存成 PNG
>
> 为什么补这条通路：库里原本只有两条位图出口——
> * termchart::media::image::encode_png(Bitmap)：位图编码；
> * gui::SceneRenderer：Scene IR → 位图（矢量语义 + 5×7 点阵字形）。
> 但**终端画面本身**（canvas::Canvas::to_buffer() 的字符网格 + 每格样式）没有位图出口：
> 想把终端里真实看到的样子存成 PNG，只能靠外部工具去解析 ANSI 字节流——那是旁路，
> 引擎不参与，画质与终端实际渲染脱节（颜色被降级、盲文/半块被当普通字形处理）。
>
> 本文件补上正路：CellBuffer → Bitmap，字形语义与终端一致——
> * 盲文 U+2800–U+28FF：按 Unicode Braille Patterns 的 2×4 点阵**直接画点**
> （盲文在终端里本就是点阵语义，不是字形）；
> * 方块元素 U+2580–U+259F：按字符语义画矩形/与背景混色（半块热力图靠它表达数值，
> 上半=前景色、下半=背景色）；
> * 其余码点：gui::draw_text（内置 5×7 点阵 + 系统 TTF，CJK 走 TTF）。
>
> 用途：README 配图、文档插图、把终端里好看的样子存成图片分享。

- `class CellBuffer`
- `struct CellBitmapOptions`

### `gui/font.hpp`

> font.hpp —— GUI 文本的唯一出口（对调用方透明的混合字体后端）
>
> 渲染后端分工（接口不变，底层实现见 font.cpp）：
> * 全部码点（含 ASCII 0x20..0x7E）：优先用系统 TTF 光栅化——按平台候选
> 清单加载一族字体（拉丁在前、CJK 在后），每个码点取首个含其轮廓的字体，
> 矢量 4×4 超采样 → 清晰且带字距，不再用内置 5×7 点阵硬撑；
> * 内置 5×7 点阵 + 虚线占位框：TTF 整体不可用（无系统字体 / 解析失败 /
> 某码点无轮廓）时的 fail-safe 兜底——不抛异常、不崩溃、不留白。
> 系统字体发现：优先用运行时 set_font_file() 指定的字体文件；其次环境变量
> TERMCHART_GUI_FONT；否则按平台候选清单（Windows 的 Segoe UI/Arial/Consolas…
> 与雅黑/黑体；Linux 的 DejaVu/Liberation 与 Noto CJK/WQY；macOS 的
> Helvetica/PingFang…）逐个解析。
> 等宽语义不变：列数由 util 的显示宽度决定（CJK 占 2 列），每格 advance
> 恒等于 cell_w；字体只决定格内像素，不参与排版步进（无 shaping/hinting，
> 不存在字距把布局挤歪的问题）。
>
> 字形是 5×7 列位点阵（数据与位序约定见 font.cpp 的 kFont5x7），渲染时映射进
> cell_w×cell_h 的整数格：字形画在前 5/6 格宽、前 7/8 格高（末列/末行留作
> 字距），保证 advance == cell_w 整数对齐。TTF 也没有覆盖到的码点画"虚线
> 占位框"而不是留白——中文标签掉成空白比掉成虚框更难排查，可见且可度量是底线。

- `struct TextMetrics`
- `class TERMCHART_API FontBackend`
- `TERMCHART_API void set_font_file(std::string path)`
- `TERMCHART_API void clear_font_file() noexcept`

### `gui/hover_chart.hpp`

> hover_chart.hpp —— GUI 悬停层：命中 → 把浮层翻译成 Scene 图元
>
> 定位：GUI 平行栈的交互呈现。核心设计是"**悬停不改渲染器，只改 Scene**"——
> gui::SceneRenderer 根本不知道交互存在，它只是又消费了一份 Scene。
>
> 复用面（都是既有件，不是新写的状态机）：
> * chart::HitRegion         —— 图表渲染时登记的命中形状 + 不透明 payload，
> 是 chart → interaction 的唯一契约；
> * interaction::topmost_hit —— 纯几何判定（最后登记者在上），禁图表名；
> * scene::SceneBuilder      —— 浮层就是普通的 RectOp / TextOp 图元。
>
> 与终端侧 interaction::Tooltip 的关系：**刻意不共用实现**。终端 tooltip 是
> cell 补丁语义（记住被改写的格、clear() 后逐格还原），因为它画在字符画布上、
> 覆盖即破坏；GUI 每帧重建整份 Scene，浮层只是"这一帧多塞几个图元"，既不需要
> patch/restore，也不该把"字符格"这个概念带进像素域。二者共享的只有上游的
> HitRegion / topmost_hit，以及"贴边要翻方向"这条直觉。
>
> 坐标系：HitRegion 与浮层坐标都在 **Scene 坐标系**里，与底图同一坐标系。
> 调用方负责把窗口/鼠标像素换算成 Scene 坐标；autofit=false 时二者恒等。

- `class HoverLayer`

### `gui/scene_renderer.hpp`

> scene_renderer.hpp —— Scene → Bitmap（GUI 平行栈的第一块落地）
>
> 定位（docs/design/gui_stack.md）：GUI 与终端是平行栈，共享到 `scene`（L4）
> 为止。本文件是 GUI 侧的 `render/scene_renderer`——消费与终端/SVG **同一份**
> Scene 指令集、**同一份** StatefulVisitor 时序；区别只在"往哪画"：
> 终端往字符格画，这里往 termchart::media::image::Bitmap 画。
>
> 渲染质量决策（为什么这样画）：
> * 几何（线/弧/矩形）走 **S×S 超采样 + 盒式降采样**得到抗锯齿——实现小、
> 质量对得起"生产级"，且不需要解析覆盖率这类容易写错的数学；
> * 文本**不参与超采样**：gui/font 是位图点阵字体，超采样只会把它糊掉，
> 所以文本在下采样后按最终分辨率直绘，且**永远在几何之上**
> （图表标签/图例压在网格线上是生产惯例）；
> * 线宽语义与 SVG 同构：StrokeOp.width 是 Scene 单位，随 autofit 缩放。
>
> 不做的事（边界）：不解析 ImageOp 的像素（Scene 不持有位图，画占位棋盘格）；
> 不做渐变/裁剪/图层（Scene 刻意不是完备 IR，见 scene/command.hpp）。

- `struct RenderOptions`
- `class SceneRenderer final : private scene::StatefulVisitor`

