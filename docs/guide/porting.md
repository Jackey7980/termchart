# 移植与集成指南

这份指南回答「把 termchart 搬到一个新平台 / 新语言 / 新宿主」要动哪里。  
如果只是想在现有工程里加一张图，直接看 [quickstart_30s.md](quickstart_30s.md) 与
[installation.md](../installation.md)。

## 场景一：新操作系统 / 交叉编译

原则：**公开头里零 `#ifdef`**。平台差异全部收在 `src/term/`（终端层）与各模块的 `src/` 实现里；
`include/termchart/term/terminal.hpp` 只声明状态机，不写平台分支。

平台相关职责集中在 `src/term/platform_internal.hpp` 这组内部签名：尺寸查询、原始模式开关、
stdin/stdout 是否 TTY、VT 开关、Waker 原语（创建/销毁/通知/等待/消费/原生句柄）。
现有实现：

- POSIX：`src/term/terminal_posix.cpp`、`waker_posix.cpp`
- Windows：`src/term/terminal_win32.cpp`、`waker_win32.cpp`

接到新平台时要做的：

1. 实现 `termchart::term::platform::` 里的这组函数（行为契约写入 `term/terminal.hpp` 的
   `TerminalOptions` 与 `Terminal` 恢复语义：进入时逐项启用并记录，退出按相反顺序精确恢复）。
2. 不改公开头，不加 `#ifdef`——否则 `tests/integration/test_terminal_restore.cpp` 与
   分层/自包含护栏都会先失败。
3. 非 TTY / 守护进程场景自动由 `term/daemon_safe.hpp` 退化，无需新平台代码。
4. 新平台若没有平台原语（裸机 / 无终端），直接走 headless：`api::render_*` 产出字节，不碰 `Terminal`。

交叉编译与 WASM：仓库带 WASM 目标与预设（`CMakePresets.json`），目标侧没有真实终端，
输出走 `api::render_*` / Scene 导出 / 位图编码；CI 的 docs 工作流会真编译一份 wasm 演示并内置到文档站。

## 场景二：嵌进 C / C++ 宿主

- C++ 宿主：`find_package(termchart)` 或把仓库当子目录（见 [installation.md](../installation.md)），
  链接 `termchart`（可选 `termchart_gui`）。
- C 宿主：链接 `termchart_capi`，只 include `termchart_capi.h`。契约是「冻结 C 头骨架」：
  结构体字段顺序/函数签名只增不改，新增配置项走 `tc_chart_set_prop` 属性通道，批量数据走零拷贝
  `tc_series` 指针 + 计数，大对象导出走两段式缓冲（先传 `cap=0` 问长度再按长度写）。
  指南见 [c_api.md](c_api.md)。
- 容器只有一份：位图用 `core::Bitmap`，多维数组用 `data::DataArray<T, Rank>`，字符网格用
  `core::CellBuffer`；新代码不要自带平行容器。

## 场景三：新语言绑定

- 所有语言桥必须共用同一个 C ABI（`termchart_capi`）：Rust / Java / Python 绑定都只连它，
  不允许各自写私有 FFI 或另起一套实现（私有接口会比 C ABI 少能力且分叉）。
- 语言侧薄包装只做类型映射与名称美化，能力以 C ABI 为准；Python 的参考实现及其生成脚本见
  [python_bridge.md](python_bridge.md)。
- 调用失败必须显式：不支持的属性返回 `TC_ERR_UNSUPPORTED`，不要静默降级成别的属性。

## 场景四：扩展现有渲染管线

三条扩展契约实验（`tests/integration/replace_*.cpp`）证明新增扩展点不必改核心：

| 要新增的东西 | 继承 / 注册入口 | 指南 |
| --- | --- | --- |
| 导出后端（snapshot / vector / structured 三物种之一） | `backend::*Backend` 基类 | [custom_backend.md](custom_backend.md) |
| 子像素栅格器（新的字符编码或风格） | 实现 `raster::Rasterizer`，`RasterRegistry::instance().register_raster("name", creator)` | [custom_rasterizer.md](custom_rasterizer.md) |
| 新图表类型 | 图表基类 + `ChartRegistry` | [custom_chart.md](custom_chart.md) |

注册时机：所有注册表都在 `App`/渲染器构造前注册（`instance()` 是 function-local static，
构造时把注册表冻结成只读快照）。运行期再注册不会生效。

## 平台注意事项清单

- Windows：控制台默认不解释 ANSI，需 `platform::enable_vt()`；PowerShell 侧还要 UTF-8 输出编码。
- Windows + MinGW：预选用 `ninja`；`mingw32-make` 在含中文的路径下不可靠。
- 尺寸自适应：画布别写死大于终端可视区（见 [troubleshooting.md](../troubleshooting.md)）。
- 最短构建：`-DTERMCHART_MINIMAL_BUILD=ON` 只留 core/util/color/term/render/api；缺可选依赖
  （libpng / zlib / utf8proc）只降级不失败，详见 [minimal_build.md](minimal_build.md)。
- 终端实时渲染与导出是三条互不转换的路径：`CellBuffer → render/Renderer`（增量字节）、
  `CellBuffer → backend/snapshot`、`Scene → backend/vector`、`Document → backend/structured`。
  新后端先确定输入是哪一种，别做跨渲染模型转换。

## 相关阅读

- [architecture.md](../architecture.md)：模块分层、层号与禁止边。
- [ABI 政策](../abi_policy.md)：PIMPL 门面、C ABI 承诺与破坏性改动定义。
- [reference/module_matrix.md](../reference/module_matrix.md)：脚本生成的模块依赖矩阵。
- [troubleshooting.md](../troubleshooting.md)：构建/链接/终端显示问题排查。
