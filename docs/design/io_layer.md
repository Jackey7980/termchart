# IO 层：字节与文本的读写（L2）

本文是 IO 层的**结构落点表**。2026-12-07 起 IO 层的职责被收窄：**只负责读写**——
字节流、文本解码与定长二进制读取；CSV/JSON 词法器与解析器已整体迁入 L02_ingest
（`ingest/parsers/`）。判断完成度以本表的真实文件为准。

## 1. 职责边界

IO 层只做两件事：

1. **产出字节**：把内存、文件（含 mmap）、stdin 统一成 `Chunk = std::string_view` 块；
2. **判编码**：UTF-8 合法性判定与非法字节替换（`Replace` / `Strict`）。

它**不做**分词、不建树、不认列名、不猜类型——这些全部归 L02_ingest。
下游链路：`io`（字节）→ `ingest`（token → RawTable）→ `data`（DataFrame / Series）。

## 2. 结构点 → 真实文件

| 结构点（文档口径） | 本仓库落点 | 备注 |
| --- | --- | --- |
| `stream/stream_base.hpp` | `include/termchart/io/stream_base.hpp` | `Chunk`、`kDefaultChunkSize`(64KB)、`StreamKind`、`ByteStream` concept、`stream_kind()`/`stream_eof()` 可选探测、`CallbackStream` 拉块适配器、`read_all`。**纯头** |
| `stream/file_stream.*` | `io/file_stream.hpp` + `src/io/file_stream.cpp` | mmap 零拷贝（Win32 `CreateFileMappingW` / POSIX `mmap`）与分块 `fread` 两条路径；空文件/无权限自动退回分块；`release()` 幂等 |
| `stream/memory_stream.*` | `io/memory_stream.hpp` + `.cpp` | 两种所有权：view（不拥有）与 `std::string`（拥有，move 后 `rebind()` 自愈） |
| `stream/stdin_stream.*` | `io/stdin_stream.hpp` + `.cpp` | 可注入 `FILE*`；短读不当 EOF，只以 0 字节收尾 |
| `text/text_decode.*` | `io/text_decode.hpp` + `.cpp` | `DecodeMode{Replace,Strict}`、`DecodedText`；合法时零拷贝；非法按 maximal subpart 换 U+FFFD；`bytes` 与 `scratch` 别名安全 |
| `text/line_reader.*` | `io/line_reader.hpp` + `.cpp` | 64KB 分块、超长行 compact+翻倍；`\n` / `\r\n` / 单独 `\r` 全认。用途收窄：只服务无引号语义的纯行文本 |
| `binary/binary_reader.*` | `io/binary_reader.hpp`（纯头） | 大小端、定长读取、浮点位重解释，越界 `OutOfRange` |
| `utils/buffer_pool.*` | `io/buffer_pool.hpp` + `.cpp` | `thread_local` 租还，`Lease` 持有所有权，`max_idle` 上限 |
| `utils/char_predicate.hpp` | `io/char_predicate.hpp`（纯头） | 全 `constexpr`、locale 无关、ASCII 分类；ingest 的 JSON 词法器借用这些原语，但解析语义不在 IO |
| `error/result.hpp`、`error/io_error.hpp` | **`core/expected.hpp`**（L0） | `Result<T>`、`Status`、`ErrorCode` 唯一真源，不在 IO 建第二份 |
| ~~`lexer/csv_lexer.*`、`lexer/json_lexer.*`~~ | **迁出**：`ingest/parsers/csv_lexer.*` / `json_lexer.*` | 词法是解析语义，不属于"读写"，见 `docs/design/ingest_layer.md` |
| ~~`csv.hpp`、`json.hpp`~~ | **迁出**：`ingest/parsers/csv.hpp` / `json.hpp` | 整段 CSV/JSON 解析同样归 ingest |
| `io/diagnostic.hpp` | 保留 | `ParseDiagnostic` 是 dsl 与 ingest 共用的**诊断值类型**，不是解析器 |

## 3. 为什么不照抄文档的子目录

文档给的是 `stream/ text/ lexer/ binary/ error/ utils/` 六层子目录。本仓库模块 = `include/termchart/`
下的一级目录，且约定 `include/termchart/**` 与 `src/**` **严格同路径同名**；`io/` 内部平铺
已经把"这是哪一段"表达清楚。唯一的结构变化是**把 lexer 整段移到 ingest**（见上一节），
这是职责边界调整，不是目录美化。

## 4. 错误策略

| 情形 | 结果 |
| --- | --- |
| 文件/流打不开、短读后仍无数据 | `ErrorCode::IoError` |
| UTF-8 非法且 `DecodeMode::Strict` | `ErrorCode::MalformedUtf8` |
| 定长读取越界 | `ErrorCode::OutOfRange` |
| 声明式"我还不支持这个编码" | `ErrorCode::Unsupported` |

解析错误（CSV 引号未闭合、JSON 字面量非法）现在由 ingest 返回 `ParseError`，IO 不再产生它。

## 5. 契约与坑

1. **`Chunk` 只在下次 `read_chunk` 前有效**。跨块保留必须拷贝（ingest 的 `CsvLexer` 就是这么做的）。
2. **mmap 路径不经 `buffer_pool`**：映射内存归内核，池化无意义；`whole()` 只对 mmap 有意义。
3. **`LineReader` 不能当 CSV/JSON 的前置切行器**：引号内换行会被切坏。要认引号用 `ingest::CsvLexer`。
4. **单独 `\r` 必须切行**：旧 Mac 文件不认 `\r` 会读成一行，或者行尾残留 `\r` 让 `from_chars` 失败。
5. **C++20 没有 `std::byteswap`**（C++23 才有），`byte_swap` 按字节移位组装；浮点走 `memcpy` 位重解释。
6. **`ByteStream` 只要求 `read_chunk(Chunk&) -> bool`**。`eof()`/`kind()` 是可选元数据，
   由 `stream_eof()`/`stream_kind()` 探测；结束的唯一权威信号是 `read_chunk` 返回 false。
   任意拉块源用 `CallbackStream` 包装即可。
7. **`FileStream::eof()` 不能只看 `feof()`**：刚读完最后一块时 `feof` 还未置位；已知大小时
   按 `pos_ >= size_` 判定。Windows 的 `long` 是 32 位，>2GB 文件走 `_fseeki64/_ftelli64`。
8. **UTF-8 截断序列不能吞掉后面的合法字符**：`\xE2A` 停在前一个字节，让 `A` 被下个游标消费。
9. **`decode_text(bytes, scratch)` 允许两者为同一个串**：内部检测别名并先复制，绝不返回悬垂视图。
