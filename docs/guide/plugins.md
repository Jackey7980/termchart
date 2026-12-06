# 插件开发

## 现状

`plugin/` 模块（L19）**已落地**，四个头各管一件事：

| 头文件 | 内容 |
| --- | --- |
| `plugin/plugin.hpp` | `Plugin` 基类（`manifest()` / `on_load` / `on_unload`）+ `PluginRegistry`（注册工厂、App 构造期冻结快照） |
| `plugin/manifest.hpp` | `Manifest` 纯值元数据（name / version / author / description） |
| `plugin/loader.hpp` | 静态插件路径：`add_static` 引导队列 + `load_static_plugins()` + `register_chart_plugin()` |
| `plugin/dynamic.hpp` | 可选动态库路径：`DynamicLibrary` + `read_manifest(dll)`，入口点 `termchart_plugin_entry()` |

平台差异在 `src/plugin/dynamic.cpp`，公开头无 `#ifdef`。静态插件与注册表路径不依赖动态加载，
禁用动态加载的环境照常工作。示例见 `examples/31_plugin_custom_chart.cpp`，单测见
`tests/unit/plugin/test_plugin.cpp`。

## 现有扩展点（都已可用）

| 扩展点 | 注册表 | 头文件 |
| --- | --- | --- |
| 自定义图表 | `chart::ChartRegistry` | chart/registry.hpp |
| 自定义光栅器 | `raster::RasterRegistry` | raster/registry.hpp |
| 自定义比例尺 | `scale::ScaleRegistry` | scale/registry.hpp |
| 自定义后端 | 直接实现 Backend 子接口 | backend/*.hpp |
| DSL 方言 | `dsl_registry.hpp` | dsl/dsl_registry.hpp |

各注册表同一契约：`instance()` function-local static、构造期冻结快照、
注册工厂而非原型（见 design/registry.md）。

## 写一个"插件"（现状做法）

1. 实现扩展点接口（如继承 `chart::Chart`）；
2. **在 App/主程序构造前**注册：
   ```cpp
   termchart::chart::ChartRegistry::instance().register_chart(
       "my_chart", [] { return std::make_unique<MyChart>(); });
   ```
3. 之后 `create("my_chart")` 即可拿到实例。

## 硬约束

- **运行期注册无效**：`App` 构造时冻结浅拷贝快照，之后注册不生效；
- 注册表构造后只读，无注销 API；
- 可扩展性契约测试（tests/integration/replace_*.cpp）保证：新增实现 + 注册，
  核心零改动。

## 动态库插件怎么接

```cpp
using namespace termchart::plugin;
auto lib = DynamicLibrary::open("myplugin.dll");   // Result<DynamicLibrary>；打不开 → PlatformError
if (!lib) { /* 记录 lib.error()，按可选能力降级 */ }

auto m = read_manifest(*lib);                      // 找 termchart_plugin_entry()，Result<Manifest>
// 据 m->name / m->version 决定是否启用；Manifest 是纯值拷贝，不持句柄
```

空路径 → `InvalidArgument`；未打开 / 无入口点 → `Unsupported`；入口点返回 `nullptr` 或 name 为空 →
`InvalidArgument`。

## 未做

- 生态语义：依赖解析、版本约束求解、热卸载/热重载、插件隔离（崩溃不波及宿主）；
- 动态库路径只有单测覆盖，没有独立示例演示跨进程真 `.dll` / `.so` 插件加载。
