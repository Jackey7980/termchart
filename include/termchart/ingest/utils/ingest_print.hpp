// ingest_print —— ingest/utils/ingest_print.hpp —— RawTable 调试打印（L3）
// ingest/utils/ingest_print.hpp —— RawTable 调试打印（L3）
#ifndef TERMCHART_INGEST_UTILS_INGEST_PRINT_HPP
#define TERMCHART_INGEST_UTILS_INGEST_PRINT_HPP

#include <cstddef>
#include <iosfwd>
#include <string>

#include "termchart/export.hpp"
#include "termchart/ingest/model/raw_table.hpp"

namespace termchart::ingest {

[[nodiscard]] TERMCHART_API std::string format_raw_table(const RawTable& table,
                                                         std::size_t sample_rows = 5);

TERMCHART_API void print_raw_table(const RawTable& table, std::ostream& output,
                                   std::size_t sample_rows = 5);

}  // namespace termchart::ingest

#endif  // TERMCHART_INGEST_UTILS_INGEST_PRINT_HPP
