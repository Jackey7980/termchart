#include "termchart/data/frame/dataframe_ingest.hpp"

#include <cstddef>
#include <string>

namespace termchart::data {

DataFrame dataframe_from_raw_table(const ingest::RawTable& table) {
    DataFrame frame;
    const auto& source_columns = table.columns();
    if (source_columns.empty()) {
        return frame;  // 空表：0 行 0 列，合法
    }
    const std::size_t rows = table.rows();
    frame.headers.reserve(source_columns.size());
    frame.columns.resize(source_columns.size());
    for (std::size_t c = 0; c < source_columns.size(); ++c) {
        const ingest::RawColumn& column = source_columns[c];
        frame.headers.push_back(column.name());
        auto& out = frame.columns[c];
        out.reserve(rows);
        for (std::size_t r = 0; r < rows; ++r) {
            // null（缺字段）与空字符串都落到 Empty：CSV 轨的"空单元格"语义一致。
            const std::optional<std::string_view> token = column.string_view_at(r);
            out.push_back(cell_from_text(token ? *token : std::string_view{}));
        }
    }
    frame.row_count = rows;
    return frame;
}

Result<DataFrame> read_csv(std::string_view source, const ingest::CsvAdapterOptions& options) {
    const Result<ingest::RawTable> table = ingest::csv_to_table(source, options);
    if (!table.has_value()) {
        return Unexpected<ErrorCode>(table.error());
    }
    return dataframe_from_raw_table(*table);
}

}  // namespace termchart::data
