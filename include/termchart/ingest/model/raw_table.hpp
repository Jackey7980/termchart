// ingest/model/raw_table.hpp —— ingest 对外唯一标准输出（L3）
//
// 防雷（2026-12-07 审查后收紧）：
//   * 按行 append、内部转置到列；不变量 rows == columns_[0].size() 是**唯一真相**，
//     rows_ 缓存成员已删除，外部也拿不到可破坏不变量的 vector<RawColumn>&。
//   * 写操作必须过校验：set_columns / append_row / append_null_row 返回 AppendResult，
//     失败时带"期望 N、收到 M"；edit_column 是受控单列写入，强制长度不变。
//   * 只有 span 版 append_row：删掉 initializer_list<string_view> 重载，
//     堵住 `append_row({x, std::to_string(n)})` 这类临时对象转 view 的悬垂入口。
//   * 列名走 unordered_map O(1)；"找不到"统一用 std::optional<size_t>。
#ifndef TERMCHART_INGEST_MODEL_RAW_TABLE_HPP
#define TERMCHART_INGEST_MODEL_RAW_TABLE_HPP

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "termchart/core/expected.hpp"
#include "termchart/ingest/model/raw_column.hpp"

namespace termchart::ingest {

enum class AppendError : std::uint8_t {
    ColumnCountMismatch = 1,  // expected / received 给出具体列数
    EmptyColumnName = 2,
    AlreadyHasRows = 3,       // 已有数据时不允许重设列
    ColumnTooLarge = 4,       // arena 超过 uint32_t 偏移上限
    ColumnOutOfRange = 5,
};

struct AppendIssue {
    AppendError code = AppendError::ColumnOutOfRange;
    std::size_t expected = 0;
    std::size_t received = 0;
};

// 项目 Expected 没有 void 特化（core/expected.hpp 保持 C++20 兼容），
// 用 monostate 哨兵表达"成功但无值"；错误侧携带可行动信息。
using AppendResult = Expected<std::monostate, AppendIssue>;

class RawTable {
public:
    RawTable() = default;

    // 建表：已有数据行时返回 AlreadyHasRows，绝不静默清空。
    [[nodiscard]] AppendResult set_columns(std::vector<std::string> names);

    [[nodiscard]] AppendResult append_row(std::span<const std::string_view> cells);
    [[nodiscard]] AppendResult append_row(const std::vector<std::string>& cells);
    [[nodiscard]] AppendResult append_null_row();

    // 预估行数/字节数一次性 reserve，消除逐格扩容。
    [[nodiscard]] AppendResult reserve_rows(std::size_t rows, std::size_t bytes_hint = 0);

    // 源物理行号（多行引号字段时 != 逻辑行号），供诊断"怎么办"使用。
    void set_source_line(std::size_t row, std::size_t line);
    [[nodiscard]] std::size_t source_line(std::size_t row) const noexcept;

    [[nodiscard]] std::size_t rows() const noexcept {
        return columns_.empty() ? 0 : columns_[0].size();
    }
    [[nodiscard]] std::size_t cols() const noexcept { return columns_.size(); }
    [[nodiscard]] bool empty() const noexcept { return rows() == 0; }

    [[nodiscard]] const std::vector<RawColumn>& columns() const noexcept { return columns_; }
    [[nodiscard]] const RawColumn& column(std::size_t index) const noexcept;
    [[nodiscard]] const RawColumn* column(std::string_view name) const noexcept;
    [[nodiscard]] std::optional<std::size_t> column_index(std::string_view name) const noexcept;

    // 受控单列写入：只允许改 dtype/内容，不允许改长度；试图改长度会被回滚并报错。
    template <class Fn>
    Status edit_column(std::size_t index, Fn&& edit) {
        if (index >= columns_.size()) return ErrorCode::OutOfRange;
        RawColumn& column = columns_[index];
        const std::size_t before = column.size();
        const Status status = edit(column);
        if (status != ErrorCode::Ok || column.size() != before) {
            column.resize(before);
            return status != ErrorCode::Ok ? status : ErrorCode::InvalidArgument;
        }
        return ErrorCode::Ok;
    }

    [[nodiscard]] bool aligned() const noexcept;

private:
    std::vector<RawColumn> columns_;
    std::unordered_map<std::string, std::size_t> name_index_;
    std::vector<std::size_t> source_lines_;
};

using RowCells = std::vector<std::string_view>;

}  // namespace termchart::ingest

#endif  // TERMCHART_INGEST_MODEL_RAW_TABLE_HPP
