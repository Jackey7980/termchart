#include "termchart/ingest/utils/ingest_print.hpp"

#include <cstddef>
#include <ostream>
#include <string>

namespace termchart::ingest {

std::string format_raw_table(const RawTable& table, std::size_t sample_rows) {
    std::string out;
    out += "RawTable rows=" + std::to_string(table.rows()) +
           " cols=" + std::to_string(table.cols()) + "\n";
    for (std::size_t c = 0; c < table.cols(); ++c) {
        const RawColumn& column = table.column(c);
        out += "  [" + std::to_string(c) + "] " + column.name() +
               " : " + std::string(dtype_name(column.dtype())) + "\n";
        const std::size_t n = column.size() < sample_rows ? column.size() : sample_rows;
        for (std::size_t r = 0; r < n; ++r) {
            out += "      " + (column.is_null(r) ? std::string("<null>") : column.text_at(r)) + "\n";
        }
    }
    return out;
}

void print_raw_table(const RawTable& table, std::ostream& output, std::size_t sample_rows) {
    output << format_raw_table(table, sample_rows);
}

}  // namespace termchart::ingest
