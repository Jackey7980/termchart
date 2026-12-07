#include "termchart/ingest/model/raw_table.hpp"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace termchart::ingest {
namespace {

AppendResult append_failure(AppendError code, std::size_t expected = 0,
                            std::size_t received = 0) {
    return Unexpected<AppendIssue>(AppendIssue{code, expected, received});
}

}  // namespace

AppendResult RawTable::set_columns(std::vector<std::string> names) {
    if (rows() != 0) return append_failure(AppendError::AlreadyHasRows, 0, rows());
    name_index_.clear();
    columns_.clear();
    columns_.reserve(names.size());
    for (std::size_t i = 0; i < names.size(); ++i) {
        if (names[i].empty()) return append_failure(AppendError::EmptyColumnName, i, 0);
        name_index_.emplace(names[i], i);
        columns_.emplace_back(std::move(names[i]));
    }
    source_lines_.clear();
    return std::monostate{};
}

AppendResult RawTable::append_row(std::span<const std::string_view> cells) {
    if (cells.size() != columns_.size()) {
        return append_failure(AppendError::ColumnCountMismatch, columns_.size(), cells.size());
    }
    for (std::size_t i = 0; i < cells.size(); ++i) {
        const Status status = columns_[i].push(cells[i]);
        if (status != ErrorCode::Ok) {
            // 回滚已写入的列，保持列长恒等（唯一真相不分叉）。
            for (std::size_t j = 0; j < i; ++j) columns_[j].resize(rows());
            return append_failure(AppendError::ColumnTooLarge, i, cells[i].size());
        }
    }
    source_lines_.push_back(0);
    return std::monostate{};
}

AppendResult RawTable::append_row(const std::vector<std::string>& cells) {
    if (cells.size() != columns_.size()) {
        return append_failure(AppendError::ColumnCountMismatch, columns_.size(), cells.size());
    }
    std::vector<std::string_view> views;
    views.reserve(cells.size());
    for (const std::string& cell : cells) views.push_back(cell);
    return append_row(std::span<const std::string_view>(views));
}

AppendResult RawTable::append_null_row() {
    if (columns_.empty()) return append_failure(AppendError::ColumnCountMismatch, 0, 0);
    for (RawColumn& column : columns_) {
        const Status st = column.push_null();
        if (st != ErrorCode::Ok) return append_failure(AppendError::ColumnTooLarge, columns_.size(), 0);
    }
    source_lines_.push_back(0);
    return std::monostate{};
}

AppendResult RawTable::reserve_rows(std::size_t rows, std::size_t bytes_hint) {
    if (columns_.empty()) return append_failure(AppendError::ColumnCountMismatch, 0, 0);
    const std::size_t per_column = bytes_hint / columns_.size();
    for (RawColumn& column : columns_) column.reserve(rows, per_column);
    source_lines_.reserve(rows);
    return std::monostate{};
}

void RawTable::set_source_line(std::size_t row, std::size_t line) {
    if (row < source_lines_.size()) source_lines_[row] = line;
}

std::size_t RawTable::source_line(std::size_t row) const noexcept {
    return row < source_lines_.size() ? source_lines_[row] : 0;
}

const RawColumn& RawTable::column(std::size_t index) const noexcept {
    static const RawColumn kEmpty;
    return index < columns_.size() ? columns_[index] : kEmpty;
}

const RawColumn* RawTable::column(std::string_view name) const noexcept {
    const auto index = column_index(name);
    return index ? &columns_[*index] : nullptr;
}

std::optional<std::size_t> RawTable::column_index(std::string_view name) const noexcept {
    const auto found = name_index_.find(std::string(name));
    if (found == name_index_.end()) return std::nullopt;
    return found->second;
}

bool RawTable::aligned() const noexcept {
    if (columns_.empty()) return source_lines_.empty() || rows() == 0;
    const std::size_t expected = columns_[0].size();
    return std::all_of(columns_.begin(), columns_.end(),
                       [expected](const RawColumn& column) { return column.size() == expected; });
}

}  // namespace termchart::ingest
