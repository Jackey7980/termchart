# L02_ingest：字节 → RawTable

本文是 `docs/design/planning/L02_ingest数据摄取层结构文档.md` 的**落地对照表**：结构点 → 真实文件，
并写明相对理想目录树的偏差与原因。以源码为准，文档只用于核对"该查哪些点"。

## 1. 职责边界与链路

```
L01_io（字节/文本） → L02_ingest（解析 → 清洗 → 推断 → RawTable） → L04_data::frame → L03_math
```

- IO 层只负责读写；**CSV/JSON 词法器与解析器 2026-12-07 整体从 L01_io 迁入 L02_ingest**，
  命名空间同步从 `termchart::io` 改为 `termchart::ingest`。
- `io/diagnostic.hpp` 的 `ParseDiagnostic` 保留在 IO：它是 dsl 与 ingest 共用的诊断值类型，
  不是解析器；若一起迁走会牵动 20+ dsl 文件而无语义收益。
- ingest 只依赖标准库 + `io` + `core/expected`（错误码唯一真源）。分层表 `ingest=3`，
  `FORBIDDEN_EDGES` 显式禁止 `ingest>data` / `ingest>math` / `ingest>scale`。

## 2. 结构点 → 真实文件

| 结构文档目录 | 真实落点 | 防雷落实 |
| --- | --- | --- |
| `ingest.hpp` | `include/termchart/ingest/ingest.hpp` | 伞形头（纯头），一个 include 导出全部 API；不碰 data/math |
| `model/raw_column.hpp` + `.cpp` | `ingest/model/raw_column.*` / `src/ingest/model/raw_column.cpp` | **连续 arena + `Entry{offset,len,valid}` + typed vector，无 string_view、无逐格 string**；两阶段存储（arena append → typed 物化后释放），`uint32_t` 偏移超 4GB 显式报错 |
| `model/raw_table.hpp` + `.cpp` | `ingest/model/raw_table.*` + cpp | 按行 `append_row` 内部转置到列；**`rows()` 直接取 `columns_[0].size()`，无缓存成员**；可变 `columns()` 已删除，写操作全部返回带信息的 `AppendResult`，`edit_column` 强制长度不变；列名 `unordered_map` O(1) |
| `adapters/adapter_base.hpp` | `ingest/adapters/adapter_base.hpp`（纯头） | `concept RawAdapter` / `RowSink`，**无虚基类、无虚表** |
| `adapters/csv_adapter.*` | `ingest/adapters/csv_adapter.*` + cpp | 只收原始单元格字符串；`CsvRowCollector` 强持有字段；`csv_to_table` / `csv_stream_to_table` |
| `adapters/json_adapter.*` | `ingest/adapters/json_adapter.*` + cpp | 先收集键并集再逐行 append：缺字段 `nullopt` 补齐，列长恒等于行数 |
| `adapters/parquet/sql/excel_adapter.hpp` | 三个纯头 | 扩展点已就位但显式 `Unsupported`，不引第三方依赖、不静默降级 |
| `adapters/stream_adapter.hpp` | `ingest/adapters/stream_adapter.hpp`（纯头） | `CsvWindowReader` 每次最多产 `window_rows` 行，窗口边界保留半行；无整流驻留 |
| `type_infer/dtype_infer.*` | `ingest/type_infer/dtype_infer.*` + cpp | 状态机 `scan_number`（禁正则）；默认只抽样前 1000 行；`materialize_column` 按定型整列解析 |
| `type_infer/datetime_parser.*` | `ingest/type_infer/datetime_parser.*` + cpp | 自研 days_from_civil；无时区一律 UTC，带偏移换算；输出 int64 毫秒 |
| `type_infer/missing_detect.*` | `ingest/type_infer/missing_detect.*` + cpp | 内置标记编译期 FNV-1a 预散列，查询大小写折叠后 O(1) 命中 |
| `schema/schema_spec.hpp` / `schema_builder.hpp` | 两个纯头 | 列名/预期 dtype/可空；Fluent builder |
| `schema/schema_validate.*` | `ingest/schema/schema_validate.*` + cpp | `validate` 只读不改表；宽松模式违规清单 + 显式 `coerce_violations` 置缺失；严格模式 `InvalidArgument` |
| `pipeline/pipeline.*` | `ingest/pipeline/pipeline.*` + cpp | Fluent `Pipeline::csv()/json().with_schema().with_infer().strict().run()`；每步失败立即返回 |
| `utils/ingest_print.*` | `ingest/utils/ingest_print.*` + cpp | 打印列名/dtype/样例 |
| `utils/string_trim.hpp` / `str_helpers.hpp` | 两个纯头 | trim 返回 `string_view` 零拷贝；FNV hash 与 ASCII 折叠 |
| **额外：`parsers/`** | `ingest/parsers/{csv,csv_lexer,json,json_lexer}.*` | 从 L01_io 迁入的解析器，结构文档未列此目录，是职责收窄后的必要增补 |

## 3. 关键取舍与实测结论

1. **抽样推断**：`0`/`1` 不判 bool（数值列太常见，会把整列推断成 String）；抽样行之后的脏值
   不影响定型，`materialize_column` 按策略置缺失而不是逐行重推断。
2. **时间**：`2024-01-02 03:04:05` 与 `...Z` 得同一个 UTC 毫秒；`+08:00` 正确回拨；
   10 位 epoch 秒 / 13 位毫秒都接受；非法日期（如 2023-02-29）返回失败。
3. **JSON 缺字段**：对象数组先求键并集（插入序），每行对缺失键补 `nullopt`，
   每列长度严格等于行数——这是下游 DataFrame 不越界的前提。
4. **流式窗口**：窗口边界可能落在"某行首字段已收但未 flush"处，`reset_window()` 会保留半行
   到下一窗口；流真正耗尽时才调用 lexer/collector 的 finish，否则后续窗口无法继续 feed。
5. **解析收尾**：末尾无换行时最后一个字段留在 lexer 的 `pending_` 里，必须先 `lexer.finish(callback)`
   再 `collector.finish()`，否则整段少一行（已由回归测试锁定）。
6. **扩展点**：parquet/sql/excel 返回 `Unsupported`，不做静默空表降级。

## 4. 审查后修正（2026-12-07）

按代码审查结论做了七项结构性修正，全部有回归用例：

1. 删除可变 `columns()` 与 `rows_` 缓存成员——不变量只有一份真相；
2. `set_columns`/`append_row`/`append_null_row`/`reserve_rows` 返回 `AppendResult`
   （`Expected<std::monostate, AppendIssue>`），失败带 `expected/received`；
3. 删除 `initializer_list<string_view>` 重载，堵住临时对象转 view 的悬垂入口；
4. `edit_column` 是唯一受控单列写入口，长度变化自动回滚；
5. 逐格 `std::string` 改为连续 arena + 12 字节 `Entry`（Data 层 offset+stride 同思想），
   小表大表只有一条路径；
6. 列名索引 `unordered_map`，“找不到”统一 `optional<size_t>`；`reserve_rows` 一次预留；
7. `CsvField::source_line` 记录源物理行号（引号内换行也计数），`SchemaViolation` 同步带出，
   诊断能报“源文件第几行”而不是“第几条记录”。

## 5. 验证

`tests/unit/ingest/test_ingest.cpp` 15 个用例覆盖：强持有与列长不变量、typed 物化、
CSV 引号换行/无表头、JSON 缺字段、状态机推断与抽样、UTC 时间、缺失检测、
schema 双模式、Fluent 短路、流式窗口、扩展点、打印与总入口。
