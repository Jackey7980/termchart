# L02_ingest 数据摄取层结构文档

## 1. 层定位

L02_ingest 负责把 L01_io 吐出来的 token / 原始单元格字符串，清洗、推断类型、标记缺失值，产出一个干净、类型明确、列长对齐的 `RawTable`，再交给 L04_data::frame 接管。

- **职责边界**：只管“摄取与推断”，不做数值计算、不建 DataArray / DataFrame。
- **独立性**：整个 ingest 模块只依赖 C++ 标准库 + L01_io，不引入 L04_data、L03_math 头文件，可单独拎给别的 C++ 项目或命令行工具使用，无 termchart 绑定。
- **中间态**：`RawTable` 是 ingest 对外唯一标准输出结构。

## 2. 链路位置

```text
L01_io（token / 原始单元格字符串） → L02_ingest（解析 + 类型推断 + 缺失标记 → RawTable） → L04_data::frame（from_ingest 转 DataFrame / Series） → DataArray → L03_math
```

## 3. 目录树（带防雷批注最终版）

```text
L02_ingest/
├── ingest.hpp                    # 【总对外入口】统一头文件，使用者只需要 include 这个，导出全部公开 API
│                                 # 【联动约定】内部引入 L01_io 声明；输出纯标准 C++ RawTable，不依赖 data / math
│                                 # ⚠️【架构防雷】ingest 绝不引入 L04_data、L03_math 头文件，保持通用独立
│
├── model/
│   ├── raw_column.hpp            # 通用原始列定义：RawColumn、RawDtype 枚举
│   │                            # ⚠️【架构防雷】全部仅使用 C++ 标准库：std::vector、std::string、std::optional
│   │                            # ⚠️【架构防雷】RawColumn 底层数据千万别用 std::string_view 指向 io 层的临时 buffer，生命周期会断。建议直接用 std::vector<std::string> 或者特定类型的 std::vector 强持有内存。
│   ├── raw_column.cpp
│   ├── raw_table.hpp             # RawTable：一组 RawColumn + 总行数，是 ingest 对外唯一标准输出结构
│   │                            # ⚠️【架构防雷】这个结构可以单独拎出来给别的 C++ 项目使用，无 termchart 绑定
│   │                            # ⚠️【架构防雷】列式存储（Columnar）是好的，但解析 CSV 是按行来的。如果直接逐列 push_back，会导致缓存不友好且频繁 realloc。建议提供一个按行 append 的接口，内部做转置，或者预测总行数提前 reserve。
│   └── raw_table.cpp
│
├── adapters/
│   ├── adapter_base.hpp         # 适配器通用抽象约定（只是概念文档、常量定义，不写虚函数）
│   │                            # ⚠️【架构防雷】千万不要写 virtual class IAdapter，用 C++20 的 concept 约束模板参数即可，或者让适配器直接作为函数模板，避免虚表开销。
│   ├── csv_adapter.hpp          # CSV 摄取适配器：消费 io 的 csv token 流，识别表头、分割单元格
│   │                            # ⚠️【架构防雷】只负责得到原始单元格字符串，类型推断交给 type_infer 子模块
│   ├── csv_adapter.cpp
│   ├── json_adapter.hpp         # JSON 适配器：解析结构化 json，映射为列式 RawTable
│   │                            # ⚠️【架构防雷】JSON 允许“错位”和“缺字段”（比如某行没有这个 key）。解析时必须用 optional 或者占位符把空位补齐，保证每列的长度绝对等于总行数，否则下层 DataFrame 会直接越界。
│   ├── json_adapter.cpp
│   ├── parquet_adapter.hpp      # 列式 parquet 摄取适配器（后续扩展）
│   ├── sql_adapter.hpp          # SQL 结果集适配器：数据库查询结果转为 RawTable（后续扩展）
│   ├── excel_adapter.hpp        # Excel 表格摄取适配器（后续扩展）
│   └── stream_adapter.hpp       # 实时流式结构化数据源适配器，逐块产出 RawTable
│                                # ⚠️【架构防雷】流式数据意味着这是一个无限长的序列，必须支持“滑动窗口”或者“分块迭代（Chunked Iterator）”，绝对不能试图把整个流塞进一个 RawTable 里，否则内存瞬间爆炸。
│
├── type_infer/
│   ├── dtype_infer.hpp          # 类型推断：自动识别一列字符串属于 int64 / float64 / bool / datetime / string
│   │                            # ⚠️【架构防雷】推断逻辑独立封装，适配器只调用推断结果，不内嵌判断逻辑
│   │                            # ⚠️【架构防雷】推断大表类型时极耗性能。别用正则表达式！应该用状态机（State Machine）逐字符扫描。并且建议只抽样前 N 行（比如 1000 行）进行推断，一旦推断出类型，后续数据直接按此类型解析（解析失败则报错或置空）。
│   ├── dtype_infer.cpp
│   ├── datetime_parser.hpp      # 时间文本解析：多种常见时间格式，输出 unix 时间戳（int64 毫秒）
│   │                            # ⚠️【架构防雷】不绑定任何第三方日期库，统一落为时间戳数值
│   │                            # ⚠️【架构防雷】时区（Timezone）是时间解析的天坑。必须明确规定：如果没有带时区信息，是默认当本地时间还是 UTC。强烈建议统一转成 UTC 时间戳，防止跨时区画图时数据错乱。
│   ├── datetime_parser.cpp
│   └── missing_detect.hpp       # 缺失值识别：识别 "NA"、"NaN"、""、"null" 这类标记，填充 optional 空状态
│   │                            # ⚠️【架构防雷】字符串匹配极其耗时。建议先把这几种缺失值的 Hash 算出来，用哈希表做 O(1) 匹配，而不是拿源字符串去依次 == 比较。
│   └── missing_detect.cpp
│
├── schema/
│   ├── schema_spec.hpp          # Schema 描述结构：列名、预期类型、是否允许空值
│   ├── schema_builder.hpp       # 辅助构造表 schema，给用户提前约束数据格式
│   ├── schema_validate.hpp      # 校验解析出来的 RawTable 是否符合用户传入的 schema 约束
│   │                            # ⚠️【架构防雷】校验只做逻辑判断，不修改原始 RawTable 数据
│   │                            # ⚠️【架构防雷】一旦校验失败（比如某列本该是数字，却出现了字母），建议提供“严格模式（抛错中断）”和“宽松模式（置为缺失值并记录警告）”两种策略，适应不同业务场景。
│   └── schema_validate.cpp
│
├── pipeline/
│   ├── pipeline.hpp             # 摄取流水线组装：读取 → 解析 → 推断类型 → 标记缺失值 → 产出 RawTable
│   │                            # 【联动约定】流水线串联 io 读取、adapters、type_infer，对外是 read_xxx 统一入口
│   │                            # ⚠️【架构防雷】流水线应该支持链式调用（Fluent API），但每一步最好都有短路机制（比如文件头解析失败，直接 return error，不要强行往下走）。
│   └── pipeline.cpp
│
└── utils/
    ├── ingest_print.hpp         # RawTable 打印调试工具，打印列名、推断类型、样例数据
    ├── ingest_print.cpp
    ├── string_trim.hpp          # 字符串清洗辅助：去除首尾空白，适配器、类型推断共用
    │                            # ⚠️【架构防雷】trim 建议返回 std::string_view（只修改首尾指针），而不是生成新的 std::string 返回。在解析千万行 CSV 时，这能省下海量的内存拷贝时间。
    └── str_helpers.hpp          # 内部字符串辅助工具，仅 ingest 内部使用，不对外暴露
```

---

## 4. 模块明细

### 4.1 总入口

| 文件 | 职责 | 约束 |
| --- | --- | --- |
| `ingest.hpp` | 统一头文件，使用者只需要 include 这个，导出全部公开 API | 内部引入 L01_io 声明；输出纯标准 C++ RawTable，不依赖 data / math；绝不引入 L04_data、L03_math 头文件，保持通用独立 |

### 4.2 model/ — RawTable 中间态

| 文件 | 职责 | 约束 |
| --- | --- | --- |
| `raw_column.hpp` | 通用原始列定义：RawColumn、RawDtype 枚举 | 全部仅使用 C++ 标准库（std::vector、std::string、std::optional）；底层数据禁止用 `std::string_view` 指向 io 层临时 buffer（生命周期会断），建议用 `std::vector<std::string>` 或特定类型的 `std::vector` 强持有内存 |
| `raw_column.cpp` | 配套实现 | — |
| `raw_table.hpp` | RawTable：一组 RawColumn + 总行数，是 ingest 对外唯一标准输出结构 | 可单独拎给别的 C++ 项目使用，无 termchart 绑定；列式存储虽是好设计，但 CSV 按行解析，禁止逐列 `push_back`（缓存不友好、频繁 realloc），应提供按行 append 接口内部转置，或预测总行数提前 `reserve` |
| `raw_table.cpp` | 配套实现 | — |

### 4.3 adapters/ — 数据源适配器

| 文件 | 职责 | 约束 |
| --- | --- | --- |
| `adapter_base.hpp` | 适配器通用抽象约定（只是概念文档、常量定义，不写虚函数） | 禁止写 `virtual class IAdapter`；用 C++20 concept 约束模板参数，或让适配器直接作为函数模板，避免虚表开销 |
| `csv_adapter.hpp` | CSV 摄取适配器：消费 io 的 csv token 流，识别表头、分割单元格 | 只负责得到原始单元格字符串，类型推断交给 type_infer 子模块 |
| `csv_adapter.cpp` | 配套实现 | — |
| `json_adapter.hpp` | JSON 适配器：解析结构化 json，映射为列式 RawTable | JSON 允许“错位”和“缺字段”（某行没有这个 key），必须用 optional 或占位符把空位补齐，保证每列长度绝对等于总行数，否则下层 DataFrame 越界 |
| `json_adapter.cpp` | 配套实现 | — |
| `parquet_adapter.hpp` | 列式 parquet 摄取适配器（后续扩展） | — |
| `sql_adapter.hpp` | SQL 结果集适配器：数据库查询结果转为 RawTable（后续扩展） | — |
| `excel_adapter.hpp` | Excel 表格摄取适配器（后续扩展） | — |
| `stream_adapter.hpp` | 实时流式结构化数据源适配器，逐块产出 RawTable | 流式是无限长序列，必须支持“滑动窗口”或“分块迭代（Chunked Iterator）”，绝对不能把整个流塞进一个 RawTable，否则内存爆炸 |

### 4.4 type_infer/ — 类型推断

| 文件 | 职责 | 约束 |
| --- | --- | --- |
| `dtype_infer.hpp` | 类型推断：自动识别一列字符串属于 int64 / float64 / bool / datetime / string | 推断逻辑独立封装，适配器只调用推断结果，不内嵌判断逻辑；大表推断禁用正则表达式，用状态机逐字符扫描；只抽样前 N 行（如 1000 行），一旦推断出类型，后续直接按此类型解析（失败则报错或置空） |
| `dtype_infer.cpp` | 配套实现 | — |
| `datetime_parser.hpp` | 时间文本解析：多种常见时间格式，输出 unix 时间戳（int64 毫秒） | 不绑定任何第三方日期库，统一落为时间戳数值；时区是天坑，必须明确无时区信息时的处理规则，强烈建议统一转 UTC 时间戳，防止跨时区画图错位 |
| `datetime_parser.cpp` | 配套实现 | — |
| `missing_detect.hpp` | 缺失值识别：识别 `"NA"`、`"NaN"`、`""`、`"null"` 这类标记，填充 optional 空状态 | 字符串匹配极耗时，先把这几种缺失值的 Hash 算出来，用哈希表 O(1) 匹配，不要拿源字符串依次 `==` 比较 |
| `missing_detect.cpp` | 配套实现 | — |

### 4.5 schema/ — Schema 约束与校验

| 文件 | 职责 | 约束 |
| --- | --- | --- |
| `schema_spec.hpp` | Schema 描述结构：列名、预期类型、是否允许空值 | — |
| `schema_builder.hpp` | 辅助构造表 schema，给用户提前约束数据格式 | — |
| `schema_validate.hpp` | 校验解析出来的 RawTable 是否符合用户传入的 schema 约束 | 校验只做逻辑判断，不修改原始 RawTable 数据；校验失败（如列本该是数字却出现字母）提供“严格模式（抛错中断）”和“宽松模式（置为缺失值并记录警告）”两种策略 |
| `schema_validate.cpp` | 配套实现 | — |

### 4.6 pipeline/ — 摄取流水线

| 文件 | 职责 | 约束 |
| --- | --- | --- |
| `pipeline.hpp` | 摄取流水线组装：读取 → 解析 → 推断类型 → 标记缺失值 → 产出 RawTable | 串联 io 读取、adapters、type_infer，对外是 `read_xxx` 统一入口；支持链式调用（Fluent API），每一步带短路机制（文件头解析失败直接 return error，不强行往下走） |
| `pipeline.cpp` | 配套实现 | — |

### 4.7 utils/ — 内部工具

| 文件 | 职责 | 约束 |
| --- | --- | --- |
| `ingest_print.hpp` | RawTable 打印调试工具，打印列名、推断类型、样例数据 | — |
| `ingest_print.cpp` | 配套实现 | — |
| `string_trim.hpp` | 字符串清洗辅助：去除首尾空白，适配器、类型推断共用 | trim 返回 `std::string_view`（只改首尾指针），不生成新的 `std::string`，千万行 CSV 省下海量拷贝 |
| `str_helpers.hpp` | 内部字符串辅助工具，仅 ingest 内部使用，不对外暴露 | — |

---

## 5. 暗坑解密（架构师备注，保留原文要点）

### 5.1 为什么 `raw_column.hpp` 禁用 `string_view`

io 层读完一个 chunk 后会把缓冲区清空或复用。`RawColumn` 里若存 `string_view`，指针瞬间悬垂变成随机乱码。ingest 是数据的“接收终端”，必须自己牢牢把控内存（own），用 `std::vector<std::string>` 或强持有类型的 vector。

### 5.2 `type_infer` 的抽样魔法

100 万行的表若逐行跑状态机推断类型，光推断就要好几秒。现实做法：只扫前 1000 行，推断出大概率是 `float64`，整列强行转 `float64`，转不了的直接标 NaN。

### 5.3 时间与时区的深渊

无数图表库画时间轴出现“早 8 小时 / 晚 8 小时”错位，根源就是 ingest 没把时间强制转成统一 UTC 时间戳。在这里做对，后面的排版、坐标映射不再出错。

---

## 6. 架构防雷与联动约定汇总

| 位置 | 类型 | 内容 |
| --- | --- | --- |
| `ingest.hpp` | 联动 | 内部引入 L01_io 声明；输出纯标准 C++ RawTable，不依赖 data / math |
| `ingest.hpp` | 防雷 | 绝不引入 L04_data、L03_math 头文件，保持通用独立 |
| `model/raw_column.hpp` | 防雷 | 仅用标准库 vector / string / optional；禁 `string_view` 指 io 临时 buffer，强持有内存 |
| `model/raw_table.hpp` | 防雷 | RawTable 可独立复用，无 termchart 绑定；按行 append + 内部转置或提前 reserve，禁逐列 push_back |
| `adapters/adapter_base.hpp` | 防雷 | 禁虚基类，用 C++20 concept 或函数模板，避免虚表开销 |
| `adapters/csv_adapter.hpp` | 防雷 | 只取原始单元格字符串，类型推断交给 type_infer |
| `adapters/json_adapter.hpp` | 防雷 | 缺字段用 optional / 占位补齐，每列长度必须等于总行数 |
| `adapters/stream_adapter.hpp` | 防雷 | 无限流必须滑动窗口 / 分块迭代，禁止整流塞进一个 RawTable |
| `type_infer/dtype_infer.hpp` | 防雷 | 推断独立封装；禁正则，用状态机；抽样前 N 行后整列定型 |
| `type_infer/datetime_parser.hpp` | 防雷 | 不绑第三方日期库，统一 UTC 时间戳（int64 毫秒） |
| `type_infer/missing_detect.hpp` | 防雷 | 缺失值用 Hash 表 O(1) 匹配，禁逐字符串 `==` |
| `schema/schema_validate.hpp` | 防雷 | 只校验不改原始数据；严格模式抛错 / 宽松模式置缺失 + 警告 |
| `pipeline/pipeline.hpp` | 联动 | 串联 io、adapters、type_infer，对外 `read_xxx` 统一入口 |
| `pipeline/pipeline.hpp` | 防雷 | Fluent API 链式 + 每步短路，失败直接 return error |
| `utils/string_trim.hpp` | 防雷 | trim 返回 `string_view`，不新拷贝 string |

---

## 7. 关键设计取舍

1. **纯标准库独立**：ingest 只依赖 L01_io + 标准库，RawTable 无 termchart 绑定，可单独复用。
2. **职责切开**：摄取与计算分离——适配器只取原始字符串，类型推断独立封装，数值计算留给 L04。
3. **内存 own**：接收终端强持有，不握 io 层临时 buffer 的 view。
4. **性能**：抽样推断、状态机扫描、Hash 匹配缺失值、trim 零拷贝、按行 append 转置。
5. **鲁棒性**：JSON 缺字段补齐、时间统一 UTC、schema 严格/宽松双模式、流水线短路。

> （注：部分内容由豆包 AI 生成）