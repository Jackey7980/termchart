# 故障排查

按症状查表；表中未覆盖的问题请先看 [reference/faq.md](reference/faq.md)（更长的问答集），
以及 [limits.md](limits.md)（不可信输入的边界）。

## 构建与护栏

| 症状 | 原因 / 处理 |
| --- | --- |
| `mingw32-make` 自检失败、路径含中文 | GNU make 会按 ANSI 破坏非 ASCII 路径参数。改用 Ninja：`cmake --preset ninja`。 |
| 构建提示 `check_layers` / 分层检查失败 | 引入了越层 include 或触碰禁止边。规则唯一真源是 `cmake/TermchartModules.cmake`，跑 `python tools/check_layers.py` 看具体文件与层号。 |
| `check_generated` 失败 | 手改了生成物或改了生成器的输入。跑 `cmake --build --preset ninja --target generate_all` 重新生成，勿手改产物。 |
| 改了公开头后 `check_single_header` 报过期 | 重新生成单头：`python tools/gen_single_header.py`，与公开头改动一并提交。 |
| `check_headers` 报某头独立编译失败 | 该头缺少自包含 include。补齐后 `python tools/check_headers.py --compiler c++` 单独复核。 |
| `check_doc_coverage` 报文档回退 / 新增头未达标 | 给新增声明补 `///` 注释；确认后 `python tools/check_doc_coverage.py --update` 收紧基线并刷新 `docs/reference/doc_coverage.md`。 |
| 测试二进制定位某个用例 | 直接跑 `build/ninja/tests/termchart_tests --test-case="*关键词*"`，绕开 ctest。 |
| golden 快照需要更新 | 只能跑 `python tools/gen_golden.py`（或 CMake 目标 `generate_golden`），禁止手改 `tests/golden/`。 |

## 链接与集成

| 症状 | 原因 / 处理 |
| --- | --- |
| 只 include 头就能编，但链接时报 `undefined reference` | 库是「头 + 同名 cpp」结构，需要链接 `termchart` 目标或把 `src/**` 一并编译；纯头清单见 `cmake/header_only.txt`。 |
| 最小工程编不过第三方依赖 | 加 `-DTERMCHART_MINIMAL_BUILD=ON` 只保留 core/util/color/term/render/api 共六个模块。 |
| Python 绑定找不到共享库 | `import termchart_capi` 时按 `TERMCHART_CAPI_LIB` → `build/` 递归搜索 → 系统 PATH 的顺序找 `libtermchart_capi.{dll,so,dylib}`；确认已构建该目标或设置环境变量。 |
| MSVC 下 `TERMCHART_API` 相关告警 | 确认公共宏走 `include/termchart/export.hpp`，不要自行定义可见性宏；静态构建由 CMake 传入 `TERMCHART_STATIC`。 |

## 终端显示

| 症状 | 原因 / 处理 |
| --- | --- |
| Windows 中文环境「乱码 + 转义序列裸露」 | 不是库的 bug：库已输出正确 UTF-8 与真彩色 SGR。库层用 `Terminal::enter()` 调 `platform::enable_vt()` 打开 VT 解释；PowerShell 侧另需 `[Console]::OutputEncoding=[Text.Encoding]::UTF8`（`chcp 65001` 只管代码页）。推荐用 Windows Terminal / VS Code 终端。 |
| 图像被折行、错位、顶部被截断 | 画布写死大于终端可视区会触发折行/滚动。用 `term::query_size()` / `terminal.size()` 自适应：宽取 `cols`，高取 `rows - 1`，并按字符格约 1:2 取景。 |
| 曲线/填充变成 `#` 或色块，分辨率变低 | 终端缺少盲文等字形，光栅器自动降级了。见 [guide/degradation.md](guide/degradation.md)。 |
| 颜色不对 / 只有 16 色 | 终端能力被探测为低色深。显式传 `ColorDepth`（如 `api::Opts::color_depth` / `PlotOpts::depth`）或检查 `TERM` / `COLORTERM` 能力探测。 |
| 宽字符右半边被空格覆盖 | 这是宽字符「续接格」约定：生产者填 `kContinuationCp`，渲染器跳过它。自定义写 buffer 的代码若漏填会触发。 |
| 导出到文件后行尾变成空行交替 | 不要把 `render_*` 的字节 `std::cout <<` 输出（文本模式会把 `\n` 再翻成 `\r\n`）；用 `api::write_stdout` 或二进制写文件。 |
| 连续 `plot()` / `bar()` 行尾换行异常 | `render_*` 返回完整一帧（CRLF 行尾且末尾带 CRLF），写 stdout 统一走 `api::write_stdout()`。 |

## 导出与图像

| 症状 | 原因 / 处理 |
| --- | --- |
| 想导出 PNG/SVG 但不知道入口 | SVG 走 `Scene → backend/vector/svg_backend`（见 [guide/exporting.md](guide/exporting.md)）；PNG 走位图编码（见 [guide/images.md](guide/images.md)）。 |
| 没有图形界面/CI 里渲染出空内容 | 用 `api::render_*` 字节接口，不要依赖终端；尺寸显式传入，同一输入在 CI 与真终端产出一致字节。 |
| 期望终端里能弹窗交互 | 库不弹系统窗口；终端内交互（缩放/平移/悬停/选框）走 `interaction/` + TUI，GUI 场景走 `plugins/gui_*` 的原生后端。 |

## 文档与站点

| 症状 | 原因 / 处理 |
| --- | --- |
| 本地跑 `gen_docs_site.py --check` 报缺 wasm 库 | 加 `--require-sdk` 才会强制要求 wasm 示例产物；本地无 emsdk 时不要加，或只跑内容与断链校验。 |
| `api.html` / `api.md` 出现「层号未登记」 | 层号解析自 `cmake/TermchartModules.cmake`。确认该文件 `set(TERMCHART_MODULE_LAYERS ...)` 块结构完整，再 `python tools/gen_api_docs.py` 重生成。 |
| Doxygen 本地直接失败且 `build/doxygen/warnings.log` 非空 | `WARN_AS_ERROR=YES` 按零告警执行；按日志修注释或代码，不要关掉开关。 |
| 覆盖率仪表盘数字与预期不符 | 见 [reference/doc_coverage.md](reference/doc_coverage.md) 的口径说明；用 `--update` 重新锁定基线会刷新该页。 |
