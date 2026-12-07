// ingest/model/raw_column.hpp —— 通用原始列（L3）
//
// 防雷（文档 5.1）：**绝不存 string_view**。io 的 Chunk 只在下次 read_chunk 前有效，
// ingest 是接收终端，必须强持有内存。
//
// 存储布局（2026-12-07 审查后改为 arena）：
//   append 阶段：一块连续字符 arena + 每格一条 Entry{offset,length,valid}。
//     2000 万格 → 2000 万条 12 字节索引 + 一块连续字节，零小字符串分配；
//     读取 = arena.data() + offset，一次指针偏移，缓存友好。
//   物化阶段：按 dtype 转成 typed vector 并**释放 arena**，避免两份真相。
//   arena 偏移是 uint32_t，单列超过 4GB 显式报错，绝不静默截断。
//
// 依赖：C++ 标准库 + core/expected（项目统一错误码）。不依赖 data/math，可独立复用。
#ifndef TERMCHART_INGEST_MODEL_RAW_COLUMN_HPP
#define TERMCHART_INGEST_MODEL_RAW_COLUMN_HPP

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "termchart/core/expected.hpp"

namespace termchart::ingest {

enum class RawDtype : std::uint8_t {
    Null = 0,
    Bool = 1,
    Int64 = 2,
    Float64 = 3,
    DateTime = 4,  // 底层 int64 毫秒 UTC 时间戳
    String = 5,
};

[[nodiscard]] constexpr std::string_view dtype_name(RawDtype dtype) noexcept {
    switch (dtype) {
        case RawDtype::Null: return "null";
        case RawDtype::Bool: return "bool";
        case RawDtype::Int64: return "int64";
        case RawDtype::Float64: return "float64";
        case RawDtype::DateTime: return "datetime";
        case RawDtype::String: return "string";
    }
    return "string";
}

class RawColumn {
public:
    using Strings = std::vector<std::optional<std::string>>;
    using Ints = std::vector<std::optional<std::int64_t>>;
    using Doubles = std::vector<std::optional<double>>;
    using Bools = std::vector<std::optional<bool>>;

    struct Entry {
        std::uint32_t offset = 0;
        std::uint32_t length = 0;
        bool valid = true;
    };

    RawColumn() = default;
    explicit RawColumn(std::string name) : name_(std::move(name)) {}

    [[nodiscard]] const std::string& name() const noexcept { return name_; }
    [[nodiscard]] RawDtype dtype() const noexcept { return dtype_; }
    [[nodiscard]] bool typed() const noexcept { return typed_; }
    [[nodiscard]] std::size_t size() const noexcept;

    // append 阶段：把 cell 拷进 arena；arena 超 4GB 返回 OutOfRange，表不变。
    [[nodiscard]] Status push(std::string_view value);
    // 追加一个空位（null option），用于 JSON 缺字段/整行缺失补齐。
    [[nodiscard]] Status push_null();
    // 一次 reserve：连续字节 + 索引条目，消除全部扩容拷贝。
    void reserve(std::size_t rows, std::size_t bytes_hint = 0);
    // 受控回滚长度（edit_column 用），只截索引不释放 arena。
    void resize(std::size_t rows) noexcept;

    // 宽松 schema 校验后显式置缺失（只改已有单元格，不改变列长）。
    void set_null(std::size_t index) noexcept;

    // 物化阶段：按 dtype 转 typed 并释放 arena。
    void assign(RawDtype dtype, Strings strings);
    void assign_ints(Ints values);
    void assign_datetimes(Ints values);
    void assign_doubles(Doubles values);
    void assign_bools(Bools values);

    [[nodiscard]] bool is_null(std::size_t index) const noexcept;
    // 零拷贝读取（append 阶段的字符串）；typed 列返回 nullopt。
    [[nodiscard]] std::optional<std::string_view> string_view_at(std::size_t index) const noexcept;
    [[nodiscard]] std::optional<std::string> string_at(std::size_t index) const;
    [[nodiscard]] std::optional<std::int64_t> int_at(std::size_t index) const noexcept;
    [[nodiscard]] std::optional<double> double_at(std::size_t index) const noexcept;
    [[nodiscard]] std::optional<bool> bool_at(std::size_t index) const noexcept;
    // 统一文本表示（typed 列按规范格式化），供打印与 schema 校验复用。
    [[nodiscard]] std::string text_at(std::size_t index) const;

private:
    using Typed = std::variant<Strings, Ints, Doubles, Bools>;
    void release_arena() noexcept;

    std::string name_;
    RawDtype dtype_ = RawDtype::String;
    bool typed_ = false;
    std::string arena_;
    std::vector<Entry> entries_;
    Typed typed_values_{};
};

}  // namespace termchart::ingest

#endif  // TERMCHART_INGEST_MODEL_RAW_COLUMN_HPP
