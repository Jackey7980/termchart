# L04_data：数组与表格的结构落点

本文是 `docs/design/planning/L04_data数据层结构文档（修订版）.md` 的**落地对照表**：规划结构点 → 真实文件，
并写明哪些规划项尚未落地。层号与依赖边以 `cmake/TermchartModules.cmake` 为准，
实现以源码为准；本文只用于核对"该查哪些点"，不把规划当现状。

## 1. 层定位与链路

```
L01_io（字节） → L02_ingest（RawTable） → L04_data（DataArray / 容错 DataFrame） → L03_math / 上层
```

`data=4`，与 `scene` 同层；上游 `ingest=3` 有显式禁止边 `ingest>data`（摄取层只产 `RawTable`，
不认识 DataFrame）。L04 不认识任何 chart 类型，上层取数统一走
`data::DataArray::to_span() -> Result<std::span<const T>>`。

设计文档分两套接口：

- **array 域**：NumPy 风格 `DataArray<T, Rank>`，形状 + 步长 + 偏移 + 共享 `Buffer`；
- **frame 域**：规划中的 Pandas 风格 DataFrame / Series / Index，当前落地为
  **容错 CSV 表 `DataFrame` + 列画像 `ColumnProfile`**（见第 3 节偏差）。

## 2. 结构点 → 真实文件

规划目录 `L04_data/` 在仓库中对应 `include/termchart/data.hpp`（唯一对外入口）与同构的
`include/termchart/data/**` + `src/data/**`。`include/termchart/**` 与 `src/**` 严格同路径同名。

| 规划目录 | 真实落点 | 状态与说明 |
| --- | --- | --- |
| `data.hpp` | `include/termchart/data.hpp` | 总入口；一个 include 导出全部公开 API，不暴露内部实现头 |
| `core/` | `core/{dtype,shape_stride,storage,data_array,array_iterator,mask}.hpp` + `src/data/core/{storage,mask}.cpp` | `DataArray` 持 `std::shared_ptr<Buffer>`，`share()` 共享底层；`to_span()` 是唯一对外取数口 |
| `core/mask.hpp` | `core/mask.hpp` + `mask.cpp` | 修订项：整型列缺失走掩码，不悄悄升级为 float；reshape / 切片必须同步搬运 |
| `creation/` | `creation/{create,constants,sequences,meshgrid,from_buffer}.hpp` | 纯头；从外部内存包装为视图走 `from_buffer.hpp` |
| `indexing/` | `indexing/{indexing,slice_spec,take_put}.hpp` + `src/data/indexing/slice_spec.cpp` | 整数 / 切片 / 布尔 / 花式索引的调度层 |
| `ops/` | `ops/{unary,binary,compare,logic,where,clip,nan_ops,reduce,accumulate,outer}.hpp` | 一元 / 二元 ufunc 与归约全为纯头；`nan_ops` 的整型缺失判定查 `mask` |
| `reshape/` | `reshape/{reshape,transpose,expand_squeeze,ravel_flatten}.hpp` | 形状变换；视图优先，不能视图才拷贝 |
| `sort_search/` | `sort_search/{sort,search,unique}.hpp` | 纯头 |
| `transform/` | `transform/{normalize,pad,roll,rolling,sampling,fillna}.hpp` | 归一化 / 填充 / 循环移位 / 采样 / 缺失填充 |
| `parse/` | `parse/scalar_parse.hpp` + `src/data/parse/scalar_parse.cpp` | **规划未单列**：标量容错解析（千分位、会计负、百分号、全角、货币），是容错 DataFrame 的底座 |
| `series/` | `series/{aggregate,fill_missing,ohlc,resample,rolling}.hpp` + 同名 5 个 `.cpp` | **规划中散在 frame/transform**：时序与表格统计收敛到这里 |
| `frame/` | `frame/{dataframe,column_profile,dataframe_json}.hpp` + 同名 3 个 `.cpp` | 容错 `DataFrame`（列主序 `Cell`）、列画像、JSON 出入；见第 3 节 |
| `utils/` | `utils/data_algo_aux.hpp` | 仅内部辅助算法落地；规划的 `data_print.hpp` / `validate.hpp` 未单列 |
| `linalg/` | — | **未落地**：点积/叉积/matmul/求逆目前由 `math`（含 `math/spatial3d`）提供 |
| `fft/` | — | **未落地**：频谱能力在 `math/signal/fft.hpp` |
| `interop/l03_math_bridge.hpp` | — | **未落地**：L04 对 L03 的复用以头文件直接 include 为主；`termchart_bridge.hpp` 按修订移除，上层用 `to_span()` |
| `frame/index|groupby|join|combine|select|dedup` | — | **未落地**：无 `Index` 抽象、无 join / 分组 / 去重；不要按已实现引用 |

## 3. 五条修订的真实状态

| 修订项 | 设计文档结论 | 当前源码 |
| --- | --- | --- |
| 1 索引共享 `shared_ptr<const Index>` | DataFrame 与 Series 共享同一不可变索引 | **未落地**：当前 `DataFrame` 是 `headers + vector<vector<Cell>> + row_count`，没有 `Index` / `Series` 类型 |
| 2 Shared Storage + 显式 `.copy()` | `DataArray` 持 `shared_ptr<Storage>` | **已落地**：`DataArray` 持 `shared_ptr<Buffer>`，`share()` 共享，`to_span()` 只读取 |
| 3 `core/mask.hpp` 整型缺失 | 一列 int 配一条掩码 | **已落地**于 `core/mask.{hpp,cpp}`；`frame` 域另用 `CellType::Empty` / `CellFlag::Missing` 表达缺位 |
| 4 禁止隐式对齐 | 二元运算要求索引绝对一致 | **暂无触发面**：无 `Index` / `align` / `join`；将来新增对齐操作时按此约定实现 |
| 5 `termchart_bridge.hpp` 移出 | L04 只暴露 `to_span()` | **已落地**：仓库无该文件，上层取数走 `DataArray::to_span()` |

## 4. 两处容易踩错的并存入口

1. **`io/csv` 是 fail-fast**（干净数值表，脏值直接 `ParseError`）；
   **`data/frame/dataframe.hpp::parse_dataframe` 是 fail-safe**（每个字段留原文 + 解析值 +
   类型 + 质量标记，整张表不报错，缺列补 `Empty(Ragged)`）。两者刻意并存，互不污染。
2. `ingest::RawTable` 是摄取中间态，不是 `DataFrame`；`data::frame::DataFrame` 目前只承担
   **容错 CSV 表**职责，`frame/column_profile.hpp` 的列画像服务
   [`autoviz`](../reference/capability_matrix.md) 的候选图种推断。

## 5. 测试落点

`tests/unit/data/`：`test_data_array.cpp`（数组核心）、`test_data.cpp`（标量解析与数组运算）、
`test_dataframe.cpp`（容错表）、`test_scalar_parse.cpp`（脏值解析）、
`test_autoviz_pipeline.cpp`（表格 → 画像 → 图种链路）。

## 6. 与其它层文档的关系

- 上游：[ingest_layer.md](ingest_layer.md)（字节 → RawTable）与 [io_layer.md](io_layer.md)。
- 数值原语：[math_layer.md](math_layer.md)。
- 机器强制的边：[layering.md](layering.md)；层号表在 `cmake/TermchartModules.cmake`。
