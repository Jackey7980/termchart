# FFI / 语言桥方案（Rust 桥、Java 桥）

> 状态（2026-11-16 更新）：**C ABI（`termchart_capi`）+ Python ctypes + Java JNI + Rust 桥全部落地**：
> - C ABI：`libs/capi`（v1.1，见 [C ABI 与 Python 桥](../guide/c_api.md)）。
> - Java：`bindings/java`（`Termchart` 高层出图类 + JNI glue 包 capi），JNI 库自包含，
>   `java_smoke` 真 JVM 冒烟通过（plot/bar/kinds/renderLine/错误通道）；`TERMCHART_BUILD_JAVA=ON` 开启。
> - Rust：`bindings/rust`（`termchart-sys` 手写 FFI + `termchart` 安全封装），一行出图 +
>   Chart RAII + SVG/PNG 两段式导出；本机无 cargo，**源码已落地待 CI/Rust 工具链编译闭环**。
>
> 本文件降级为设计记录；实际 API 以各 `bindings/` 子目录与 `termchart_capi.h` 为准。

## 0. 现状（2026-11-16）

语言桥已是**三套**，且都以 `termchart_capi` 为唯一 ABI 面，没有谁再直接 include C++ 头：

- **Python**：`bindings/python/termchart`（pybind11，直接吃 C++ 头）+ `bindings/python/termchart_capi`
  （ctypes 包 C ABI，暴露面与 C 头同宽）。
- **Java**：`bindings/java`（JNI glue 包 capi），`java_smoke` 在真 JVM 下冒烟通过。
- **Rust**：`bindings/rust/termchart-sys`（手写 FFI）+ `bindings/rust/termchart`（安全封装）。

原设计里「先补 C ABI 这一层」的结论已完整执行：`libs/capi` 即该层，Python ctypes / Java JNI /
Rust 三个包壳都建在它上面。遗留缺口只剩：Rust 本机无 cargo，编译闭环依赖 CI；crates.io /
Maven Central 发布形式未定。

> 本节原写于开工前（「pybind11 是唯一语言桥、全库没有 `extern "C"`」），已按实际代码更正。

## 1. C ABI 适配层（`libs/capi`）

`libs/capi` 已落地：`termchart_capi`（共享库）与 `termchart_capi_static`（静态库）双目标，
C 链接、无异常透出。下面是**开工时的设计草图**（签名已非最终形态）：

```c
// termchart_capi.h  (C ABI, 稳定 ABI, 全用 POD / 句柄 / 回调)
#ifdef __cplusplus
extern "C" {
#endif
typedef struct tc_chart* tc_chart_handle;
typedef struct tc_err*   tc_error_handle;

tc_chart_handle tc_chart_create(const char* kind, tc_error_handle* err);
void tc_chart_add_points(tc_chart_handle, const double* x, const double* y, size_t n);
tc_error_handle tc_chart_to_png(tc_chart_handle, const char* path,
                               uint32_t cell_w, uint32_t cell_h,
                               uint32_t px_w, uint32_t px_h);
void tc_error_message(tc_error_handle, char* buf, size_t cap);
void tc_error_free(tc_error_handle);
/* 像素缓冲、SVG、ANSI 文本同理，字符串用长度 + 调用方提供缓冲/回调 */
#ifdef __cplusplus
}
#endif
```

要点：
- 返回码一律 `tc_error_handle`，**绝不抛 C++ 异常**过 C 边界；Rust/Java 侧用 `catch
  (...) { tc_error_* }` 兜底。
- 字符串/像素走「调用方分配缓冲 + 长度回写」或回调，避免 `std::string` 跨 ABI。
- 这个层只包 `api::quick` 高层路径（出图/文件/PNG 字节），**不暴露 widget_tree**；
  真要 GUI 注入，Java 继续用现成 `plugins/gui_jni`，Rust 复用 `gui_*` 的 Take 2 思路
  另写（`tc_native_surface` 句柄 + `tc_backend_blit`）。

> 实现时暴露面已大幅超出草图（上面的代码片段是设计草图，非最终签名）：`tc_chart_*` 图表
> 工厂 + `tc_chart_add_series` / `set_matrix` / `set_tree` 等七种数据形状 + `tc_chart_set_prop`
> 模型属性通道；`tc_render_line` / `tc_print_line` 文本层；`tc_auto_plot` / `tc_auto_plot_text`
> 与 `tc_data_*` 容错数据读取；`tc_image_*`（解码 / 像素 / 编码 / 保存）与 `tc_image_encode_frames`；
> `tc_image_to_protocol` / `tc_protocol_detect` / `tc_chart_to_protocol`；`tc_graph_*`（12 图种）
> 与 `tc_seq_*`；`tc_doc_*` 文档块；`tc_term_*` 终端控制；`tc_canvas_*` / `tc_renderer_*`；
> `tc_input_*` / `tc_regions_*`；`tc_scene3d_*`；`tc_chart_export` / `tc_chart_to_image` 等更多
> 导出物种。完整签名与示例见 [C ABI 与 Python 桥](../guide/c_api.md)。

### 1.1 自动生成的全覆盖入口面（实验性，默认不构建）

手写的 `termchart_capi.h` 是**精简门面**：只包一行出图层 + `tc_chart_*` 模型通道，
刻意不追全部公开声明。若需要"每个公开声明都有一个 C 入口"（语言绑定自动生成、
把 `TC_ERR_UNSUPPORTED` 当能力探测用），用生成器产出：

```
python tools/gen_capi.py            # 需要 pip install libclang==18.1.1
cmake -S . -B build -DTERMCHART_BUILD_CAPI=ON -DTERMCHART_BUILD_CAPI_GENERATED=ON
cmake --build build --target termchart_capi_generated
```

生成物 `libs/capi/{include,src}/capi_generated.*`（禁止手改）对伞形头里每个非模板
函数/方法/构造/析构各生成一个 `tc_gen_*` 入口，实测 **3018 个声明 → 3018 个入口**
（1556 个转调真实实现，1462 个显式返回 `TC_ERR_UNSUPPORTED`）。映射规则：

| 形参种类 | C 侧形态 |
| --- | --- |
| 基础类型 / 定宽整数 / `char16_t`·`char32_t`·`char8_t`·`wchar_t` | 对应定宽整数（`bool`→`uint8_t`） |
| 枚举 | `int32_t`，调用点 `static_cast` 回原枚举 |
| 基础类型指针 | 同宽度指针（`reinterpret_cast`） |
| `std::string` / `string_view` / `filesystem::path`（按值或 const 引用） | `const char *`，空指针按空串 |
| `std::span<基础类型>` | 指针 + `size_t` 两参，零拷贝 |
| 其余（引用出参、类类型、`std::` 容器/`std::function`、模板类、运算符） | 显式 `TC_ERR_UNSUPPORTED`，**绝不静默降级** |

两类入口的分工是硬的：**写调用方**用 `tc_chart_*`（受控、稳定、语义清晰）；
**要枚举能力**用 `tc_gen_*`（全覆盖、可生成绑定、拿 UNSUPPORTED 就是真不支持）。
生成面默认不编进 `termchart_capi`（1.8 万行里八成是桩），由专门目标 + 专门 CI 作业
（`capi-generated`，用 gcc 真编译一遍）保证不随公开头演进而腐烂。**重新生成要在
Windows + libclang 18.1.1 上做**：AST 是目标平台相关的（同一个 `size_t` 在 Windows
目标下的规范拼写与 Linux 不同），换个平台重跑会得到文本不同、语义等价的产物，
因此 `--check` 只在生成它的平台上有效，不放进跨平台 CI。

#### 1.1.1 三个桥共用同一个 CABI（单一真源）

生成面不只是给 C 调用方准备的——Python / Rust / Java 三个桥的**全覆盖绑定**都从
`termchart_capi_generated.h` 派生，由 `tools/gen_bindings.py` 一次生成四份产物：

| 桥 | 产物 | 接法 |
| --- | --- | --- |
| Python | `bindings/python/termchart_capi/_capi_generated.py` + 公开门面 `generated.py` | ctypes 原型；`_capi._load()` 探到库里有生成面符号时全绑 |
| Rust | `bindings/rust/termchart-sys/src/generated.rs` | `include!` 进 sys 层的 `extern "C"` 块 |
| Java | `bindings/java/Generated.java` + `src/termchart_generated_jni.cpp` | `javac -h` 编译 native 方法声明，JNI 转发（`jlong` 传指针、`String` 传 `const char*`） |

`TERMCHART_BUILD_CAPI_GENERATED=ON` 时，生成面 `capi_generated.cpp` 与手写面
`capi.cpp` 一起编进**同一个** `termchart_capi` 共享库，所以三个桥解析到的是同一套
`tc_*` / `tc_gen_*` 符号，不是各写一遍的私有 FFI。默认 OFF 时该共享库只有手写面，
Python/Rust 的高层 API 照常工作；显式访问 `tc_gen_*` 会失败（fail-loud）。

Java 是例外：`Generated.java` 静态声明了全部 3018 个 native 方法，`TermchartSmoke`
也刻意调用其中一个桩（期望返回 7 = `TC_ERR_UNSUPPORTED`）来守"同一 CABI"。因此
`bindings/java` 的 JNI 库**无条件**把 `capi_generated.cpp` 与
`termchart_generated_jni.cpp` 一起编进自包含 DLL，不跟随该开关；否则链接出 0 字节
DLL，JVM 加载即报 "不是有效的 Win32 应用程序"。

`check_generated` 护栏跑 `gen_bindings.py --check` 守住四份产物不过期；CI 的
`capi-generated` 作业再验证三件事：CABI 能在 gcc 下编译、三个桥各自从该库调通
生成面（桩返回 7 = TC_ERR_UNSUPPORTED）。
这堵住了"桥自己实现、实现得比 CAPI 还多/还少"的漂移——多出来的那部分没有来源，
少掉的那部分就是能力缺口。

## 2. Java 桥（`bindings/java`）

已落地，两条腿并存：
1. **高层出图**：JNI glue（`javac -h` 出的头）直连 `termchart_capi`，`Termchart.plot(...)`
   → ANSI 字符串、`savePng(...)`、`kinds()`、`renderLine(...)`；`TERMCHART_BUILD_JAVA=ON`
   构建，`java_smoke` 在真 JVM 下冒烟通过。
2. **GUI 注入**：保留 `plugins/gui_jni`（`jni_backend.cpp`），供 Android/JavaFX 把图嵌进
   已有窗口。
- JDK：`find_package(JNI)`；`libtermchart_jni` 自包含（把 capi 链进同一共享库）。

## 3. Rust 桥（`bindings/rust`）

已落地，实际走**路线 B**（手写 FFI，未引入 cxx 依赖）：
- `termchart-sys`：手写 `extern "C"` 声明 + unsafe 壳，对应 `termchart_capi.h`。
- `termchart`：安全封装，一行出图 + Chart RAII + SVG/PNG 两段式导出。
- `termchart-sys/src/generated.rs` 由 `tools/gen_bindings.py` 从 CABI 头派生，`include!`
  进 sys 层（3018 个 `tc_gen_*`），与 Python/Java 共用同一个库。
- 本机无 cargo，编译闭环由 CI 的 `capi-generated` 作业保证（已跑 `cargo test --test smoke`）。
- 数据入参直接传 `&[f64]` 裸指针，零拷贝（与 Python 侧的 numpy 思路一致）。

## 4. 工作量与风险

| 项 | 工作量 | 风险 |
| --- | --- | --- |
| C API 适配层 | 中（约 1 个 .cpp + 头） | 低，纯 POD |
| Java 桥 | 中 | 中（JNI 签名/JVM 加载/ LGPL 动态链接） |
| Rust 桥（cxx） | 中 | 中（cxx 版本/跨编译） |

## 5. 落地节奏（2026-11-13 决策 → 2026-11-15 更新）

- **`termchart_capi` → 已落地**：C ABI 适配层方案（见 §1）已在 v1.1 实现，真实暴露面与示例见
  [C ABI 与 Python 桥](../guide/c_api.md)。开工时曾列的待敲定项已随实现收敛：
  ① 暴露面 = 高层出图（`render/print` 文本、`chart_*` 图表、`to_svg`/`to_png` 两段式导出、
  `set_prop` 模型属性通道），**不含 GUI 注入**（GUI 仍走 `plugins/gui_*` 原生后端）；
  ② 发布形式暂定仓库内 vendored（Rust/Java 开工时再定 crates.io / Maven Central）；
  ③ Rust 路线仍倾向 cxx。
- **Rust / Java 搭桥 → 已落地**：两者都建在 capi 上（Java 走 `javac -h` + JNI glue，Rust 走
  手写 FFI），不再是推迟项；全覆盖生成面的绑定由 `tools/gen_bindings.py` 统一派生（§1.1.1）。
  Rust 的 CI 编译闭环也已由 `capi-generated` 作业闭合；剩余只有发布形式
  （crates.io / Maven Central）。

开始实现后，本文件降级为设计记录，落到对应 `bindings/` 子目录与 CI job。
